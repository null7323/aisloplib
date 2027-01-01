# ASL API 参考 · Core

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 32 |
| 类型 / 别名 | 191 |
| 方法 / 函数 | 910 |
| 字段 | 74 |
| 枚举值 | 223 |
| 符号总数 | 1398 |
| 已文档化 | 1398 |

## 头文件

- `ASL/Core/BitCorePerfKernels.h`
- `ASL/Core/BitField.h`
- `ASL/Core/Core.h`
- `ASL/Core/CoreTraits.h`
- `ASL/Core/CpuFeatures.h`
- `ASL/Core/Delegate.h`
- `ASL/Core/EnumArray.h`
- `ASL/Core/EnumFlags.h`
- `ASL/Core/Expected.h`
- `ASL/Core/Features.h`
- `ASL/Core/Half.h`
- `ASL/Core/Hash.h`
- `ASL/Core/IndexRange.h`
- `ASL/Core/Interfaces.h`
- `ASL/Core/Math.h`
- `ASL/Core/MathF.h`
- `ASL/Core/NativeHandle.h`
- `ASL/Core/PerfKernelCommon.h`
- `ASL/Core/StringComparison.h`
- `ASL/Core/SystemTypes.h`
- `ASL/Core/Traits.h`
- `ASL/Core/Tuple.h`
- `ASL/Core/Types.h`
- `ASL/Core/Utility.h`
- `ASL/Core/Version.h`
- `Bridge/Core/BridgeCAbi.h`
- `Bridge/Core/BridgeDynamicLibrary.h`
- `Bridge/Core/BridgeError.h`
- `Bridge/Core/BridgeHandleTable.h`
- `Bridge/Core/BridgeMarshalling.h`
- `Bridge/Core/BridgeRegistry.h`
- `Bridge/Core/BridgeValue.h`

## ASL/Core/BitCorePerfKernels.h

#### `BitCorePerfKernels`（类型）

```cpp
class BitCorePerfKernels final {
```

位运算与整数核心内核。

#### `BitCorePerfKernels::BitCorePerfKernels`（方法）

```cpp
BitCorePerfKernels()
```

静态类，禁止实例化。

#### `BitCorePerfKernels::BitCorePerfKernelsTrailingZeros64`（方法）

```cpp
static int BitCorePerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `BitCorePerfKernels::BitCorePerfKernelsPopCountWords`（方法）

```cpp
static SizeType BitCorePerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `BitCorePerfKernels::BitCorePerfKernelsCountByte`（方法）

```cpp
static SizeType BitCorePerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/Core/BitField.h

#### `MakeBitFieldMask`（方法）

```cpp
constexpr Storage MakeBitFieldMask() noexcept
```

生成低 Width 位全为 1 的掩码。 Width 等于存储位宽时改用 ~Storage(0)：直接写 (1 << N) 会触发 未定义行为，且用 if constexpr 让被丢弃的分支根本不参与求值。

#### `IsBitRangeValid`（方法）

```cpp
inline bool IsBitRangeValid( UInt64 bitOffset, UInt32 bitWidth, UInt64 totalBits) noexcept
```

校验 [bitOffset, bitOffset + bitWidth) 完全落在 totalBits 之内。 先判断 bitOffset <= totalBits 再相减，避免无符号下溢； 宽度既不能为 0 也不能超过 64（UInt64 一次能表达的上限）。

#### `ReadBitsLsb0`（方法）

```cpp
inline bool ReadBitsLsb0( const Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64& value) noexcept
```

LSB0 读取：源第 (bitOffset + i) 位成为结果的第 i 位。

#### `WriteBitsLsb0`（方法）

```cpp
inline void WriteBitsLsb0( Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
```

LSB0 写入：值的第 i 位写到源第 (bitOffset + i) 位，域外位不变。

#### `ReadBitsMsb0`（方法）

```cpp
inline bool ReadBitsMsb0( const Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64& value) noexcept
```

MSB0 读取：沿位流从左到右取值，第一个源位成为结果的最高位 （网络字节序的位序约定）。因此 result = (result << 1) | bit。

#### `WriteBitsMsb0`（方法）

```cpp
inline void WriteBitsMsb0( Byte* data, UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
```

MSB0 写入：value 的最高位写到位流最左端，逐位右移取值。

#### `BitField`（类型）

```cpp
class BitField final {
```

编译期位域：把一个无符号整数 Storage 中 [Offset, Offset + Width) 这段 比特视为独立字段。Offset 从最低位（bit 0）开始计数。 相比原生 bit-field，位置与宽度是类型的一部分，布局可移植、结果可直接 序列化，且所有操作都可在编译期完成。

- 类型参数 `Storage`：承载位域的无符号整数类型（如 UInt8/32/64）。
- 类型参数 `Offset`：起始位，0 表示最低位。
- 类型参数 `Width`：位宽，范围 1 .. (Storage 位宽 - Offset)。
#### `BitField::ValueType`（别名）

```cpp
using ValueType = Storage
```

承载类型，同时也是读写值的类型。

#### `BitField::BitOffset`（字段）

```cpp
static constexpr UInt32 BitOffset = Offset
```

起始位（从最低位算起）。

#### `BitField::BitWidth`（字段）

```cpp
static constexpr UInt32 BitWidth = Width
```

位域宽度。

#### `BitField::Extract`（方法）

```cpp
constexpr static Storage Extract(Storage container) noexcept
```

从容器中取出该位域：右移 Offset 后与 Mask 相与，结果落在 [0, 2^Width)。

#### `BitField::Insert`（方法）

```cpp
constexpr static Storage Insert(Storage container, Storage value) noexcept
```

把 value 写入容器的目标位域，域外比特原样保留。 先清除目标位，再或入 (value & Mask) << Offset，因此不会污染相邻字段。

#### `BitField::Set`（方法）

```cpp
constexpr static void Set(Storage& container, Storage value) noexcept
```

就地设置容器中的该位域，等价于 container = Insert(container, value)。

#### `BitField::IsSet`（方法）

```cpp
constexpr static bool IsSet(Storage container) noexcept
```

单比特位域是否为 1。仅当 Width == 1 时有意义，否则触发 static_assert。

#### `BitFieldView`（类型）

```cpp
class BitFieldView final {
```

运行时位域视图：把一段字节缓冲区视作位流，按「位偏移 + 位宽」读写。 默认 LSB0（bit 0 = 第一字节最低位，x86 常见）；另提供 MSB0 接口用于 网络协议。越界请求返回 false 且保证不写入任何字节。

#### `BitFieldView::BitFieldView`（方法）

```cpp
constexpr BitFieldView() noexcept
```

构造空视图（不可读写）。

#### `BitFieldView::BitFieldView`（方法）

```cpp
explicit BitFieldView(Byte* data, SizeType byteLength) noexcept : dataPointer(data) , byteCount(byteLength)
```

从裸指针与字节长度构造视图。

- 参数 `data`：字节缓冲首地址。
- 参数 `byteLength`：缓冲字节数。
#### `BitFieldView::BitFieldView`（方法）

```cpp
explicit BitFieldView(Collections::Span<Byte> bytes) noexcept : dataPointer(bytes.Data()) , byteCount(bytes.Count())
```

从连续字节 Span 构造视图。

- 参数 `bytes`：字节 Span。
#### `BitFieldView::TryRead`（方法）

```cpp
bool TryRead( UInt64 bitOffset, UInt32 bitWidth, UInt64& value) const noexcept
```

LSB0 读取：源第 bitOffset 位成为结果最低位，连续 bitWidth 位按低位在前拼装。 越界或宽度非法时返回 false，且不修改 value。

#### `BitFieldView::TryWrite`（方法）

```cpp
bool TryWrite( UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
```

LSB0 写入：值的最低位写到 bitOffset，逐位向高位推进，域外位保持不变。 越界或宽度非法时返回 false，且保证不写入任何字节。

#### `BitFieldView::BitLength`（方法）

```cpp
SizeType BitLength() const noexcept
```

视图可寻址的总位数。

#### `BitFieldView::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

视图是否不含任何字节。

#### `BitFieldView::TryReadMsb0`（方法）

```cpp
bool TryReadMsb0( UInt64 bitOffset, UInt32 bitWidth, UInt64& value) const noexcept
```

MSB0 读取（网络字节序位序）：bit 0 = 第一字节最高位，沿位流从左到右 取值，第一个源位成为结果最高位。越界返回 false 且不修改 value。

#### `BitFieldView::TryWriteMsb0`（方法）

```cpp
bool TryWriteMsb0( UInt64 bitOffset, UInt32 bitWidth, UInt64 value) noexcept
```

MSB0 写入：value 的最高位写到 bitOffset 所指位，逐位向右推进； 域外位保持不变。越界返回 false 且保证不写入任何字节。

## ASL/Core/CoreTraits.h

#### `StringComparison`（类型）

```cpp
enum class StringComparison : Int32 {
```

与 System.StringComparison 对应（枚举值也一致）

#### `CurrentCulture`（枚举值）

```cpp
CurrentCulture = 0
```

枚举值 `CurrentCulture`。

#### `CurrentCultureIgnoreCase`（枚举值）

```cpp
CurrentCultureIgnoreCase = 1
```

枚举值 `CurrentCultureIgnoreCase`。

#### `InvariantCulture`（枚举值）

```cpp
InvariantCulture = 2
```

枚举值 `InvariantCulture`。

#### `InvariantCultureIgnoreCase`（枚举值）

```cpp
InvariantCultureIgnoreCase = 3
```

枚举值 `InvariantCultureIgnoreCase`。

#### `Ordinal`（枚举值）

```cpp
Ordinal = 4
```

枚举值 `Ordinal`。

#### `OrdinalIgnoreCase`（枚举值）

```cpp
OrdinalIgnoreCase = 5
```

枚举值 `OrdinalIgnoreCase`。

#### `StringSplitOptions`（类型）

```cpp
enum class StringSplitOptions : Int32 {
```

与 System.StringSplitOptions 对应

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `RemoveEmptyEntries`（枚举值）

```cpp
RemoveEmptyEntries = 1
```

枚举值 `RemoveEmptyEntries`。

#### `TrimEntries`（枚举值）

```cpp
TrimEntries = 2
```

枚举值 `TrimEntries`。

#### `HasFlag`（方法）

```cpp
constexpr bool HasFlag(StringSplitOptions value, StringSplitOptions flag) noexcept
```

判断当前对象是否具有 `HasFlag` 描述的特征或成员。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `operator`（方法）

```cpp
constexpr StringSplitOptions operator|(StringSplitOptions left, StringSplitOptions right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `IsIgnoreCase`（方法）

```cpp
constexpr bool IsIgnoreCase(StringComparison comparison) noexcept
```

该比较模式是否忽略大小写

- 参数 `comparison`：比较规则（序数、文化或大小写敏感性）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FoldAsciiCase`（方法）

```cpp
constexpr char FoldAsciiCase(char value) noexcept
```

把 ASCII 大写折成小写（.NET 的 Ordinal*IgnoreCase 在 ASCII 区间的行为）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TypeTag`（类型）

```cpp
struct TypeTag {
```

每个类型一个唯一的常量地址。

#### `TypeTag::Value`（字段）

```cpp
inline static constexpr char Value
```

字段 `Value`：保存所属类型的状态。

#### `TypeToken`（方法）

```cpp
constexpr const void* TypeToken() noexcept
```

取类型 T 的零 RTTI 标记（cv / 引用被剥离）。

#### `TypeId`（类型）

```cpp
class TypeId final {
```

可比较、可哈希的类型标记值。

#### `TypeId::TypeId`（方法）

```cpp
constexpr TypeId() noexcept
```

构造 `TypeId`：按参数初始化实例。

#### `TypeId::TypeId`（方法）

```cpp
constexpr explicit TypeId(const void* token) noexcept : token(token)
```

构造 `TypeId`：按参数初始化实例。

- 参数 `token`：输入参数 `token`。
#### `TypeId::Of`（方法）

```cpp
static constexpr TypeId Of() noexcept
```

从类型构造。

- 返回：操作结果。
#### `TypeId::FromToken`（方法）

```cpp
static constexpr TypeId FromToken(const void* value) noexcept
```

从已有标记构造。

#### `TypeId::Token`（方法）

```cpp
constexpr const void* Token() const noexcept
```

函数 `Token`：按参数完成对应操作。

- 返回：操作结果。
#### `TypeId::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `TypeId::bool`（方法）

```cpp
explicit constexpr operator bool() const noexcept
```

函数 `bool`：按参数完成对应操作。

- 返回：操作结果。
#### `TypeId::Hash`（方法）

```cpp
UInt64 Hash() const noexcept
```

函数 `Hash`：按参数完成对应操作。

- 返回：操作结果。
#### `TypeId::operator`（方法）

```cpp
friend constexpr bool operator==(TypeId left, TypeId right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `TypeId::operator`（方法）

```cpp
friend constexpr bool operator!=(TypeId left, TypeId right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `TypeId::operator`（方法）

```cpp
friend bool operator<(TypeId left, TypeId right) noexcept
```

只用于有序容器的稳定偏序。

#### `HashCode`（类型）

```cpp
class HashCode {
```

类型 `HashCode`：职责与用法见下列公开成员。

## ASL/Core/CpuFeatures.h

#### `CpuFeatures`（类型）

```cpp
class CpuFeatures {
```

类型 `CpuFeatures`：职责与用法见下列公开成员。

#### `CpuFeatures::CpuFeatures`（方法）

```cpp
CpuFeatures()
```

提供 `CpuFeatures` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasSse2`（方法）

```cpp
static bool HasSse2() noexcept
```

SSE2（x86-64 的基线指令集）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasSse41`（方法）

```cpp
static bool HasSse41() noexcept
```

SSE4.1：blend / 取整 / 32 位乘法等

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasFma`（方法）

```cpp
static bool HasFma() noexcept
```

FMA3：融合乘加（AVX2 平台通常同时具备）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasAvx512F`（方法）

```cpp
static bool HasAvx512F() noexcept
```

AVX-512 基础指令集（F 扩展）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasSse42`（方法）

```cpp
static bool HasSse42() noexcept
```

SSE4.2（含 CRC32 指令）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasAesNi`（方法）

```cpp
static bool HasAesNi() noexcept
```

AES-NI：AESENC / AESDEC / AESIMC 等指令

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasShaExtensions`（方法）

```cpp
static bool HasShaExtensions() noexcept
```

SHA 扩展：SHA256RNDS2 / SHA256MSG1 / SHA256MSG2

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasPclmulqdq`（方法）

```cpp
static bool HasPclmulqdq() noexcept
```

PCLMULQDQ：无进位乘法，GHASH 加速用

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CpuFeatures::HasAvx`（方法）

```cpp
static bool HasAvx() noexcept
```

判断当前对象是否具有 `HasAvx` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CpuFeatures::HasAvx2`（方法）

```cpp
static bool HasAvx2() noexcept
```

判断当前对象是否具有 `HasAvx2` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CpuFeatures::Vendor`（方法）

```cpp
static const char* Vendor() noexcept
```

厂商字符串，例如 "GenuineIntel"；非 x86 平台返回空串

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `CpuFeatures::BrandName`（方法）

```cpp
static const char* BrandName() noexcept
```

品牌字符串（CPUID 0x80000002..4），例如 "Intel(R) Core(TM) i7-..."。 注意：这是 CPU 型号名，不是"特性"名；非 x86 平台返回空串。

- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Core/Delegate.h

#### `sizeof`（方法）

```cpp
inline constexpr SizeType InlineCapacity = 3 * sizeof(void*)
```

内联缓冲字节数（3 个指针宽）。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf {
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = void
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf<R(Args...)>
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = R(Args...)
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf<R (*)(Args...)>
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = R(Args...)
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf<R (&)(Args...)>
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = R(Args...)
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf<R (C::*)(Args...)>
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = R(Args...)
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf<R (C::*)(Args...) const>
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = R(Args...)
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf<R (C::*)(Args...) noexcept>
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = R(Args...)
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOf`（类型）

```cpp
struct SignatureOf<R (C::*)(Args...) const noexcept>
```

类型 `SignatureOf`：职责与用法见下列公开成员。

#### `SignatureOf::Type`（别名）

```cpp
using Type = R(Args...)
```

别名 `Type`：等价于声明中的目标类型。

#### `SignatureOfFunctor`（类型）

```cpp
struct SignatureOfFunctor {
```

类型 `SignatureOfFunctor`：职责与用法见下列公开成员。

#### `SignatureOfFunctor::Type`（别名）

```cpp
using Type = typename SignatureOf<decltype(&F::operator())>::Type
```

别名 `Type`：等价于声明中的目标类型。

#### `DeducedSignature`（类型）

```cpp
struct DeducedSignature : SignatureOf<Decay<F>> {}
```

从任意可调用体推导签名（用于 CTAD）。

#### `DeducedSignature::DeducedSignature`（类型）

```cpp
struct DeducedSignature<F, true> : SignatureOfFunctor<Decay<F>> {}
```

类型 `DeducedSignature`：职责与用法见下列公开成员。

#### `DeducedSignature::DeducedSignature::TagOf`（方法）

```cpp
constexpr const void* TagOf() noexcept
```

函数 `TagOf`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::InvokeErased`（方法）

```cpp
R InvokeErased(const void* storage, Args&&... arguments)
```

函数 `InvokeErased`：按参数完成对应操作。

- 参数 `storage`：输入参数 `storage`。
- 参数 `arguments`：输入参数 `arguments`。
- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::CopyErased`（方法）

```cpp
void CopyErased(void* destination, const void* source) noexcept( std::is_nothrow_copy_constructible_v<F>)
```

函数 `CopyErased`：按参数完成对应操作。

- 参数 `destination`：输入参数 `destination`。
- 参数 `source`：输入参数 `source`。
- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::MoveErased`（方法）

```cpp
void MoveErased(void* destination, void* source) noexcept
```

仅内联存储使用；堆存储移动时只搬运指针。

#### `DeducedSignature::DeducedSignature::DestroyErased`（方法）

```cpp
void DestroyErased(void* object) noexcept
```

函数 `DestroyErased`：按参数完成对应操作。

- 参数 `object`：输入参数 `object`。
- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::sizeof`（方法）

```cpp
inline constexpr bool FitsInline = sizeof(F) <= InlineCapacity && alignof(F) <= alignof(std::max_align_t) && std::is_nothrow_move_constructible_v<F>
```

可调用体是否可以放进内联缓冲。

#### `DeducedSignature::DeducedSignature::Operations`（类型）

```cpp
struct Operations {
```

类型 `Operations`：职责与用法见下列公开成员。

#### `DeducedSignature::DeducedSignature::Operations::R`（方法）

```cpp
R (*Invoker)(const void* storage, Args&&... arguments)
```

调用入口（已按存储方式特化）。

#### `DeducedSignature::DeducedSignature::Operations::void`（方法）

```cpp
void (*Copy)(void* destination, const void* source)
```

在目标地址上构造副本。

#### `DeducedSignature::DeducedSignature::Operations::void`（方法）

```cpp
void (*Move)(void* destination, void* source) noexcept
```

内联对象的移动构造（堆存储不使用）。

#### `DeducedSignature::DeducedSignature::Operations::void`（方法）

```cpp
void (*Destroy)(void* object) noexcept
```

析构目标地址上的对象。

#### `DeducedSignature::DeducedSignature::Operations::Size`（字段）

```cpp
SizeType Size
```

可调用体尺寸。

#### `DeducedSignature::DeducedSignature::Operations::Alignment`（字段）

```cpp
SizeType Alignment
```

可调用体对齐。

#### `DeducedSignature::DeducedSignature::Operations::Tag`（字段）

```cpp
const void* Tag
```

可调用体的类型标记（替代 typeid）。

#### `DeducedSignature::DeducedSignature::Operations::Inline`（字段）

```cpp
bool Inline
```

是否内联存储。

#### `DeducedSignature::DeducedSignature::Operations::Trivial`（字段）

```cpp
bool Trivial
```

是否平凡可拷贝（拷贝/析构可省去构造与析构调用）。

#### `DeducedSignature::DeducedSignature::BuildOperations`（方法）

```cpp
constexpr Operations<R, Args...> BuildOperations() noexcept
```

函数 `BuildOperations`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::OperationsHolder`（类型）

```cpp
struct OperationsHolder<F, R(Args...)>
```

类型 `OperationsHolder`：职责与用法见下列公开成员。

#### `DeducedSignature::DeducedSignature::BuildMoveOnlyOperations`（方法）

```cpp
constexpr Operations<R, Args...> BuildMoveOnlyOperations() noexcept
```

函数 `BuildMoveOnlyOperations`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::MoveOnlyOperationsHolder`（类型）

```cpp
struct MoveOnlyOperationsHolder<F, R(Args...)>
```

类型 `MoveOnlyOperationsHolder`：职责与用法见下列公开成员。

#### `DeducedSignature::DeducedSignature::InvokeObjectRef`（方法）

```cpp
R InvokeObjectRef(const void* state, Args&&... arguments)
```

函数 `InvokeObjectRef`：按参数完成对应操作。

- 参数 `state`：输入参数 `state`。
- 参数 `arguments`：输入参数 `arguments`。
- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::InvokeFunctionRef`（方法）

```cpp
R InvokeFunctionRef(const void* state, Args&&... arguments)
```

函数 `InvokeFunctionRef`：按参数完成对应操作。

- 参数 `state`：输入参数 `state`。
- 参数 `arguments`：输入参数 `arguments`。
- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::AllocateTarget`（方法）

```cpp
void* AllocateTarget()
```

函数 `AllocateTarget`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::DeallocateTarget`（方法）

```cpp
void DeallocateTarget(void* memory) noexcept
```

函数 `DeallocateTarget`：按参数完成对应操作。

- 参数 `memory`：输入参数 `memory`。
- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::AllocateRaw`（方法）

```cpp
inline void* AllocateRaw(SizeType size, SizeType alignment)
```

函数 `AllocateRaw`：按参数完成对应操作。

- 参数 `size`：输入参数 `size`。
- 参数 `alignment`：输入参数 `alignment`。
- 返回：操作结果。
#### `DeducedSignature::DeducedSignature::DeallocateRaw`（方法）

```cpp
inline void DeallocateRaw(void* memory, SizeType alignment) noexcept
```

函数 `DeallocateRaw`：按参数完成对应操作。

- 参数 `memory`：输入参数 `memory`。
- 参数 `alignment`：输入参数 `alignment`。
- 返回：操作结果。
#### `DeducedSignature::Delegate`（类型）

```cpp
class Delegate<R(Args...)>
```

类型擦除的可调用体（对标 std::function，更小的内联占用与更少的间接跳转）。

- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
#### `DeducedSignature::Delegate::Signature`（别名）

```cpp
using Signature = R(Args...)
```

签名类型。

#### `DeducedSignature::Delegate::ResultType`（别名）

```cpp
using ResultType = R
```

返回类型。

#### `DeducedSignature::Delegate::InlineCapacity`（字段）

```cpp
static constexpr SizeType InlineCapacity = DelegateDetail::InlineCapacity
```

内联缓冲字节数。

#### `DeducedSignature::Delegate::Delegate`（方法）

```cpp
Delegate() noexcept
```

函数 `Delegate`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::Delegate::Delegate`（方法）

```cpp
Delegate(std::nullptr_t) noexcept
```

用 nullptr 构造空委托（不持有目标）。

- 参数 `arg1`：仅接受 `std::nullptr_t` 的占位参数。
#### `DeducedSignature::Delegate::Delegate`（方法）

```cpp
Delegate(const Delegate& other)
```

函数 `Delegate`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::Delegate`（方法）

```cpp
Delegate(Delegate&& other) noexcept
```

函数 `Delegate`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::Delegate`（方法）

```cpp
Delegate(F&& callable)
```

函数 `Delegate`：按参数完成对应操作。

- 参数 `callable`：输入参数 `callable`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::~Delegate`（方法）

```cpp
~Delegate()
```

函数 `~Delegate`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::Delegate::operator`（方法）

```cpp
Delegate& operator=(const Delegate& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::operator`（方法）

```cpp
Delegate& operator=(Delegate&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::operator`（方法）

```cpp
Delegate& operator=(std::nullptr_t) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::operator`（方法）

```cpp
Delegate& operator=(F&& callable)
```

函数 `operator`：按参数完成对应操作。

- 参数 `callable`：输入参数 `callable`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::operator`（方法）

```cpp
R operator()(Args... arguments) const
```

调用目标；为空时抛 InvalidOperationException。

#### `DeducedSignature::Delegate::TryInvoke`（方法）

```cpp
bool TryInvoke(TResult& output, TArguments&&... arguments) const
```

目标非空时调用，返回是否真的调用了（不抛异常）。仅非 void 返回可用。

- 参数 `output`：结果写回位置。
- 参数 `arguments`：实参。
- 返回：调用了返回 true；为空返回 false 且不修改 output。
#### `DeducedSignature::Delegate::TryInvoke`（方法）

```cpp
bool TryInvoke(TArguments&&... arguments) const
```

目标非空时调用，返回是否真的调用了（不抛异常）。仅 void 返回可用。

- 参数 `arguments`：实参。
- 返回：调用了返回 true；为空返回 false。
#### `DeducedSignature::Delegate::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有目标。

#### `DeducedSignature::Delegate::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否有目标。

#### `DeducedSignature::Delegate::operator`（方法）

```cpp
bool operator==(std::nullptr_t) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::operator`（方法）

```cpp
bool operator!=(std::nullptr_t) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::Delegate::IsInline`（方法）

```cpp
bool IsInline() const noexcept
```

目标是否内联存放（未发生堆分配）。

#### `DeducedSignature::Delegate::TargetSize`（方法）

```cpp
SizeType TargetSize() const noexcept
```

目标可调用体的字节数；空时为 0。

#### `DeducedSignature::Delegate::TargetTypeToken`（方法）

```cpp
const void* TargetTypeToken() const noexcept
```

目标类型标记，可与 DelegateDetail::TagOf<T>() 比较。

#### `DeducedSignature::Delegate::HasTarget`（方法）

```cpp
bool HasTarget() const noexcept
```

目标是否为 T 类型。

#### `DeducedSignature::Delegate::Target`（方法）

```cpp
const RemoveCvRef<T>* Target() const noexcept
```

取目标指针；类型不匹配或为空时返回 nullptr。

#### `DeducedSignature::Delegate::Target`（方法）

```cpp
RemoveCvRef<T>* Target() noexcept
```

取目标指针（可变）；类型不匹配或为空时返回 nullptr。

#### `DeducedSignature::Delegate::Clear`（方法）

```cpp
void Clear() noexcept
```

清空目标。

#### `DeducedSignature::Delegate::Reset`（方法）

```cpp
void Reset() noexcept
```

清空目标（与 Clear 等价，保留 .NET 习惯命名）。

#### `DeducedSignature::Delegate::Reset`（方法）

```cpp
void Reset(F&& callable)
```

替换目标（强异常保证：构造失败时保持原值）。

#### `DeducedSignature::Delegate::Swap`（方法）

```cpp
void Swap(Delegate& other) noexcept
```

与另一个 Delegate 交换目标。

#### `DeducedSignature::Delegate::swap`（方法）

```cpp
friend void swap(Delegate& left, Delegate& right) noexcept
```

函数 `swap`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `DeducedSignature::Delegate`（方法）

```cpp
Delegate(F) -> Delegate<typename DelegateDetail::DeducedSignature<F>::Type>
```

函数 `Delegate`：按参数完成对应操作。

- 参数 `F`：输入参数 `F`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef`（类型）

```cpp
class DelegateRef<R(Args...)>
```

非拥有的可调用体视图（零分配，仅绑定左值）。

- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
#### `DeducedSignature::DelegateRef::Signature`（别名）

```cpp
using Signature = R(Args...)
```

签名类型。

#### `DeducedSignature::DelegateRef::ResultType`（别名）

```cpp
using ResultType = R
```

返回类型。

#### `DeducedSignature::DelegateRef::DelegateRef`（方法）

```cpp
DelegateRef() noexcept
```

函数 `DelegateRef`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DelegateRef::DelegateRef`（方法）

```cpp
DelegateRef(std::nullptr_t) noexcept
```

函数 `DelegateRef`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef::DelegateRef`（方法）

```cpp
DelegateRef(const DelegateRef&) noexcept
```

拷贝构造：复制目标引用（默认实现，仅复制轻量状态）。

- 参数 `other`：源委托。
#### `DeducedSignature::DelegateRef::operator`（方法）

```cpp
DelegateRef& operator=(const DelegateRef&) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const DelegateRef&`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef::operator`（方法）

```cpp
DelegateRef& operator=(std::nullptr_t) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef::DelegateRef`（方法）

```cpp
DelegateRef(R (*function)(Args...)) noexcept
```

绑定函数指针（含可隐式转换的 noexcept 函数指针）。

#### `DeducedSignature::DelegateRef::DelegateRef`（方法）

```cpp
DelegateRef(F&& callable) noexcept
```

绑定左值可调用体 / 函数引用；右值被约束排除，避免悬垂。

#### `DeducedSignature::DelegateRef::operator`（方法）

```cpp
R operator()(Args... arguments) const
```

调用目标；为空时抛 InvalidOperationException。

#### `DeducedSignature::DelegateRef::TryInvoke`（方法）

```cpp
bool TryInvoke(TResult& output, TArguments&&... arguments) const
```

目标非空时调用并写回结果（不抛异常）。仅非 void 返回可用。

#### `DeducedSignature::DelegateRef::TryInvoke`（方法）

```cpp
bool TryInvoke(TArguments&&... arguments) const
```

目标非空时调用（不抛异常）。仅 void 返回可用。

#### `DeducedSignature::DelegateRef::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DelegateRef::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

函数 `bool`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DelegateRef::operator`（方法）

```cpp
bool operator==(std::nullptr_t) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef::operator`（方法）

```cpp
bool operator!=(std::nullptr_t) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DelegateRef::Reset`（方法）

```cpp
void Reset() noexcept
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DelegateRef::Reset`（方法）

```cpp
void Reset(F&& callable) noexcept
```

重新绑定到另一个左值可调用体。

#### `DeducedSignature::DelegateRef::Swap`（方法）

```cpp
void Swap(DelegateRef& other) noexcept
```

函数 `Swap`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef::swap`（方法）

```cpp
friend void swap(DelegateRef& left, DelegateRef& right) noexcept
```

函数 `swap`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `DeducedSignature::DelegateRef`（方法）

```cpp
DelegateRef(F) -> DelegateRef<typename DelegateDetail::DeducedSignature<F>::Type>
```

函数 `DelegateRef`：按参数完成对应操作。

- 参数 `F`：输入参数 `F`。
- 返回：操作结果。
#### `DeducedSignature::MakeDelegateRef`（方法）

```cpp
DelegateRef<Signature> MakeDelegateRef(F&& callable) noexcept
```

函数 `MakeDelegateRef`：按参数完成对应操作。

- 参数 `callable`：输入参数 `callable`。
- 返回：操作结果。
#### `DeducedSignature::MakeDelegate`（方法）

```cpp
Delegate<Signature> MakeDelegate(F&& callable)
```

构造 Delegate（显式指定签名，便于在重载较多时消除歧义）。

#### `DeducedSignature::R`（方法）

```cpp
Delegate<R(Args...)> BindMember(C* object, R (C::*method)(Args...))
```

绑定成员函数（非 const）。

#### `DeducedSignature::R`（方法）

```cpp
Delegate<R(Args...)> BindMember(const C* object, R (C::*method)(Args...) const)
```

绑定成员函数（const）。

#### `DeducedSignature::MoveOnlyDelegate`（类型）

```cpp
class MoveOnlyDelegate<R(Args...)>
```

只移动的类型擦除可调用体（允许 move-only 捕获）。

- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
#### `DeducedSignature::MoveOnlyDelegate::Signature`（别名）

```cpp
using Signature = R(Args...)
```

别名 `Signature`：等价于声明中的目标类型。

#### `DeducedSignature::MoveOnlyDelegate::ResultType`（别名）

```cpp
using ResultType = R
```

别名 `ResultType`：等价于声明中的目标类型。

#### `DeducedSignature::MoveOnlyDelegate::InlineCapacity`（字段）

```cpp
static constexpr SizeType InlineCapacity = DelegateDetail::InlineCapacity
```

字段 `InlineCapacity`：保存所属类型的状态。

#### `DeducedSignature::MoveOnlyDelegate::MoveOnlyDelegate`（方法）

```cpp
MoveOnlyDelegate() noexcept
```

函数 `MoveOnlyDelegate`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::MoveOnlyDelegate`（方法）

```cpp
MoveOnlyDelegate(std::nullptr_t) noexcept
```

用 nullptr 构造空委托（不持有目标）。

- 参数 `arg1`：仅接受 `std::nullptr_t` 的占位参数。
#### `DeducedSignature::MoveOnlyDelegate::MoveOnlyDelegate`（方法）

```cpp
MoveOnlyDelegate(const MoveOnlyDelegate&)
```

函数 `MoveOnlyDelegate`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const MoveOnlyDelegate&`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::operator`（方法）

```cpp
MoveOnlyDelegate& operator=(const MoveOnlyDelegate&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const MoveOnlyDelegate&`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::MoveOnlyDelegate`（方法）

```cpp
MoveOnlyDelegate(MoveOnlyDelegate&& other) noexcept
```

函数 `MoveOnlyDelegate`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::operator`（方法）

```cpp
MoveOnlyDelegate& operator=(MoveOnlyDelegate&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::operator`（方法）

```cpp
MoveOnlyDelegate& operator=(std::nullptr_t) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::MoveOnlyDelegate`（方法）

```cpp
MoveOnlyDelegate(F&& callable)
```

函数 `MoveOnlyDelegate`：按参数完成对应操作。

- 参数 `callable`：输入参数 `callable`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::operator`（方法）

```cpp
MoveOnlyDelegate& operator=(F&& callable)
```

函数 `operator`：按参数完成对应操作。

- 参数 `callable`：输入参数 `callable`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::~MoveOnlyDelegate`（方法）

```cpp
~MoveOnlyDelegate()
```

函数 `~MoveOnlyDelegate`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::operator`（方法）

```cpp
R operator()(Args... arguments) const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::TryInvoke`（方法）

```cpp
bool TryInvoke(TResult& output, TArguments&&... arguments) const
```

函数 `requires`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `!std::is_void_v<TResult>`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::TryInvoke`（方法）

```cpp
bool TryInvoke(TArguments&&... arguments) const
```

目标非空时调用（void 返回版本），返回是否真的调用了（不抛异常）。

- 参数 `arguments`：实参，按委托签名转发。
- 返回：调用了返回 true；目标为空返回 false。
#### `DeducedSignature::MoveOnlyDelegate::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

函数 `bool`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::operator`（方法）

```cpp
bool operator==(std::nullptr_t) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::operator`（方法）

```cpp
bool operator!=(std::nullptr_t) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `nullptr_t`：输入参数 `nullptr_t`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::IsInline`（方法）

```cpp
bool IsInline() const noexcept
```

函数 `IsInline`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::TargetSize`（方法）

```cpp
SizeType TargetSize() const noexcept
```

函数 `TargetSize`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::TargetTypeToken`（方法）

```cpp
const void* TargetTypeToken() const noexcept
```

函数 `TargetTypeToken`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::HasTarget`（方法）

```cpp
bool HasTarget() const noexcept
```

函数 `HasTarget`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::Target`（方法）

```cpp
const RemoveCvRef<T>* Target() const noexcept
```

函数 `Target`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::Target`（方法）

```cpp
RemoveCvRef<T>* Target() noexcept
```

函数 `Target`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::Reset`（方法）

```cpp
void Reset() noexcept
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::Reset`（方法）

```cpp
void Reset(F&& callable)
```

函数 `Reset`：按参数完成对应操作。

- 参数 `callable`：输入参数 `callable`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::Swap`（方法）

```cpp
void Swap(MoveOnlyDelegate& other) noexcept
```

函数 `Swap`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate::swap`（方法）

```cpp
friend void swap(MoveOnlyDelegate& left, MoveOnlyDelegate& right) noexcept
```

函数 `swap`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `DeducedSignature::MoveOnlyDelegate`（方法）

```cpp
MoveOnlyDelegate(F) -> MoveOnlyDelegate<typename DelegateDetail::DeducedSignature<F>::Type>
```

函数 `MoveOnlyDelegate`：按参数完成对应操作。

- 参数 `F`：输入参数 `F`。
- 返回：操作结果。
#### `DeducedSignature::MakeMoveOnlyDelegate`（方法）

```cpp
MoveOnlyDelegate<Signature> MakeMoveOnlyDelegate(F&& callable)
```

函数 `MakeMoveOnlyDelegate`：按参数完成对应操作。

- 参数 `callable`：输入参数 `callable`。
- 返回：操作结果。
#### `DeducedSignature::DelegateList`（类型）

```cpp
class DelegateList<R(Args...)>
```

类型 `DelegateList`：职责与用法见下列公开成员。

#### `DeducedSignature::DelegateList::Handler`（别名）

```cpp
using Handler = Delegate<R(Args...)>
```

处理器类型。

#### `DeducedSignature::DelegateList::Token`（别名）

```cpp
using Token = UInt64
```

订阅令牌；0 表示无效。

#### `DeducedSignature::DelegateList::DelegateList`（方法）

```cpp
DelegateList()
```

函数 `DelegateList`：按参数完成对应操作。

- 返回：操作结果。
#### `DeducedSignature::DelegateList::Add`（方法）

```cpp
Token Add(Handler handler)
```

订阅一个处理器。

- 参数 `handler`：处理器（可为空，空处理器会被跳过但仍占用令牌）。
- 返回：订阅令牌，用于 Remove。
#### `DeducedSignature::DelegateList::Remove`（方法）

```cpp
bool Remove(Token token)
```

按令牌取消订阅。

- 参数 `token`：订阅令牌。
- 返回：移除成功返回 true；令牌不存在返回 false。
#### `DeducedSignature::DelegateList::Contains`（方法）

```cpp
bool Contains(Token token) const
```

令牌是否存在。

#### `DeducedSignature::DelegateList::Invoke`（方法）

```cpp
SizeType Invoke(Args... arguments) const
```

广播调用，返回实际调用的非空处理器数量。

- 参数 `arguments`：实参。
#### `DeducedSignature::DelegateList::InvokeReverse`（方法）

```cpp
SizeType InvokeReverse(Args... arguments) const
```

按订阅的**逆序**广播（事务回滚 / 栈式清理）。

- 参数 `arguments`：实参。
- 返回：实际调用的非空处理器数量。
#### `DeducedSignature::DelegateList::InvokeSafely`（方法）

```cpp
SizeType InvokeSafely(Args... arguments) const
```

带异常隔离的广播：单个处理器抛异常不影响后续处理器。

- 参数 `arguments`：实参。
- 返回：成功完成（未抛异常）的处理器数量。
- 说明：与 Invoke 的区别只在异常策略：Invoke 让异常向上传播并中断广播， InvokeSafely 逐个吞掉异常继续。无异常构建下等价于 Invoke。 适合「通知型」事件（日志、监控、UI 刷新），不适合需要事务性结果的场景。
#### `DeducedSignature::DelegateList::GetInvocationList`（方法）

```cpp
Collections::List<Handler> GetInvocationList() const
```

按订阅顺序返回当前处理器列表（对标 .NET GetInvocationList）。

#### `DeducedSignature::DelegateList::Broadcast`（方法）

```cpp
Collections::List<TResult> Broadcast(Args... arguments) const
```

广播调用并按订阅顺序收集返回值。仅非 void 返回可用。

- 参数 `arguments`：实参。
- 返回：各处理器返回值。
#### `DeducedSignature::DelegateList::Count`（方法）

```cpp
SizeType Count() const noexcept
```

处理器数量（含空处理器）。

#### `DeducedSignature::DelegateList::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有订阅者。

#### `DeducedSignature::DelegateList::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部订阅（令牌全部失效）。

## ASL/Core/EnumArray.h

#### `EnumIndexTraits`（类型）

```cpp
struct EnumIndexTraits {
```

枚举 → 下标的映射策略；为稀疏枚举特化此类。

- 类型参数 `TEnum`：枚举类型。
#### `EnumIndexTraits::Underlying`（别名）

```cpp
using Underlying = std::underlying_type_t<TEnum>
```

别名 `Underlying`：等价于声明中的目标类型。

#### `EnumIndexTraits::IndexOf`（方法）

```cpp
static constexpr SizeType IndexOf(TEnum value) noexcept
```

枚举值映射到 [0, N) 的下标；越界时返回任意 >= N 的值由容器处理。

#### `EnumIndexTraits::FromIndex`（方法）

```cpp
static constexpr TEnum FromIndex(SizeType index) noexcept
```

下标映射回枚举值（ForEach 遍历用）。

#### `EnumArray`（类型）

```cpp
class EnumArray final {
```

以枚举为键的编译期定长数组（零开销）。

- 类型参数 `TEnum`：枚举键类型。
- 类型参数 `T`：元素类型，需可默认构造。
- 类型参数 `N`：编译期容量。
#### `EnumArray::EnumType`（别名）

```cpp
using EnumType = TEnum
```

别名 `EnumType`：等价于声明中的目标类型。

#### `EnumArray::ValueType`（别名）

```cpp
using ValueType = T
```

别名 `ValueType`：等价于声明中的目标类型。

#### `EnumArray::TraitsType`（别名）

```cpp
using TraitsType = EnumIndexTraits<TEnum>
```

别名 `TraitsType`：等价于声明中的目标类型。

#### `EnumArray::Extent`（字段）

```cpp
static constexpr SizeType Extent = N
```

字段 `Extent`：保存所属类型的状态。

#### `EnumArray::EnumArray`（方法）

```cpp
constexpr EnumArray() noexcept
```

构造 `EnumArray`：按参数初始化实例。

#### `EnumArray::EnumArray`（方法）

```cpp
constexpr explicit EnumArray(const T& initial)
```

用同一个初值填充所有槽位。

#### `EnumArray::Count`（方法）

```cpp
static constexpr SizeType Count() noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::Size`（方法）

```cpp
static constexpr SizeType Size() noexcept
```

函数 `Size`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::IsEmpty`（方法）

```cpp
static constexpr bool IsEmpty() noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::Data`（方法）

```cpp
constexpr T* Data() noexcept
```

函数 `Data`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::Data`（方法）

```cpp
constexpr const T* Data() const noexcept
```

函数 `Data`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::operator`（方法）

```cpp
constexpr T& operator[](TEnum key) noexcept
```

无边界检查的枚举下标访问（与裸数组同构）。调用方保证键有效。

#### `EnumArray::operator`（方法）

```cpp
constexpr const T& operator[](TEnum key) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `EnumArray::At`（方法）

```cpp
T& At(TEnum key)
```

带边界检查的访问；无效键抛 ArgumentOutOfRange。

#### `EnumArray::At`（方法）

```cpp
const T& At(TEnum key) const
```

函数 `At`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `EnumArray::TryGet`（方法）

```cpp
constexpr bool TryGet(TEnum key, T& output) const noexcept(std::is_nothrow_copy_assignable_v<T>)
```

无异常访问；无效键返回 false 且不修改 output。

#### `EnumArray::Fill`（方法）

```cpp
constexpr void Fill(const T& value)
```

用同一个值填充全部槽位。

#### `EnumArray::ForEach`（方法）

```cpp
constexpr void ForEach(Visitor&& visitor) const
```

按 (枚举键, 值) 升序下标遍历。

#### `EnumArray::ForEach`（方法）

```cpp
constexpr void ForEach(Visitor&& visitor)
```

按 (枚举键, 值) 升序下标遍历（可写）。

#### `EnumArray::Swap`（方法）

```cpp
constexpr void Swap(EnumArray& other) noexcept(std::is_nothrow_swappable_v<std::array<T, N>>)
```

函数 `Swap`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EnumArray::size`（方法）

```cpp
constexpr SizeType size() const noexcept
```

函数 `size`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::empty`（方法）

```cpp
constexpr bool empty() const noexcept
```

函数 `empty`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::begin`（方法）

```cpp
constexpr T* begin() noexcept
```

函数 `begin`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::end`（方法）

```cpp
constexpr T* end() noexcept
```

函数 `end`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::begin`（方法）

```cpp
constexpr const T* begin() const noexcept
```

函数 `begin`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::end`（方法）

```cpp
constexpr const T* end() const noexcept
```

函数 `end`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::cbegin`（方法）

```cpp
constexpr const T* cbegin() const noexcept
```

函数 `cbegin`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumArray::cend`（方法）

```cpp
constexpr const T* cend() const noexcept
```

函数 `cend`：按参数完成对应操作。

- 返回：操作结果。
#### `Swap`（方法）

```cpp
constexpr void Swap(EnumArray<TEnum, T, N>& left, EnumArray<TEnum, T, N>& right) noexcept(noexcept(left.Swap(right)))
```

交换两个枚举数组。

## ASL/Core/EnumFlags.h

#### `EnumFlagsTraits`（类型）

```cpp
struct EnumFlagsTraits {
```

位标志的有效位集合；为自定义枚举特化以收紧 All()。

#### `EnumFlagsTraits::Underlying`（别名）

```cpp
using Underlying = std::underlying_type_t<TEnum>
```

别名 `Underlying`：等价于声明中的目标类型。

#### `EnumFlags`（类型）

```cpp
class EnumFlags final {
```

类型安全的枚举位标志集合。

- 类型参数 `TEnum`：枚举类型。
#### `EnumFlags::Underlying`（别名）

```cpp
using Underlying = std::underlying_type_t<TEnum>
```

底层整数类型（按无符号参与位运算）。

#### `EnumFlags::Mask`（别名）

```cpp
using Mask = std::make_unsigned_t<Underlying>
```

别名 `Mask`：等价于声明中的目标类型。

#### `EnumFlags::EnumFlags`（方法）

```cpp
constexpr EnumFlags() noexcept
```

构造 `EnumFlags`：按参数初始化实例。

#### `EnumFlags::EnumFlags`（方法）

```cpp
constexpr EnumFlags(TEnum value) noexcept : bits(MaskOf(value))
```

构造 `EnumFlags`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `EnumFlags::EnumFlags`（方法）

```cpp
constexpr explicit EnumFlags(Underlying raw) noexcept : bits(static_cast<Mask>(raw))
```

用底层位模式直接构造（不做枚举值映射）。

- 参数 `raw`：底层整数位模式。
#### `EnumFlags::All`（方法）

```cpp
static constexpr EnumFlags All() noexcept
```

全部有效位（由 EnumFlagsTraits 决定）。

#### `EnumFlags::FromRaw`（方法）

```cpp
static constexpr EnumFlags FromRaw(Underlying raw) noexcept
```

从底层整数位型构造（不额外校验是否超出有效位）。

#### `EnumFlags::Raw`（方法）

```cpp
constexpr Underlying Raw() const noexcept
```

原始位型。

#### `EnumFlags::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumFlags::bool`（方法）

```cpp
explicit constexpr operator bool() const noexcept
```

函数 `bool`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumFlags::Has`（方法）

```cpp
constexpr bool Has(TEnum flag) const noexcept
```

包含 flag 的**全部**位（flag 为 0 时恒 true）。

#### `EnumFlags::Has`（方法）

```cpp
constexpr bool Has(EnumFlags flags) const noexcept
```

函数 `Has`：按参数完成对应操作。

- 参数 `flags`：输入参数 `flags`。
- 返回：操作结果。
#### `EnumFlags::HasAll`（方法）

```cpp
constexpr bool HasAll(EnumFlags flags) const noexcept
```

函数 `HasAll`：按参数完成对应操作。

- 参数 `flags`：输入参数 `flags`。
- 返回：操作结果。
#### `EnumFlags::HasAny`（方法）

```cpp
constexpr bool HasAny(EnumFlags flags) const noexcept
```

与给定集合至少有一位重合。

#### `EnumFlags::Set`（方法）

```cpp
constexpr EnumFlags& Set(EnumFlags flags) noexcept
```

函数 `Set`：按参数完成对应操作。

- 参数 `flags`：输入参数 `flags`。
- 返回：操作结果。
#### `EnumFlags::Set`（方法）

```cpp
constexpr EnumFlags& Set(TEnum flag) noexcept
```

函数 `Set`：按参数完成对应操作。

- 参数 `flag`：输入参数 `flag`。
- 返回：操作结果。
#### `EnumFlags::Clear`（方法）

```cpp
constexpr EnumFlags& Clear(EnumFlags flags) noexcept
```

函数 `Clear`：按参数完成对应操作。

- 参数 `flags`：输入参数 `flags`。
- 返回：操作结果。
#### `EnumFlags::Clear`（方法）

```cpp
constexpr EnumFlags& Clear(TEnum flag) noexcept
```

函数 `Clear`：按参数完成对应操作。

- 参数 `flag`：输入参数 `flag`。
- 返回：操作结果。
#### `EnumFlags::Toggle`（方法）

```cpp
constexpr EnumFlags& Toggle(EnumFlags flags) noexcept
```

函数 `Toggle`：按参数完成对应操作。

- 参数 `flags`：输入参数 `flags`。
- 返回：操作结果。
#### `EnumFlags::Toggle`（方法）

```cpp
constexpr EnumFlags& Toggle(TEnum flag) noexcept
```

函数 `Toggle`：按参数完成对应操作。

- 参数 `flag`：输入参数 `flag`。
- 返回：操作结果。
#### `EnumFlags::Assign`（方法）

```cpp
constexpr EnumFlags& Assign(EnumFlags flags, bool enabled) noexcept
```

按布尔条件设置或清除。

#### `EnumFlags::ClearAll`（方法）

```cpp
constexpr EnumFlags& ClearAll() noexcept
```

函数 `ClearAll`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumFlags::Normalize`（方法）

```cpp
constexpr EnumFlags& Normalize() noexcept
```

只保留有效位（EnumFlagsTraits 声明的位）。

#### `EnumFlags::~`（方法）

```cpp
constexpr EnumFlags operator~() const noexcept
```

函数 `~`：按参数完成对应操作。

- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags operator|(EnumFlags other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags operator&(EnumFlags other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags operator^(EnumFlags other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags& operator|=(EnumFlags other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags& operator&=(EnumFlags other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags& operator^=(EnumFlags other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags& operator|=(TEnum value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags& operator&=(TEnum value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
constexpr EnumFlags& operator^=(TEnum value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
friend constexpr bool operator==(EnumFlags left, EnumFlags right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
friend constexpr bool operator!=(EnumFlags left, EnumFlags right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `EnumFlags::operator`（方法）

```cpp
friend constexpr bool operator<(EnumFlags left, EnumFlags right) noexcept
```

按有效位数量排序，便于放进有序容器。

#### `FlagsOf`（方法）

```cpp
constexpr EnumFlags<TEnum> FlagsOf(TEnum first, TRest... rest) noexcept
```

把若干枚举位合成集合（不注入全局运算符）。

#### `IsFlagSet`（方法）

```cpp
constexpr bool IsFlagSet(TEnum value, TEnum flag) noexcept
```

便捷判断：单个枚举值里是否含有 flag 的全部位。

## ASL/Core/Expected.h

#### `Unexpected`（类型）

```cpp
class Unexpected {
```

类型 `Unexpected`：职责与用法见下列公开成员。

#### `Unexpected::Unexpected`（方法）

```cpp
explicit Unexpected(const E& error) : errorValue(error)
```

提供 `Unexpected` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unexpected::Unexpected`（方法）

```cpp
explicit Unexpected(E&& error) noexcept(std::is_nothrow_move_constructible_v<E>) : errorValue(std::move(error))
```

提供 `Unexpected` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unexpected::Value`（方法）

```cpp
const E& Value() const noexcept
```

错误值（常量访问）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Unexpected::Value`（方法）

```cpp
E& Value() noexcept
```

错误值（可变访问）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MakeUnexpected`（方法）

```cpp
Unexpected<std::decay_t<E>> MakeUnexpected(E&& error) noexcept(std::is_nothrow_constructible_v<std::decay_t<E>, E&&>)
```

构造 Unexpected（便于推导错误类型）

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpectedValueBox`（类型）

```cpp
struct ExpectedValueBox {
```

成功值包装（让 T 与 E 同型时 variant 仍能区分）

#### `ExpectedValueBox::value`（字段）

```cpp
T value
```

保存 `value` 的状态；类型与取值范围见声明。

#### `ExpectedErrorBox`（类型）

```cpp
struct ExpectedErrorBox {
```

错误值包装（让 T 与 E 同型时 variant 仍能区分）

#### `ExpectedErrorBox::error`（字段）

```cpp
E error
```

保存 `error` 的状态；类型与取值范围见声明。

#### `Expected`（类型）

```cpp
class Expected {
```

类型 `Expected`：职责与用法见下列公开成员。

#### `Expected::ValueType`（别名）

```cpp
using ValueType = T
```

成功值类型

#### `Expected::ErrorType`（别名）

```cpp
using ErrorType = E
```

错误值类型

#### `Expected::Expected`（方法）

```cpp
Expected(const T& value) : state(std::in_place_index<0>, Implementation::ExpectedValueBox<T>{value})
```

提供 `Expected` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Expected`（方法）

```cpp
Expected(T&& value) noexcept(std::is_nothrow_move_constructible_v<T>) : state(std::in_place_index<0>, Implementation::ExpectedValueBox<T>{std::move(value)})
```

提供 `Expected` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Expected`（方法）

```cpp
Expected(const Unexpected<E>& error) : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{error.Value()})
```

提供 `Expected` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Expected`（方法）

```cpp
Expected(Unexpected<E>&& error) noexcept(std::is_nothrow_move_constructible_v<E>) : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{std::move(error.Value())})
```

提供 `Expected` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Success`（方法）

```cpp
static Expected Success(const T& value)
```

构造成功值（对应 std::expected 的 in-place 构造）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Failure`（方法）

```cpp
static Expected Failure(const E& error)
```

构造失败值

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::HasValue`（方法）

```cpp
bool HasValue() const noexcept
```

是否持有成功值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否持有成功值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Value`（方法）

```cpp
const T& Value() const
```

成功值（状态不匹配时抛 InvalidOperationException）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Value`（方法）

```cpp
T& Value()
```

成功值（可变访问）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Error`（方法）

```cpp
const E& Error() const
```

错误值（状态不匹配时抛 InvalidOperationException）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Error`（方法）

```cpp
E& Error()
```

错误值（可变访问）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::operator`（方法）

```cpp
const T& operator*() const
```

提供 `operator*` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::operator`（方法）

```cpp
const T* operator->() const
```

提供 `operator->` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::ValueOr`（方法）

```cpp
T ValueOr(const T& fallback) const
```

成功值或兜底值

- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::TryGetValue`（方法）

```cpp
bool TryGetValue(T& result) const
```

尝试取成功值

- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::TryGetError`（方法）

```cpp
bool TryGetError(E& result) const
```

尝试取错误值

- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Transform`（方法）

```cpp
auto Transform(TFunction&& function) const -> Expected<std::decay_t<std::invoke_result_t<TFunction, const T&>>, E>
```

对成功值做映射（对应 std::expected::transform）

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::AndThen`（方法）

```cpp
auto AndThen(TFunction&& function) const -> std::decay_t<std::invoke_result_t<TFunction, const T&>>
```

对成功值做一元绑定（对应 std::expected::and_then）

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::OrElse`（方法）

```cpp
auto OrElse(TFunction&& function) const -> std::decay_t<std::invoke_result_t<TFunction, const E&>>
```

错误时恢复（对应 std::expected::or_else）

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::TransformError`（方法）

```cpp
auto TransformError(TFunction&& function) const -> Expected<T, std::decay_t<std::invoke_result_t<TFunction, const E&>>>
```

对错误值做映射（对应 std::expected::transform_error）

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::operator`（方法）

```cpp
bool operator==(const Expected& other) const
```

提供 `operator==` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::operator`（方法）

```cpp
bool operator!=(const Expected& other) const
```

提供 `operator!=` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected`（类型）

```cpp
class Expected<void, E> {
```

类型 `Expected`：职责与用法见下列公开成员。

#### `Expected::ValueType`（别名）

```cpp
using ValueType = void
```

成功值类型

#### `Expected::ErrorType`（别名）

```cpp
using ErrorType = E
```

错误值类型

#### `Expected::Expected`（方法）

```cpp
Expected() noexcept : state(std::in_place_index<0>, std::monostate{})
```

提供 `Expected` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Expected`（方法）

```cpp
Expected(const Unexpected<E>& error) : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{error.Value()})
```

提供 `Expected` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Expected`（方法）

```cpp
Expected(Unexpected<E>&& error) noexcept(std::is_nothrow_move_constructible_v<E>) : state(std::in_place_index<1>, Implementation::ExpectedErrorBox<E>{std::move(error.Value())})
```

提供 `Expected` 相关的功能；具体语义见实现。

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Success`（方法）

```cpp
static Expected Success() noexcept
```

构造成功状态

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Failure`（方法）

```cpp
static Expected Failure(const E& error)
```

构造失败状态

- 参数 `error`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::HasValue`（方法）

```cpp
bool HasValue() const noexcept
```

是否成功

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否成功

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Value`（方法）

```cpp
void Value() const
```

断言成功（失败时抛 InvalidOperationException）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Error`（方法）

```cpp
const E& Error() const
```

错误值（状态不匹配时抛 InvalidOperationException）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::TryGetError`（方法）

```cpp
bool TryGetError(E& result) const
```

尝试取错误值

- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::Transform`（方法）

```cpp
auto Transform(TFunction&& function) const -> Expected<std::decay_t<std::invoke_result_t<TFunction>>, E>
```

成功时调用无参函数（对应 std::expected::transform）

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::OrElse`（方法）

```cpp
auto OrElse(TFunction&& function) const -> std::decay_t<std::invoke_result_t<TFunction, const E&>>
```

错误时恢复

- 参数 `function`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::operator`（方法）

```cpp
bool operator==(const Expected& other) const
```

提供 `operator==` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Expected::operator`（方法）

```cpp
bool operator!=(const Expected& other) const
```

提供 `operator!=` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/Half.h

#### `Half`（类型）

```cpp
class Half {
```

类型 `Half`：职责与用法见下列公开成员。

#### `Half::Half`（方法）

```cpp
constexpr Half() noexcept : bits(0)
```

提供 `Half` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Half::Half`（方法）

```cpp
Half(Float32 value) noexcept : bits(FloatToBits(value))
```

float → Half（隐式，对应 .NET 的 implicit operator Half(float)）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Half::Half`（方法）

```cpp
explicit Half(Float64 value) noexcept : bits(FloatToBits(static_cast<Float32>(value)))
```

double → Half（显式，避免意外的精度损失）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Half::FromBits`（方法）

```cpp
static constexpr Half FromBits(UInt16 rawBits) noexcept
```

由原始位模式构造（对应 BitConverter.UInt16BitsToHalf）

- 参数 `rawBits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Half::GetBits`（方法）

```cpp
constexpr UInt16 GetBits() const noexcept
```

取出原始位模式（对应 BitConverter.HalfToUInt16Bits）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Half::ToSingle`（方法）

```cpp
Float32 ToSingle() const noexcept
```

提供 `ToSingle` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Half::Float32`（方法）

```cpp
operator Float32() const noexcept
```

Half → float（隐式，对应 .NET 的 implicit operator float(Half)）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Half::Float64`（方法）

```cpp
explicit operator Float64() const noexcept
```

Half → double（显式）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Half::MaxValue`（字段）

```cpp
static const Half MaxValue
```

保存 `MaxValue` 的状态；类型与取值范围见声明。

#### `Half::MinValue`（字段）

```cpp
static const Half MinValue
```

保存 `MinValue` 的状态；类型与取值范围见声明。

#### `Half::Epsilon`（字段）

```cpp
static const Half Epsilon
```

保存 `Epsilon` 的状态；类型与取值范围见声明。

#### `Half::PositiveInfinity`（字段）

```cpp
static const Half PositiveInfinity
```

保存 `PositiveInfinity` 的状态；类型与取值范围见声明。

#### `Half::NegativeInfinity`（字段）

```cpp
static const Half NegativeInfinity
```

保存 `NegativeInfinity` 的状态；类型与取值范围见声明。

#### `Half::NaN`（字段）

```cpp
static const Half NaN
```

保存 `NaN` 的状态；类型与取值范围见声明。

#### `Half::Zero`（字段）

```cpp
static const Half Zero
```

保存 `Zero` 的状态；类型与取值范围见声明。

#### `Half::NegativeZero`（字段）

```cpp
static const Half NegativeZero
```

保存 `NegativeZero` 的状态；类型与取值范围见声明。

#### `Half::IsNaN`（方法）

```cpp
static bool IsNaN(Half value) noexcept
```

判断 `IsNaN` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::IsInfinity`（方法）

```cpp
static bool IsInfinity(Half value) noexcept
```

判断 `IsInfinity` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::IsPositiveInfinity`（方法）

```cpp
static bool IsPositiveInfinity(Half value) noexcept
```

判断 `IsPositiveInfinity` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::IsNegativeInfinity`（方法）

```cpp
static bool IsNegativeInfinity(Half value) noexcept
```

判断 `IsNegativeInfinity` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::IsFinite`（方法）

```cpp
static bool IsFinite(Half value) noexcept
```

判断 `IsFinite` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::IsNegative`（方法）

```cpp
static bool IsNegative(Half value) noexcept
```

判断 `IsNegative` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::IsNormal`（方法）

```cpp
static bool IsNormal(Half value) noexcept
```

判断 `IsNormal` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::IsSubnormal`（方法）

```cpp
static bool IsSubnormal(Half value) noexcept
```

判断 `IsSubnormal` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::CompareTo`（方法）

```cpp
Int32 CompareTo(Half other) const noexcept
```

提供 `CompareTo` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Half::Equals`（方法）

```cpp
bool Equals(Half other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Half::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Half::operator`（方法）

```cpp
bool operator==(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
bool operator!=(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
bool operator<(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
bool operator>(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
bool operator<=(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
bool operator>=(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half operator+(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half operator-(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half operator*(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half operator/(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half operator%(Half other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half operator-() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half& operator+=(Half other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half& operator-=(Half other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half& operator*=(Half other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half& operator/=(Half other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half& operator++() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Half::operator`（方法）

```cpp
Half& operator--() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Half::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Half::Parse`（方法）

```cpp
static Half Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Half::Parse`（方法）

```cpp
static Half Parse(const char* text)
```

解析浮点文本（C 字符串版，不构造 `String`）。

- 参数 `text`：以 '\0' 结尾的文本。
- 返回：解析结果。
#### `Half::TryParse`（方法）

```cpp
static bool TryParse(const String& text, Half& result)
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Half::TryParse`（方法）

```cpp
static bool TryParse(const char* text, Half& result)
```

解析浮点文本（C 字符串版，不构造 `String`）。

- 参数 `text`：以 '\0' 结尾的文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Half::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Half& result)
```

解析浮点文本的视图版（零拷贝）。

- 参数 `text`：文本视图。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Half::TryParse`（方法）

```cpp
static bool TryParse(const char* data, SizeType length, Half& result)
```

指针 + 长度核心：按索引裁剪空白后直接交给 `strtof`。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
- 说明：旧实现先 `Trim()`（首尾有空白时复制整串）再和三个 `String("NaN")` 之类的临时串比较，一次调用最多四次分配。
#### `FromBits`（方法）

```cpp
inline const Half Half::MaxValue = Half::FromBits(0x7BFF)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `x7BFF`：输入参数 `x7BFF`。
- 返回：操作结果。
#### `FromBits`（方法）

```cpp
inline const Half Half::MinValue = Half::FromBits(0xFBFF)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `xFBFF`：输入参数 `xFBFF`。
- 返回：操作结果。
#### `FromBits`（方法）

```cpp
inline const Half Half::Epsilon = Half::FromBits(0x0001)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `x0001`：输入参数 `x0001`。
- 返回：操作结果。
#### `FromBits`（方法）

```cpp
inline const Half Half::PositiveInfinity = Half::FromBits(0x7C00)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `x7C00`：输入参数 `x7C00`。
- 返回：操作结果。
#### `FromBits`（方法）

```cpp
inline const Half Half::NegativeInfinity = Half::FromBits(0xFC00)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `xFC00`：输入参数 `xFC00`。
- 返回：操作结果。
#### `FromBits`（方法）

```cpp
inline const Half Half::NaN = Half::FromBits(0x7E00)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `x7E00`：输入参数 `x7E00`。
- 返回：操作结果。
#### `FromBits`（方法）

```cpp
inline const Half Half::Zero = Half::FromBits(0x0000)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `x0000`：输入参数 `x0000`。
- 返回：操作结果。
#### `FromBits`（方法）

```cpp
inline const Half Half::NegativeZero = Half::FromBits(0x8000)
```

函数 `FromBits`：按参数完成对应操作。

- 参数 `x8000`：输入参数 `x8000`。
- 返回：操作结果。
## ASL/Core/Hash.h

#### `GoldenRatio64`（字段）

```cpp
static inline constexpr UInt64 GoldenRatio64 = 0x9E3779B97F4A7C15ull
```

黄金比例常数（64 位），用于哈希混合与斐波那契散列

#### `Mix64`（方法）

```cpp
inline constexpr UInt64 Mix64(UInt64 k) noexcept
```

执行 `Mix64` 定义的操作；具体语义见实现。

- 参数 `k`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUnaligned64`（方法）

```cpp
inline UInt64 ReadUnaligned64(const unsigned char* p) noexcept
```

执行 `ReadUnaligned64` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `p`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUnaligned32`（方法）

```cpp
inline UInt32 ReadUnaligned32(const unsigned char* p) noexcept
```

执行 `ReadUnaligned32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `p`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hashing`（类型）

```cpp
class Hashing {
```

哈希算法与组合工具（静态函数集合）

#### `Hashing::Fnv1a64`（方法）

```cpp
static inline constexpr UInt64 Fnv1a64(const void* data, SizeType length, UInt64 seed = 0xCBF29CE484222325ull) noexcept
```

FNV-1a 单次计算

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hashing::MurmurHash64`（方法）

```cpp
static inline UInt64 MurmurHash64(const void* data, SizeType length, UInt64 seed = 0) noexcept
```

MurmurHash3_x64_128 的第一个 64 位分量

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hashing::HashBytes`（方法）

```cpp
static inline UInt64 HashBytes(const void* data, SizeType length, UInt64 seed = 0) noexcept
```

提供 `HashBytes` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Hashing::HashCombine`（方法）

```cpp
static inline void HashCombine(UInt64& seed, UInt64 value) noexcept
```

把 value 混入已有哈希 seed（顺序敏感）

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Hashing::HashCombineAll`（方法）

```cpp
static inline UInt64 HashCombineAll(Args&&... args) noexcept
```

变参组合：HashCombineAll(a, b, c, ...)

- 参数 `args`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Hashing::HashRange`（方法）

```cpp
static inline UInt64 HashRange(Iterator first, Iterator last) noexcept
```

区间哈希（Boost.ContainerHash 的 hash_range 语义）：顺序敏感，长度不直接入盐。

- 参数 `first`：起始迭代器。
- 参数 `last`：结束迭代器。
- 返回：组合后的哈希值。
#### `Hashing::HashRange`（方法）

```cpp
static inline UInt64 HashRange(UInt64 seed, Iterator first, Iterator last) noexcept
```

从给定 seed 开始累加区间哈希。

- 参数 `seed`：初始种子。
- 参数 `first`：起始迭代器。
- 参数 `last`：结束迭代器。
- 返回：组合后的哈希值。
#### `Hash`（类型）

```cpp
struct Hash {
```

默认哈希函数对象。 特化方式： template <> struct ASL::Hash<MyType> { SizeType operator()(const MyType&) const noexcept {...} };

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const T& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DefaultHash`（别名）

```cpp
using DefaultHash = Hash<T>
```

便捷别名：容器默认使用

#### `Hash`（类型）

```cpp
struct Hash<std::basic_string<CharT, CharTraits, StringAllocator>> {
```

std::basic_string：按内容哈希

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const std::basic_string<CharT, CharTraits, StringAllocator>& value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hash`（类型）

```cpp
struct Hash<std::basic_string_view<CharT, CharTraits>> {
```

std::basic_string_view：按内容哈希

#### `Hash::operator`（方法）

```cpp
SizeType operator()(std::basic_string_view<CharT, CharTraits> value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hash`（类型）

```cpp
struct Hash<const char*> {
```

C 风格字符串：按内容而非地址哈希（便于把字面量作为键使用）

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const char* value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hash`（类型）

```cpp
struct Hash<char*> {
```

类型 `Hash`：职责与用法见下列公开成员。

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const char* value) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HashCombineAll`（方法）

```cpp
inline UInt64 Hashing::HashCombineAll(Args&&... args) noexcept
```

函数 `HashCombineAll`：按参数完成对应操作。

- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `HashRange`（方法）

```cpp
inline UInt64 Hashing::HashRange(Iterator first, Iterator last) noexcept
```

函数 `HashRange`：按参数完成对应操作。

- 参数 `first`：输入参数 `first`。
- 参数 `last`：输入参数 `last`。
- 返回：操作结果。
#### `HashRange`（方法）

```cpp
inline UInt64 Hashing::HashRange(UInt64 seed, Iterator first, Iterator last) noexcept
```

函数 `HashRange`：按参数完成对应操作。

- 参数 `seed`：输入参数 `seed`。
- 参数 `first`：输入参数 `first`。
- 参数 `last`：输入参数 `last`。
- 返回：操作结果。
#### `Fnv1a64Stream`（类型）

```cpp
class Fnv1a64Stream {
```

FNV-1a 增量计算器

#### `Fnv1a64Stream::Fnv1a64Stream`（方法）

```cpp
explicit Fnv1a64Stream(UInt64 seed = 0xCBF29CE484222325ull) noexcept : state(seed)
```

提供 `Fnv1a64Stream` 相关的功能；具体语义见实现。

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Fnv1a64Stream::Update`（方法）

```cpp
void Update(const void* data, SizeType length) noexcept
```

提供 `Update` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Fnv1a64Stream::Final`（方法）

```cpp
UInt64 Final() const noexcept
```

提供 `Final` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EqualTo`（类型）

```cpp
struct EqualTo {
```

类型 `EqualTo`：职责与用法见下列公开成员。

#### `EqualTo::operator`（方法）

```cpp
bool operator()(const T& lhs, const T& rhs) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Less`（类型）

```cpp
struct Less {
```

严格弱序比较器：容器默认使用 <

#### `Less::operator`（方法）

```cpp
bool operator()(const T& lhs, const T& rhs) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Greater`（类型）

```cpp
struct Greater {
```

反向比较器

#### `Greater::operator`（方法）

```cpp
bool operator()(const T& lhs, const T& rhs) const noexcept
```

提供 `operator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/IndexRange.h

#### `Index`（类型）

```cpp
class Index {
```

类型 `Index`：职责与用法见下列公开成员。

#### `Index::Index`（方法）

```cpp
constexpr Index() noexcept : value(0) , fromEnd(false)
```

提供 `Index` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Index::FromEnd`（方法）

```cpp
static constexpr Index FromEnd(Int32 indexValue) noexcept
```

从尾计数（^.NET 的 ^n 写法）

- 参数 `indexValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Index::FromStart`（方法）

```cpp
static constexpr Index FromStart(Int32 indexValue) noexcept
```

从输入构造或解析出 `FromStart` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `indexValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Index::Start`（方法）

```cpp
static constexpr Index Start() noexcept
```

Index.Start / Index.End（= ^0）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Index::End`（方法）

```cpp
static constexpr Index End() noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Index::Value`（方法）

```cpp
constexpr Int32 Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Index::IsFromEnd`（方法）

```cpp
constexpr bool IsFromEnd() const noexcept
```

判断 `IsFromEnd` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Index::GetOffset`（方法）

```cpp
constexpr SizeType GetOffset(SizeType length) const
```

换算成从头开始的偏移；超出 [0, length] 时抛异常

- 参数 `length`：长度（元素个数或字节数）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Index::operator`（方法）

```cpp
constexpr bool operator==(const Index& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Index::operator`（方法）

```cpp
constexpr bool operator!=(const Index& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Range`（类型）

```cpp
class Range {
```

类型 `Range`：职责与用法见下列公开成员。

#### `Range::OffsetAndLength`（类型）

```cpp
struct OffsetAndLength {
```

GetOffsetAndLength 的返回值（对应 .NET 的 (int Offset, int Length) 元组）

#### `Range::OffsetAndLength::Offset`（字段）

```cpp
SizeType Offset
```

保存 `Offset` 的状态；类型与取值范围见声明。

#### `Range::OffsetAndLength::Length`（字段）

```cpp
SizeType Length
```

保存 `Length` 的状态；类型与取值范围见声明。

#### `Range::Range`（方法）

```cpp
constexpr Range() noexcept : startIndex(Index::Start()) , endIndex(Index::End())
```

提供 `Range` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::Range`（方法）

```cpp
constexpr Range(Index start, Index end) noexcept : startIndex(start) , endIndex(end)
```

提供 `Range` 相关的功能；具体语义见实现。

- 参数 `start`：其类型与用途由方法签名决定。
- 参数 `end`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::All`（方法）

```cpp
static constexpr Range All() noexcept
```

Range.All —— 整个集合

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::StartAt`（方法）

```cpp
static constexpr Range StartAt(Index start) noexcept
```

提供 `StartAt` 相关的功能；具体语义见实现。

- 参数 `start`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::EndAt`（方法）

```cpp
static constexpr Range EndAt(Index end) noexcept
```

提供 `EndAt` 相关的功能；具体语义见实现。

- 参数 `end`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::Start`（方法）

```cpp
constexpr Index Start() const noexcept
```

提供 `Start` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::End`（方法）

```cpp
constexpr Index End() const noexcept
```

提供 `End` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::WithStart`（方法）

```cpp
Range WithStart(Index start) const noexcept
```

提供 `WithStart` 相关的功能；具体语义见实现。

- 参数 `start`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::WithEnd`（方法）

```cpp
Range WithEnd(Index end) const noexcept
```

提供 `WithEnd` 相关的功能；具体语义见实现。

- 参数 `end`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::GetOffsetAndLength`（方法）

```cpp
OffsetAndLength GetOffsetAndLength(SizeType length) const
```

换算成 (offset, length)；start > end 时抛异常（同 .NET）

- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Range::operator`（方法）

```cpp
constexpr bool operator==(const Range& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Range::operator`（方法）

```cpp
constexpr bool operator!=(const Range& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
## ASL/Core/Interfaces.h

#### `IComparable`（类型）

```cpp
class IComparable {
```

与 .NET `IComparable<T>` 对应：自身可与同类型比较，返回负 / 零 / 正

#### `IComparable::~IComparable`（方法）

```cpp
virtual ~IComparable()
```

提供 `~IComparable` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IComparable::CompareTo`（方法）

```cpp
virtual Int32 CompareTo(const T& other) const
```

提供 `CompareTo` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IEquatable`（类型）

```cpp
class IEquatable {
```

与 .NET `IEquatable<T>` 对应：避免走装箱比较

#### `IEquatable::~IEquatable`（方法）

```cpp
virtual ~IEquatable()
```

提供 `~IEquatable` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IEquatable::Equals`（方法）

```cpp
virtual bool Equals(const T& other) const
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IComparer`（类型）

```cpp
class IComparer {
```

与 .NET `IComparer<T>` 对应：外部比较器，用于排序 / 有序容器

#### `IComparer::~IComparer`（方法）

```cpp
virtual ~IComparer()
```

提供 `~IComparer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IComparer::Compare`（方法）

```cpp
virtual Int32 Compare(const T& x, const T& y) const
```

提供 `Compare` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Comparer`（类型）

```cpp
class Comparer : public IComparer<T> {
```

与 .NET `Comparer<T>` 对应：默认比较器的入口

#### `Comparer::Default`（方法）

```cpp
static const Comparer<T>& Default() noexcept
```

提供 `Default` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Comparer::Compare`（方法）

```cpp
Int32 Compare(const T& x, const T& y) const override
```

提供 `Compare` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/Math.h

#### `Math`（类型）

```cpp
class Math final {
```

类型 `Math`：职责与用法见下列公开成员。

#### `Math::PI`（字段）

```cpp
static constexpr double PI = 3.14159265358979323846
```

圆周率 π（约 3.14159）；用于圆面积、弧度换算及三角函数计算。

#### `Math::E`（字段）

```cpp
static constexpr double E = 2.71828182845904523536
```

自然对数的底 e（约 2.71828）；是指数函数 Exp 与自然对数 Log 的基底。

#### `Math::Tau`（字段）

```cpp
static constexpr double Tau = 6.28318530717958647692
```

一整圈的弧度数 2π（约 6.28319），等于 PI 的两倍；适合按周角表达旋转。

#### `Math::DegreesPerRadian`（字段）

```cpp
static constexpr double DegreesPerRadian = 57.2957795130823208768
```

每弧度对应的角度数 180/π（约 57.2958）；供 RadiansToDegrees 使用。

#### `Math::RadiansPerDegree`（字段）

```cpp
static constexpr double RadiansPerDegree = 0.01745329251994329577
```

每度对应的弧度数 π/180（约 0.0174533）；供 DegreesToRadians 使用。

#### `Math::Math`（方法）

```cpp
Math()
```

默认构造函数已删除：Math 是纯静态工具类，不允许实例化。

- 说明：全部成员均为 static，直接以类名限定调用即可，无需也不能创建实例。
#### `Math::Abs`（方法）

```cpp
static constexpr Int32 Abs(Int32 value) noexcept
```

返回 32 位有符号整数的绝对值；非负数原样返回。

- 参数 `value`：待取绝对值的 32 位整数，可正可负。
- 返回：value 的绝对值 |value|，正常情形下非负。
- 说明：Int32.MinValue 没有可表示的正数对应值，对其取负会溢出；需要覆盖该值时应先转为 Int64 再调用。
#### `Math::Abs`（方法）

```cpp
static constexpr Int64 Abs(Int64 value) noexcept
```

返回 64 位有符号整数的绝对值；非负数原样返回。

- 参数 `value`：待取绝对值的 64 位整数，可正可负。
- 返回：value 的绝对值 |value|，正常情形下非负。
- 说明：Int64.MinValue 没有可表示的正数对应值，对其取负会溢出；这是整型绝对值的固有限制。
#### `Math::Abs`（方法）

```cpp
static constexpr double Abs(double value) noexcept
```

返回双精度浮点数的绝对值，包括 -0.0 与无穷大的符号处理。

- 参数 `value`：待取绝对值的 double，可为负数、NaN 或无穷大。
- 返回：去掉负号后的 value；NaN 仍返回 NaN，负无穷返回正无穷。注意 -0.0 不满足小于 0 的条件，会原样返回。
#### `Math::Abs`（方法）

```cpp
static constexpr float Abs(float value) noexcept
```

返回单精度浮点数的绝对值。

- 参数 `value`：待取绝对值的 float，可为负数、NaN 或无穷大。
- 返回：去掉负号后的 value；NaN 仍返回 NaN。注意 -0.0f 不满足小于 0 的条件，会原样返回。
#### `Math::Abs`（方法）

```cpp
static constexpr T Abs(T value) noexcept
```

函数 `requires`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `!std::is_same_v<RemoveCv<T>, Int32> && !std::is_same_v<RemoveCv<T>, Int64>`。
- 参数 `value`：待取绝对值的整型值，适用除 Int32/Int64 外的所有 IntegralType（如 Int8、Int16、UInt32 等）。
- 返回：操作结果。
#### `Math::Sign`（方法）

```cpp
static constexpr Int32 Sign(Int32 value) noexcept
```

判断 32 位整数的符号方向，用于归一化为 -1/0/+1 的比较结果。

- 参数 `value`：待判断的 32 位整数。
- 返回：value 大于 0 返回 1，小于 0 返回 -1，等于 0 返回 0。
#### `Math::Sign`（方法）

```cpp
static constexpr Int64 Sign(Int64 value) noexcept
```

判断 64 位整数的符号方向。

- 参数 `value`：待判断的 64 位整数。
- 返回：value 大于 0 返回 1，小于 0 返回 -1，等于 0 返回 0。
#### `Math::Sign`（方法）

```cpp
static double Sign(double value) noexcept
```

判断双精度浮点数的符号，保留 NaN 传播语义。

- 参数 `value`：待判断的 double，可为 NaN、无穷大或 ±0.0。
- 返回：大于 0 返回 1.0，小于 0 返回 -1.0，±0.0 返回 0.0，NaN 返回 NaN。
#### `Math::Sqrt`（方法）

```cpp
static double Sqrt(double value) noexcept
```

计算非负实数的平方根，常用于距离、范数与方差计算。

- 参数 `value`：被开方数；仅非负数有实数结果，负数与 NaN 按 IEEE-754 传播。
- 返回：value 的非负平方根；负数和 NaN 返回 NaN，正无穷返回正无穷。
#### `Math::Cbrt`（方法）

```cpp
static double Cbrt(double value) noexcept
```

计算立方根；与 Sqrt 不同，负数同样有实数结果。

- 参数 `value`：被开方数，可为任意实数，包括负数。
- 返回：value 的立方根，符号与 value 相同；±0 与 ±∞ 原样返回。
#### `Math::Pow`（方法）

```cpp
static double Pow(double value, double power) noexcept
```

计算 value 的 power 次幂，支持浮点指数。

- 参数 `value`：底数；负底数搭配非整数指数会得到 NaN。
- 参数 `power`：指数，可为负数或小数；传 0 时结果为 1。
- 返回：value^power；具体定义域与溢出行为遵循 std::pow。
#### `Math::Exp`（方法）

```cpp
static double Exp(double value) noexcept
```

计算自然指数 e^value，用于增长模型、概率密度与指数分布。

- 参数 `value`：指数，可为任意实数；过大时结果溢出为正无穷。
- 返回：e 的 value 次幂，恒为正；value 为 -∞ 返回 0，+∞ 返回 +∞，NaN 返回 NaN。
#### `Math::Exp2`（方法）

```cpp
static double Exp2(double value) noexcept
```

2 的幂（对应 `Math.Exp2`）

- 参数 `value`：以 2 为底的指数，可为负数或小数。
- 返回：2^value；value 为 -∞ 返回 0，+∞ 返回 +∞。
#### `Math::Log`（方法）

```cpp
static double Log(double value) noexcept
```

计算自然对数 ln(value)，是 Exp 的反函数。

- 参数 `value`：真数，必须大于 0。
- 返回：ln(value)；value 为 0 返回 -∞，负数与 NaN 返回 NaN。
#### `Math::Log`（方法）

```cpp
static double Log(double value, double base) noexcept
```

计算以 base 为底的 value 的对数，按 ln(value)/ln(base) 实现。

- 参数 `value`：真数，必须大于 0。
- 参数 `base`：对数的底，必须大于 0 且不等于 1；取 1 会触发除零。
- 返回：log_base(value)；参数不合法时返回 ±∞ 或 NaN，遵循浮点除零规则。
#### `Math::Log2`（方法）

```cpp
static double Log2(double value) noexcept
```

计算以 2 为底的对数，适合分析二分次数与整数位宽。

- 参数 `value`：真数，必须大于 0。
- 返回：log2(value)；0 返回 -∞，负数与 NaN 返回 NaN。
#### `Math::Log10`（方法）

```cpp
static double Log10(double value) noexcept
```

计算以 10 为底的对数，适合十进制数量级与科学计数。

- 参数 `value`：真数，必须大于 0。
- 返回：log10(value)；0 返回 -∞，负数与 NaN 返回 NaN。
#### `Math::Sin`（方法）

```cpp
static double Sin(double value) noexcept
```

计算以弧度为单位的角度的正弦值，用于波形与旋转计算。

- 参数 `value`：弧度角，单位为弧度而非角度；可用 DegreesToRadians 先做转换。
- 返回：[-1, 1] 区间内的正弦值；±∞ 与 NaN 返回 NaN。
#### `Math::Cos`（方法）

```cpp
static double Cos(double value) noexcept
```

计算以弧度为单位的角度的余弦值。

- 参数 `value`：弧度角，单位为弧度而非角度。
- 返回：[-1, 1] 区间内的余弦值；±∞ 与 NaN 返回 NaN。
#### `Math::Tan`（方法）

```cpp
static double Tan(double value) noexcept
```

计算以弧度为单位的角度的正切值；在 π/2 + kπ 处有极点。

- 参数 `value`：弧度角；接近极点时结果绝对值急剧增大。
- 返回：sin(value)/cos(value)；±∞ 与 NaN 返回 NaN。
#### `Math::Asin`（方法）

```cpp
static double Asin(double value) noexcept
```

反正弦，是 Sin 在区间 [-π/2, π/2] 上的反函数。

- 参数 `value`：正弦值，定义域为 [-1, 1]。
- 返回：[-π/2, π/2] 弧度；|value| 大于 1 或为 NaN 时返回 NaN。
#### `Math::Acos`（方法）

```cpp
static double Acos(double value) noexcept
```

反余弦，是 Cos 在区间 [0, π] 上的反函数。

- 参数 `value`：余弦值，定义域为 [-1, 1]。
- 返回：[0, π] 弧度；|value| 大于 1 或为 NaN 时返回 NaN。
#### `Math::Atan`（方法）

```cpp
static double Atan(double value) noexcept
```

反正切，是 Tan 在区间 (-π/2, π/2) 上的反函数。

- 参数 `value`：任意实数正切值。
- 返回：(-π/2, π/2) 弧度；±∞ 分别趋近 ±π/2。
#### `Math::Atan2`（方法）

```cpp
static double Atan2(double y, double x) noexcept
```

由直角坐标求极角，能根据 y/x 的符号判定所在象限，优于单独使用 Atan(y/x)。

- 参数 `y`：纵坐标（正弦分量）。
- 参数 `x`：横坐标（余弦分量）。
- 返回：(-π, π] 弧度；两参数同为 0 时返回 0（由实现定义）。
#### `Math::Sinh`（方法）

```cpp
static double Sinh(double value) noexcept
```

双曲正弦，定义为 (e^x - e^-x)/2。

- 参数 `value`：双曲角，可为任意实数。
- 返回：与 value 同号的实数；±∞ 原样返回，NaN 返回 NaN。
#### `Math::Cosh`（方法）

```cpp
static double Cosh(double value) noexcept
```

双曲余弦，定义为 (e^x + e^-x)/2，恒不小于 1。

- 参数 `value`：双曲角，可为任意实数。
- 返回：不小于 1 的实数；±∞ 返回 +∞，NaN 返回 NaN。
#### `Math::Tanh`（方法）

```cpp
static double Tanh(double value) noexcept
```

双曲正切，定义为 sinh(value)/cosh(value)。

- 参数 `value`：双曲角，可为任意实数。
- 返回：(-1, 1) 区间内的值；±∞ 分别趋近 ±1。
#### `Math::Asinh`（方法）

```cpp
static double Asinh(double value) noexcept
```

反双曲正弦，在全体实数上有定义。

- 参数 `value`：任意实数。
- 返回：与 value 同号的双曲角；NaN 返回 NaN。
#### `Math::Acosh`（方法）

```cpp
static double Acosh(double value) noexcept
```

反双曲余弦，是 Cosh 在 [0, ∞) 上的反函数。

- 参数 `value`：定义域为 [1, ∞)，小于 1 时无实数结果。
- 返回：非负双曲角；value 小于 1 或为 NaN 时返回 NaN。
#### `Math::Atanh`（方法）

```cpp
static double Atanh(double value) noexcept
```

反双曲正切，是 Tanh 的反函数。

- 参数 `value`：定义域为 (-1, 1)，端点与区间外均超出定义域。
- 返回：任意实数；±1 分别返回 ±∞，|value| 大于 1 返回 NaN。
#### `Math::SinCos`（方法）

```cpp
static std::pair<double, double> SinCos(double value) noexcept
```

同时求正弦与余弦（比分别调用省一次范围归约）

- 参数 `value`：弧度角，单位为弧度；±∞ 与 NaN 时两个分量均为 NaN。
- 返回：first 为 sin、second 为 cos；用 std::pair 是为了让 Math.h 不依赖 Tuple.h（后者会拉进 String.h）。
#### `Math::DegreesToRadians`（方法）

```cpp
static double DegreesToRadians(double degrees) noexcept
```

把角度换算为弧度，供三角函数使用；换算系数为 π/180。

- 参数 `degrees`：以度为单位的角度，可为任意实数。
- 返回：degrees * π/180；即对应的弧度数，360 度换算为 2π。
#### `Math::RadiansToDegrees`（方法）

```cpp
static double RadiansToDegrees(double radians) noexcept
```

把弧度换算为角度；换算系数为 180/π，是 DegreesToRadians 的逆运算。

- 参数 `radians`：以弧度为单位的角度，可为任意实数。
- 返回：radians * 180/π；即对应的度数，2π 弧度换算为 360 度。
#### `Math::Floor`（方法）

```cpp
static double Floor(double value) noexcept
```

向下取整，返回不大于 value 的最大整数，结果仍以 double 表示。

- 参数 `value`：任意实数，可为负数、无穷大或 NaN。
- 返回：不大于 value 的最大整数；value 已是整数、±∞ 或 NaN 时原样返回。
#### `Math::Ceiling`（方法）

```cpp
static double Ceiling(double value) noexcept
```

向上取整，返回不小于 value 的最小整数，结果仍以 double 表示。

- 参数 `value`：任意实数，可为负数、无穷大或 NaN。
- 返回：不小于 value 的最小整数；value 已是整数、±∞ 或 NaN 时原样返回。
#### `Math::Truncate`（方法）

```cpp
static double Truncate(double value) noexcept
```

向零截断小数部分，正数向下、负数向上取整。

- 参数 `value`：任意实数，可为负数、无穷大或 NaN。
- 返回：去掉小数部分后的值；±∞ 与 NaN 原样返回。
#### `Math::Round`（方法）

```cpp
static double Round(double value) noexcept
```

银行家舍入：.NET Math.Round 的默认行为（0.5 舍到偶数）

- 参数 `value`：待舍入的实数，应为有限值；NaN 与无穷大会传播为 NaN。
- 返回：最接近 value 的整数（以 double 表示）；小数部分恰为 0.5 时舍到偶数。
- 说明：与 RoundAwayFromZero 的区别仅在 0.5 的处理：2.5 舍为 2，3.5 舍为 4。
#### `Math::Round`（方法）

```cpp
static double Round(double value, int digits) noexcept
```

保留指定小数位（银行家舍入）

- 参数 `value`：待舍入的实数，先乘以 10^digits 再舍入后还原。
- 参数 `digits`：保留的小数位数，可为负数（对十位、百位取整）；过大时缩放因子会溢出为无穷大。
- 返回：按 10^digits 缩放后舍入再还原的值。
- 说明：与 .NET 不同，本实现不校验 digits 范围（.NET 要求 0~15）。
#### `Math::RoundAwayFromZero`（方法）

```cpp
static double RoundAwayFromZero(double value) noexcept
```

四舍五入（0.5 一律远离零）

- 参数 `value`：待舍入的实数；NaN 与无穷大会传播为 NaN。
- 返回：最接近 value 的整数；2.5 返回 3，-2.5 返回 -3。
#### `Math::RoundAwayFromZero`（方法）

```cpp
static double RoundAwayFromZero(double value, int digits) noexcept
```

四舍五入并保留指定小数位，0.5 一律朝远离零的方向舍入。

- 参数 `value`：待舍入的实数，按 10^digits 缩放后处理。
- 参数 `digits`：保留的小数位数，可为负数；绝对值过大时缩放因子溢出。
- 返回：按 10^digits 缩放、舍入后再还原的值。
#### `Math::RoundToSignificantDigits`（方法）

```cpp
static T RoundToSignificantDigits(T value, int digits) noexcept
```

保留 digits 位有效数字

- 参数 `value`：待处理的浮点数，支持 float/double；0 与非有限值不参与舍入。
- 参数 `digits`：保留的有效数字位数，作用于 [0.5, 1) 区间的二进制尾数；值越大保留的精度越高。
- 返回：保留指定有效数字后的 value；value 为 0、无穷大或 NaN 时原样返回。
#### `Math::Min`（方法）

```cpp
static constexpr const T& Min(const T& left, const T& right) noexcept
```

返回两个值中较小者；仅依赖 `operator<`，因此适用于 String、DateTime 等任意可比较类型。

- 参数 `left`：候选值之一，通过小于运算与 right 比较。
- 参数 `right`：候选值之一。
- 返回：较小者的常量引用；两者相等时返回 left 的引用。
- 说明：不特殊处理 NaN：任一操作数为 NaN 时比较均为 false，结果是 left。这与 .NET Math.Min 的 NaN 语义不同。
#### `Math::Max`（方法）

```cpp
static constexpr const T& Max(const T& left, const T& right) noexcept
```

返回两个值中较大者；同样只要求类型支持 `operator<`。

- 参数 `left`：候选值之一，通过小于运算与 right 比较。
- 参数 `right`：候选值之一。
- 返回：较大者的常量引用；两者相等时返回 left 的引用。
- 说明：任一操作数为 NaN 时所有比较均为 false，结果是 left，与 .NET Math.Max 不同。
#### `Math::Clamp`（方法）

```cpp
static constexpr const T& Clamp(const T& value, const T& minimum, const T& maximum) noexcept
```

把 value 限制在 [minimum, maximum] 闭区间内，适用于任意可比较类型。

- 参数 `value`：待限制的值。
- 参数 `minimum`：区间下界。
- 参数 `maximum`：区间上界；调用方须保证 minimum 不大于 maximum，本函数不校验边界顺序。
- 返回：value 在区间内时返回其引用；小于下界返回 minimum 的引用，大于上界返回 maximum 的引用。
- 说明：任一参数为 NaN 时比较失败，直接返回 value 的引用；若 minimum 大于 maximum，结果不符合常规区间语义。
#### `Math::MaxMagnitude`（方法）

```cpp
static double MaxMagnitude(double left, double right) noexcept
```

按绝对值取较大者，NaN 传播（对应 `Math.MaxMagnitude`）

- 参数 `left`：第一个 double 操作数，可为负数或 ±∞。
- 参数 `right`：第二个 double 操作数，可为负数或 ±∞。
- 返回：绝对值更大的那个参数（保留其原始符号）。
- 说明：绝对值相等时返回两者中数值较大者；任一参数为 NaN 时返回 NaN。
#### `Math::MinMagnitude`（方法）

```cpp
static double MinMagnitude(double left, double right) noexcept
```

按绝对值取较小者，NaN 传播（对应 `Math.MinMagnitude`）

- 参数 `left`：第一个 double 操作数，可为负数或 ±∞。
- 参数 `right`：第二个 double 操作数，可为负数或 ±∞。
- 返回：绝对值更小的那个参数（保留其原始符号）。
- 说明：绝对值相等时返回两者中数值较小者；任一参数为 NaN 时返回 NaN。
#### `Math::Lerp`（方法）

```cpp
static constexpr T Lerp(T a, T b, T t) noexcept
```

线性插值，按 a + (b - a) * t 计算；常用于渐变、动画与数值平滑。

- 参数 `a`：插值起点，t 为 0 时取该值。
- 参数 `b`：插值终点，t 为 1 时取该值。
- 参数 `t`：插值系数，通常取 [0, 1]；本函数不裁剪，超出范围会外推。
- 返回：a + (b - a) * t；任一参数为 NaN 时结果为 NaN。
#### `Math::ApproximatelyEqual`（方法）

```cpp
static bool ApproximatelyEqual(T a, T b, T relativeTolerance = T(1e-9), T absoluteTolerance = T(1e-30)) noexcept
```

容差比较：先做绝对容差（处理接近 0 的情况），再做相对容差

#### `Math::UlpDistance`（方法）

```cpp
static Int64 UlpDistance(T a, T b) noexcept
```

ULP 距离：两个浮点数之间相差多少个可表示值，用于评估浮点精度误差。

- 参数 `a`：第一个浮点数，支持 float/double。
- 参数 `b`：第二个浮点数，须与 a 同类型。
- 返回：从 b 到 a 的有符号距离：a 大于 b 为正，小于为负，相等为 0。
- 说明：按位模式计算并处理符号位，因此 +0 与 -0 的距离为 0。
#### `Math::Decompose`（方法）

```cpp
static void Decompose(T value, T& mantissa, int& exponent) noexcept
```

分解为尾数（[0.5, 1)）与二进制指数：value = mantissa * 2^exponent

- 参数 `value`：待分解的浮点数，支持 float/double；传 0 时尾数为 0、指数为 0。
- 参数 `mantissa`：输出参数，接收 [0.5, 1) 区间的尾数，须为有效引用。
- 参数 `exponent`：输出参数，接收二进制指数，满足 value = mantissa * 2^exponent。
- 说明：本质是 std::frexp；结果通过两个输出参数返回，函数本身不返回值。
#### `Math::Compose`（方法）

```cpp
static T Compose(T mantissa, int exponent) noexcept
```

由尾数与指数构造：result = mantissa * 2^exponent

- 参数 `mantissa`：尾数，通常位于 [0.5, 1) 区间，可带符号。
- 参数 `exponent`：二进制指数，可正可负。
- 返回：mantissa * 2^exponent；本质是 std::ldexp。
- 说明：指数过大时结果溢出为 ±∞，过小时下溢为 0。
#### `Math::NextAfter`（方法）

```cpp
static T NextAfter(T from, T to) noexcept
```

取相邻可表示值（朝 to 的方向前进一个 ULP）

- 参数 `from`：起始浮点数。
- 参数 `to`：目标浮点数，决定推进方向；与 from 相等时不移动。
- 返回：从 from 朝 to 方向移动一个可表示值后的结果：to 较大则增大，较小则减小。
#### `Math::FastInverseSqrt`（方法）

```cpp
static float FastInverseSqrt(float value) noexcept
```

快速平方根倒数（Quake III 算法，精度要求不高的场合）

- 参数 `value`：待求倒平方根的正数，必须大于 0；0 或负数会得到无意义结果。
- 返回：1 / sqrt(value) 的近似值，相对误差约千分之一。
- 说明：适合图形与游戏等性能敏感场景；需要精确结果时请改用 1.0f / Sqrt(value)。
#### `Math::IsNaN`（方法）

```cpp
static constexpr bool IsNaN(T value) noexcept
```

判断浮点数是否为 NaN（非数），是检测无效计算结果的标准方式。

- 参数 `value`：待检测的浮点数，支持 float/double。
- 返回：仅当 value 为 NaN 时返回 true。
- 说明：实现为 value != value（NaN 不与自身相等），不依赖 cmath，因此可用于 constexpr。
#### `Math::IsInfinity`（方法）

```cpp
static constexpr bool IsInfinity(T value) noexcept
```

判断浮点数是否为正无穷或负无穷。

- 参数 `value`：待检测的浮点数，可为有限值、无穷大或 NaN。
- 返回：value 等于该类型的正或负无穷大时返回 true；有限值与 NaN 返回 false。
#### `Math::IsFinite`（方法）

```cpp
static constexpr bool IsFinite(T value) noexcept
```

判断浮点数是否为有限值，即既不是 NaN 也不是无穷大。

- 参数 `value`：待检测的浮点数。
- 返回：value 为有限值（含 ±0 与次正规数）时返回 true，NaN 或 ±∞ 返回 false。
#### `Math::IsNormal`（方法）

```cpp
static bool IsNormal(T value) noexcept
```

判断浮点数是否为规格化数：非 0、非次正规、非无穷、非 NaN。

- 参数 `value`：待检测的浮点数。
- 返回：std::fpclassify(value) 为 FP_NORMAL 时返回 true，否则返回 false。
#### `Math::IsSubnormal`（方法）

```cpp
static bool IsSubnormal(T value) noexcept
```

判断浮点数是否为次正规数：绝对值小于最小规格化数但不为 0。

- 参数 `value`：待检测的浮点数。
- 返回：std::fpclassify(value) 为 FP_SUBNORMAL 时返回 true，否则返回 false。
#### `Math::IEEERemainder`（方法）

```cpp
static double IEEERemainder(double value, double divisor) noexcept
```

IEEE 754 余数：结果符号跟随被除数，|结果| < |除数|

- 参数 `value`：被除数，可为任意实数。
- 参数 `divisor`：除数，必须非 0；为 0 时返回 NaN。
- 返回：value - n*divisor，其中 n 是距 value/divisor 最近的整数（平局取偶数），结果绝对值不超过 |divisor|/2。
- 说明：与 % 运算符不同：本函数按最近整数取余，% 按向零截断的整数取余。
#### `Math::FusedMultiplyAdd`（方法）

```cpp
static double FusedMultiplyAdd(double x, double y, double z) noexcept
```

融合乘加：只做一次舍入（对应 `Math.FusedMultiplyAdd`）

- 参数 `x`：第一个乘数。
- 参数 `y`：第二个乘数。
- 参数 `z`：加数；先算 x * y 再与 z 相加，中间不单独舍入。
- 返回：x * y + z。
#### `Math::ILogB`（方法）

```cpp
static Int32 ILogB(double value) noexcept
```

提取二进制指数（对应 `Math.ILogB`）

- 参数 `value`：正浮点数；0、无穷大与 NaN 按 std::ilogb 的特殊返回值处理。
- 返回：以 2 为底的指数（截断为整数）。
#### `Math::ScaleB`（方法）

```cpp
static double ScaleB(double value, Int32 exponent) noexcept
```

乘以 2 的整数次幂（对应 `Math.ScaleB`，不产生溢出中间值）

- 参数 `value`：待缩放的浮点数。
- 参数 `exponent`：2 的整数次幂指数，可负；过大或过小会使结果溢出为 ±∞ 或下溢为 0。
- 返回：value * 2^exponent。
#### `Math::ReciprocalEstimate`（方法）

```cpp
static double ReciprocalEstimate(double value) noexcept
```

倒数估计（对应 `Math.ReciprocalEstimate`）

- 参数 `value`：非零实数；传 0 时按浮点除零规则返回 ±∞。
- 返回：1 / value。
#### `Math::ReciprocalSqrtEstimate`（方法）

```cpp
static double ReciprocalSqrtEstimate(double value) noexcept
```

平方根倒数估计（对应 `Math.ReciprocalSqrtEstimate`）

- 参数 `value`：正实数；0 返回 +∞，负数返回 NaN。
- 返回：1 / sqrt(value)。
#### `Math::CopySign`（方法）

```cpp
static double CopySign(double value, double sign) noexcept
```

把 sign 的符号位复制到 value（对应 `Math.CopySign`）

- 参数 `value`：提供绝对值大小的浮点数。
- 参数 `sign`：提供符号位的浮点数；其数值大小被忽略，只取正负号。
- 返回：符号取自 sign 的 value。
#### `Math::BitIncrement`（方法）

```cpp
static double BitIncrement(double value) noexcept
```

下一个可表示的更大/更小浮点数（按位模式推进）

- 参数 `value`：起始浮点数；NaN 与 +∞ 原样返回，+0 返回最小次正规正数。
- 返回：向 +∞ 方向的最小增量。
#### `Math::BitDecrement`（方法）

```cpp
static double BitDecrement(double value) noexcept
```

下一个可表示的更小浮点数（按位模式递减）

- 参数 `value`：起始浮点数；NaN 与 -∞ 原样返回，+0 返回负的最小次正规数。
- 返回：向 -∞ 方向的最小增量。
#### `Math::BigMul`（方法）

```cpp
static constexpr Int64 BigMul(Int32 a, Int32 b) noexcept
```

32 位有符号乘法，结果不溢出（对应 `Math.BigMul(int, int)`）

- 参数 `a`：第一个 32 位有符号因数。
- 参数 `b`：第二个 32 位有符号因数。
- 返回：64 位乘积，可容纳两因数全部取值组合而不会溢出。
#### `Math::BigMul`（方法）

```cpp
static constexpr UInt64 BigMul(UInt32 a, UInt32 b) noexcept
```

32 位无符号乘法，结果不溢出（对应 `Math.BigMul(uint, uint)`）

- 参数 `a`：第一个 32 位无符号因数。
- 参数 `b`：第二个 32 位无符号因数。
- 返回：64 位乘积，无符号计算，不会发生溢出。
#### `Math::BigMul`（方法）

```cpp
static constexpr UInt64 BigMul(UInt64 a, UInt64 b, UInt64& low) noexcept
```

64 位无符号乘法的高 64 位，低 64 位写回 low（对应 `Math.BigMul(ulong, ulong, out ulong)`）

- 参数 `a`：第一个 64 位无符号因数。
- 参数 `b`：第二个 64 位无符号因数。
- 参数 `low`：接收乘积低 64 位。
- 返回：乘积的高 64 位。
#### `Math::BigMul`（方法）

```cpp
static constexpr Int64 BigMul(Int64 a, Int64 b, Int64& low) noexcept
```

64 位有符号乘法的高 64 位（按绝对值求积再按符号取补，避免补码高位符号扩展）

- 参数 `a`：第一个 64 位有符号因数。
- 参数 `b`：第二个 64 位有符号因数。
- 参数 `low`：接收乘积低 64 位。
- 返回：乘积的高 64 位。
#### `Math::DivRem`（方法）

```cpp
static constexpr std::pair<Int32, Int32> DivRem(Int32 a, Int32 b) noexcept
```

一次除法返回 (商, 余数)（对应 .NET Math.DivRem 的元组重载，32 位有符号）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 返回：first 为商，second 为余数。
#### `Math::DivRem`（方法）

```cpp
static constexpr std::pair<Int64, Int64> DivRem(Int64 a, Int64 b) noexcept
```

一次除法返回 (商, 余数)（64 位有符号）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 返回：first 为商，second 为余数。
#### `Math::DivRem`（方法）

```cpp
static constexpr std::pair<UInt32, UInt32> DivRem(UInt32 a, UInt32 b) noexcept
```

一次除法返回 (商, 余数)（32 位无符号）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 返回：first 为商，second 为余数。
#### `Math::DivRem`（方法）

```cpp
static constexpr std::pair<UInt64, UInt64> DivRem(UInt64 a, UInt64 b) noexcept
```

一次除法返回 (商, 余数)（64 位无符号）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 返回：first 为商，second 为余数。
#### `Math::DivRem`（方法）

```cpp
static constexpr Int32 DivRem(Int32 a, Int32 b, Int32& result) noexcept
```

一次除法同时得到商与余数（对应 `Math.DivRem(int, int, out int)`）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 参数 `result`：接收余数。
- 返回：商。
#### `Math::DivRem`（方法）

```cpp
static constexpr Int64 DivRem(Int64 a, Int64 b, Int64& result) noexcept
```

一次除法同时得到商与余数（64 位）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 参数 `result`：接收余数。
- 返回：商。
#### `Math::DivRem`（方法）

```cpp
static constexpr UInt32 DivRem(UInt32 a, UInt32 b, UInt32& result) noexcept
```

一次除法同时得到商与余数（无符号 32 位）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 参数 `result`：接收余数。
- 返回：商。
#### `Math::DivRem`（方法）

```cpp
static constexpr UInt64 DivRem(UInt64 a, UInt64 b, UInt64& result) noexcept
```

一次除法同时得到商与余数（无符号 64 位）

- 参数 `a`：被除数。
- 参数 `b`：除数。
- 参数 `result`：接收余数。
- 返回：商。
#### `Math::IsPowerOfTwo`（方法）

```cpp
static constexpr bool IsPowerOfTwo(UInt64 value) noexcept
```

判断无符号整数是否为 2 的整数次幂；按约定 0 不是 2 的幂。

- 参数 `value`：待检测的 64 位无符号整数。
- 返回：value 非零且二进制中恰有一个置位时返回 true，例如 1、2、4、8。
- 说明：依据 value & (value - 1) == 0 实现，为常数时间运算。
#### `Math::RoundUpToPowerOfTwo`（方法）

```cpp
static constexpr UInt64 RoundUpToPowerOfTwo(UInt64 value) noexcept
```

向上取整到 2 的整数次幂，常用于哈希表和内存池的容量对齐。

- 参数 `value`：待取整的无符号整数；不大于 1 时直接返回 1。
- 返回：不小于 value 的最小 2 的整数次幂；value 本身为 2 的幂时返回自身。
- 说明：当 value 大于 2^63 时结果溢出为 0，调用方需自行约束上限。
#### `Math::FloorLog2`（方法）

```cpp
static constexpr UInt32 FloorLog2(UInt64 value) noexcept
```

以 2 为底的整数对数（向下取整；0 返回 0）

- 参数 `value`：待取整的 64 位无符号整数，0 按约定处理。
- 返回：不超过 log2(value) 的最大整数，即最高置位位的序号；value 为 0 时返回 0。
- 说明：常量求值时走循环以保证 constexpr，运行时改用 CountLeadingZeros。
#### `Math::CeilLog2`（方法）

```cpp
static constexpr UInt32 CeilLog2(UInt64 value) noexcept
```

以 2 为底的整数对数（向上取整）

- 参数 `value`：待取整的 64 位无符号整数。
- 返回：不小于 log2(value) 的最小整数；value 不大于 1 时返回 0。
- 说明：常用于计算容纳 value 个槽位所需的二进制位数。
#### `Math::NextPowerOfTwo`（方法）

```cpp
static constexpr UInt64 NextPowerOfTwo(UInt64 value) noexcept
```

向上取整到下一个 2 的幂（与 RoundUpToPowerOfTwo 等价，语义更直白）

- 参数 `value`：待取整的无符号整数；不大于 1 时返回 1。
- 返回：不小于 value 的最小 2 的整数次幂。
#### `Math::GreatestCommonDivisor`（方法）

```cpp
static constexpr T GreatestCommonDivisor(T a, T b) noexcept
```

最大公约数（欧几里得，迭代版）

- 参数 `a`：第一个整数，符号被忽略，按绝对值参与计算。
- 参数 `b`：第二个整数，符号被忽略。
- 返回：a 与 b 绝对值的最大公约数，恒为非负；两者都为 0 时返回 0。
- 说明：时间复杂度为 O(log min(|a|, |b|))。
#### `Math::LeastCommonMultiple`（方法）

```cpp
static constexpr T LeastCommonMultiple(T a, T b) noexcept
```

最小公倍数（先除后乘，降低溢出概率）

- 参数 `a`：第一个整数，为 0 时结果是 0。
- 参数 `b`：第二个整数，为 0 时结果是 0。
- 返回：a 与 b 的最小公倍数（非负）；任一为 0 时返回 0。
- 说明：先除后乘只降低溢出概率，若最终结果超出 T 的范围仍会回绕，本函数不检测溢出。
#### `Math::CheckedAdd`（方法）

```cpp
static constexpr bool CheckedAdd(T a, T b, T& result) noexcept
```

加法；溢出返回 false

- 参数 `a`：第一个操作数。
- 参数 `b`：第二个操作数。
- 参数 `result`：输出参数，仅当未溢出时写入和；失败时保持原值。
- 返回：a + b 可由 T 表示时写入 result 并返回 true，否则返回 false。
- 说明：有符号类型分别检查上溢与下溢，无符号类型仅检查上溢，不依赖编译器扩展。
#### `Math::CheckedSubtract`（方法）

```cpp
static constexpr bool CheckedSubtract(T a, T b, T& result) noexcept
```

减法；溢出返回 false

- 参数 `a`：被减数。
- 参数 `b`：减数。
- 参数 `result`：输出参数，仅当未溢出时写入差；失败时保持原值。
- 返回：a - b 可由 T 表示时写入 result 并返回 true；无符号下溢或有符号越界时返回 false。
#### `Math::CheckedMultiply`（方法）

```cpp
static constexpr bool CheckedMultiply(T a, T b, T& result) noexcept
```

乘法；溢出返回 false

- 参数 `a`：第一个因数。
- 参数 `b`：第二个因数。
- 参数 `result`：输出参数，仅当未溢出时写入乘积；失败时保持原值。
- 返回：a * b 可由 T 表示时写入 result 并返回 true，否则返回 false。
- 说明：对 -1 乘以最小负数等特殊组合做了显式判断，避免除法检查失效。
#### `Math::ModPower`（方法）

```cpp
static U ModPower(U base, U exponent, U modulus) noexcept
```

快速幂取模：(base ^ exponent) mod modulus

- 参数 `base`：底数，先对 modulus 取模再参与运算。
- 参数 `exponent`：非负整数指数，采用平方求幂，复杂度 O(log exponent)。
- 参数 `modulus`：模数，应大于 1；为 0 或 1 时不进入循环直接返回 0。
- 返回：(base ^ exponent) mod modulus；modulus 为 0 或 1 时返回 0。
#### `Math::IsPrime`（方法）

```cpp
static bool IsPrime(UInt64 value) noexcept
```

素性检测：对 64 位无符号整数是确定性的（Miller-Rabin，固定基）

- 参数 `value`：待检测的 64 位无符号整数；小于 2 时直接返回 false。
- 返回：value 为素数时返回 true，合数或小于 2 时返回 false。
- 说明：先用小素数试除，再以固定见证集做 Miller-Rabin，对整个 UInt64 范围无概率误判。
#### `Math::IntegerSquareRoot`（方法）

```cpp
static UInt64 IntegerSquareRoot(UInt64 value) noexcept
```

整数平方根（牛顿迭代，向下取整）

- 参数 `value`：非负 64 位整数；小于 2 时直接返回自身。
- 返回：不超过 sqrt(value) 的最大整数，保证 result * result <= value。
- 说明：牛顿迭代收敛快，结果满足 result^2 <= value < (result+1)^2。
#### `Math::IsPerfectSquare`（方法）

```cpp
static bool IsPerfectSquare(UInt64 value) noexcept
```

判断是否为完全平方数

- 参数 `value`：非负 64 位整数。
- 返回：存在整数 r 满足 r * r == value 时返回 true；0 与 1 视为完全平方数。
#### `Math::CheckedFactorial`（方法）

```cpp
static bool CheckedFactorial(UInt32 n, UInt64& result) noexcept
```

阶乘（溢出返回 false）

- 参数 `n`：阶数，支持 0 与 1（阶乘为 1）。
- 参数 `result`：输出参数，成功时接收 n 的阶乘；失败时其值不确定。
- 返回：n! 能用 UInt64 表示时写入 result 并返回 true，溢出时返回 false。
- 说明：n 大于 20 时 n! 必然超出 UInt64，函数会在累乘过程中检测到并返回 false。
#### `Math::CheckedBinomial`（方法）

```cpp
static bool CheckedBinomial(UInt32 n, UInt32 k, UInt64& result) noexcept
```

组合数 C(n, k)（溢出返回 false）

- 参数 `n`：总元素个数。
- 参数 `k`：选取个数，大于 n 时返回 false。
- 参数 `result`：输出参数，成功时接收 C(n, k)；失败时其值不确定。
- 返回：C(n, k) 可用 UInt64 表示时写入 result 并返回 true，否则返回 false。
- 说明：先用 C(n, k) = C(n, n-k) 缩小 k，再以先乘后除的方式累乘并检测溢出。
#### `Math::Hypot`（方法）

```cpp
static double Hypot(double x, double y) noexcept
```

稳定计算 sqrt(x²+y²)（对应 `std::hypot` / Boost.Math 的 `hypot`；避免中间平方溢出）。

- 参数 `x`：直角边 x。
- 参数 `y`：直角边 y。
- 返回：斜边长度；出现无穷大/NaN 时遵循 IEEE-754 传播规则。
#### `Math::Exp10`（方法）

```cpp
static double Exp10(double value) noexcept
```

计算 10 的 value 次幂（对应 C/POSIX `exp10` / Boost.Math 的 `pow(10, x)`）。

- 参数 `value`：指数。
- 返回：10^value。
#### `Math::ReverseBits32`（方法）

```cpp
static constexpr UInt32 ReverseBits32(UInt32 value) noexcept
```

位反转（用于 FFT 等）

- 参数 `value`：待反转的 32 位无符号整数。
- 返回：二进制位序完全颠倒后的值：最低位变为最高位，依此类推。
- 说明：通过分治掩码交换完成，为常数时间操作，常用于 FFT 的位反转置换。
## ASL/Core/MathF.h

#### `MathF`（类型）

```cpp
class MathF final {
```

类型 `MathF`：职责与用法见下列公开成员。

#### `MathF::E`（字段）

```cpp
static constexpr Float32 E = 2.71828175f
```

保存 `E` 的状态；类型与取值范围见声明。

#### `MathF::PI`（字段）

```cpp
static constexpr Float32 PI = 3.14159274f
```

保存 `PI` 的状态；类型与取值范围见声明。

#### `MathF::Tau`（字段）

```cpp
static constexpr Float32 Tau = 6.28318548f
```

保存 `Tau` 的状态；类型与取值范围见声明。

#### `MathF::epsilon`（方法）

```cpp
static constexpr Float32 Epsilon = std::numeric_limits<Float32>::epsilon()
```

保存 `Epsilon` 的状态；类型与取值范围见声明。

#### `MathF::infinity`（方法）

```cpp
static constexpr Float32 PositiveInfinity = std::numeric_limits<Float32>::infinity()
```

保存 `PositiveInfinity` 的状态；类型与取值范围见声明。

#### `MathF::infinity`（方法）

```cpp
static constexpr Float32 NegativeInfinity = -std::numeric_limits<Float32>::infinity()
```

保存 `NegativeInfinity` 的状态；类型与取值范围见声明。

#### `MathF::quiet_NaN`（方法）

```cpp
static constexpr Float32 NaN = std::numeric_limits<Float32>::quiet_NaN()
```

保存 `NaN` 的状态；类型与取值范围见声明。

#### `MathF::Abs`（方法）

```cpp
static constexpr Float32 Abs(Float32 value) noexcept
```

提供 `Abs` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Sign`（方法）

```cpp
static Int32 Sign(Float32 value)
```

提供 `Sign` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::CopySign`（方法）

```cpp
static Float32 CopySign(Float32 value, Float32 sign) noexcept
```

提供 `CopySign` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `sign`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Sin`（方法）

```cpp
static Float32 Sin(Float32 value) noexcept
```

提供 `Sin` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Cos`（方法）

```cpp
static Float32 Cos(Float32 value) noexcept
```

提供 `Cos` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Tan`（方法）

```cpp
static Float32 Tan(Float32 value) noexcept
```

提供 `Tan` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Asin`（方法）

```cpp
static Float32 Asin(Float32 value) noexcept
```

提供 `Asin` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Acos`（方法）

```cpp
static Float32 Acos(Float32 value) noexcept
```

提供 `Acos` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Atan`（方法）

```cpp
static Float32 Atan(Float32 value) noexcept
```

提供 `Atan` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Atan2`（方法）

```cpp
static Float32 Atan2(Float32 y, Float32 x) noexcept
```

提供 `Atan2` 相关的功能；具体语义见实现。

- 参数 `y`：纵坐标（行）。
- 参数 `x`：横坐标（列）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Sinh`（方法）

```cpp
static Float32 Sinh(Float32 value) noexcept
```

提供 `Sinh` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Cosh`（方法）

```cpp
static Float32 Cosh(Float32 value) noexcept
```

提供 `Cosh` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Tanh`（方法）

```cpp
static Float32 Tanh(Float32 value) noexcept
```

提供 `Tanh` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Asinh`（方法）

```cpp
static Float32 Asinh(Float32 value) noexcept
```

提供 `Asinh` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Acosh`（方法）

```cpp
static Float32 Acosh(Float32 value) noexcept
```

提供 `Acosh` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Atanh`（方法）

```cpp
static Float32 Atanh(Float32 value) noexcept
```

提供 `Atanh` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::SinCos`（方法）

```cpp
static ValueTuple<Float32, Float32> SinCos(Float32 value) noexcept
```

对应 .NET 的 (float Sin, float Cos) 元组

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Exp`（方法）

```cpp
static Float32 Exp(Float32 value) noexcept
```

提供 `Exp` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Exp2`（方法）

```cpp
static Float32 Exp2(Float32 value) noexcept
```

2 的幂（对应 `MathF.Exp2`）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Log`（方法）

```cpp
static Float32 Log(Float32 value) noexcept
```

输出 `Log` 对应的日志级别消息。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Log`（方法）

```cpp
static Float32 Log(Float32 value, Float32 base) noexcept
```

输出 `Log` 对应的日志级别消息。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `base`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Log2`（方法）

```cpp
static Float32 Log2(Float32 value) noexcept
```

提供 `Log2` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Log10`（方法）

```cpp
static Float32 Log10(Float32 value) noexcept
```

提供 `Log10` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Pow`（方法）

```cpp
static Float32 Pow(Float32 value, Float32 power) noexcept
```

提供 `Pow` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `power`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Sqrt`（方法）

```cpp
static Float32 Sqrt(Float32 value) noexcept
```

提供 `Sqrt` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Cbrt`（方法）

```cpp
static Float32 Cbrt(Float32 value) noexcept
```

提供 `Cbrt` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::FusedMultiplyAdd`（方法）

```cpp
static Float32 FusedMultiplyAdd(Float32 x, Float32 y, Float32 z) noexcept
```

提供 `FusedMultiplyAdd` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 参数 `z`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::IEEERemainder`（方法）

```cpp
static Float32 IEEERemainder(Float32 value, Float32 divisor) noexcept
```

提供 `IEEERemainder` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `divisor`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::ILogB`（方法）

```cpp
static Int32 ILogB(Float32 value) noexcept
```

提供 `ILogB` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::ScaleB`（方法）

```cpp
static Float32 ScaleB(Float32 value, Int32 exponent) noexcept
```

提供 `ScaleB` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `exponent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::ReciprocalEstimate`（方法）

```cpp
static Float32 ReciprocalEstimate(Float32 value) noexcept
```

提供 `ReciprocalEstimate` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::ReciprocalSqrtEstimate`（方法）

```cpp
static Float32 ReciprocalSqrtEstimate(Float32 value) noexcept
```

提供 `ReciprocalSqrtEstimate` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Floor`（方法）

```cpp
static Float32 Floor(Float32 value) noexcept
```

提供 `Floor` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Ceiling`（方法）

```cpp
static Float32 Ceiling(Float32 value) noexcept
```

提供 `Ceiling` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Truncate`（方法）

```cpp
static Float32 Truncate(Float32 value) noexcept
```

提供 `Truncate` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Round`（方法）

```cpp
static Float32 Round(Float32 value, int digits, MidpointRounding mode) noexcept
```

函数 `Round`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `digits`：输入参数 `digits`。
- 参数 `mode`：输入参数 `mode`。
- 返回：操作结果。
#### `MathF::Round`（方法）

```cpp
static Float32 Round(Float32 value, int digits) noexcept
```

提供 `Round` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `digits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Round`（方法）

```cpp
static Float32 Round(Float32 value, MidpointRounding mode) noexcept
```

提供 `Round` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `mode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Round`（方法）

```cpp
static Float32 Round(Float32 value) noexcept
```

提供 `Round` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Max`（方法）

```cpp
static Float32 Max(Float32 left, Float32 right) noexcept
```

提供 `Max` 相关的功能；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Min`（方法）

```cpp
static Float32 Min(Float32 left, Float32 right) noexcept
```

提供 `Min` 相关的功能；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Clamp`（方法）

```cpp
static Float32 Clamp(Float32 value, Float32 minimum, Float32 maximum) noexcept
```

把值限制在 [minimum, maximum] 内（对应 MathF.Clamp；NaN 传播）。

- 参数 `value`：待限制的值。
- 参数 `minimum`：下界。
- 参数 `maximum`：上界。
- 返回：限制后的值。
#### `MathF::MaxMagnitude`（方法）

```cpp
static Float32 MaxMagnitude(Float32 left, Float32 right) noexcept
```

提供 `MaxMagnitude` 相关的功能；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::MinMagnitude`（方法）

```cpp
static Float32 MinMagnitude(Float32 left, Float32 right) noexcept
```

提供 `MinMagnitude` 相关的功能；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::BitIncrement`（方法）

```cpp
static Float32 BitIncrement(Float32 value) noexcept
```

提供 `BitIncrement` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::BitDecrement`（方法）

```cpp
static Float32 BitDecrement(Float32 value) noexcept
```

提供 `BitDecrement` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MathF::Hypot`（方法）

```cpp
static Float32 Hypot(Float32 x, Float32 y) noexcept
```

稳定计算 sqrt(x²+y²)（单精度版，对应 `std::hypot(float,float)` / Boost.Math）。

- 参数 `x`：直角边 x。
- 参数 `y`：直角边 y。
- 返回：斜边长度。
#### `MathF::Exp10`（方法）

```cpp
static Float32 Exp10(Float32 value) noexcept
```

计算 10 的 value 次幂（单精度版，对应 C/POSIX `exp10f` / Boost.Math）。

- 参数 `value`：指数。
- 返回：10^value。
#### `MathF::ToBits`（方法）

```cpp
static UInt32 ToBits(Float32 value) noexcept
```

提供 `ToBits` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `MathF::FromBits`（方法）

```cpp
static Float32 FromBits(UInt32 bits) noexcept
```

从输入构造或解析出 `FromBits` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/NativeHandle.h

#### `NativeHandle`（类型）

```cpp
class NativeHandle final {
```

.NET System.IntPtr 风格的句柄值包装：非拥有、不负责释放资源。

- 说明：ASL::IntPtr 是 void* 别名；本类内部保存 ASL::NativeInteger（地址宽度整数）， 只在构造与 ToPointer 时和 void* 互转。指针与整数之间的 reinterpret_cast 不是 常量表达式，因此涉及互转的成员不是 constexpr；纯整数运算成员仍是 constexpr。
#### `NativeHandle::NativeHandle`（方法）

```cpp
constexpr NativeHandle() noexcept
```

构造 `NativeHandle`：按参数初始化实例。

#### `NativeHandle::NativeHandle`（方法）

```cpp
explicit NativeHandle(IntPtr value) noexcept : value_(reinterpret_cast<NativeInteger>(value))
```

构造 `NativeHandle`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `NativeHandle::NativeHandle`（方法）

```cpp
constexpr NativeHandle(T) noexcept : value_(0)
```

用 `nullptr` 构造空句柄（值为 0）。

- 参数 `arg1`：仅接受 `std::nullptr_t` 的占位参数。
#### `NativeHandle::NativeHandle`（方法）

```cpp
constexpr explicit NativeHandle(T value) noexcept : value_(static_cast<NativeInteger>(value))
```

用整数值构造句柄（显式转换，避免与指针隐式互转）。

- 参数 `value`：句柄数值，按 `NativeInteger` 宽度保存。
#### `NativeHandle::IntPtr`（方法）

```cpp
operator IntPtr() const noexcept
```

函数 `IntPtr`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::ToPointer`（方法）

```cpp
IntPtr ToPointer() const noexcept
```

函数 `ToPointer`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::ToInt64`（方法）

```cpp
constexpr Int64 ToInt64() const noexcept
```

函数 `ToInt64`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::IsZero`（方法）

```cpp
constexpr bool IsZero() const noexcept
```

函数 `IsZero`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::bool`（方法）

```cpp
constexpr explicit operator bool() const noexcept
```

函数 `bool`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::Zero`（方法）

```cpp
constexpr static NativeHandle Zero() noexcept
```

函数 `Zero`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::Size`（方法）

```cpp
constexpr static SizeType Size() noexcept
```

函数 `Size`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::Add`（方法）

```cpp
constexpr NativeHandle Add(Int32 offset) const noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::Add`（方法）

```cpp
constexpr NativeHandle Add(Int64 offset) const noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::Add`（方法）

```cpp
constexpr NativeHandle Add(NativeHandle offset) const noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::Subtract`（方法）

```cpp
constexpr NativeHandle Subtract(Int32 offset) const noexcept
```

函数 `Subtract`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::Subtract`（方法）

```cpp
constexpr NativeHandle Subtract(NativeHandle offset) const noexcept
```

函数 `Subtract`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::Add`（方法）

```cpp
constexpr static NativeHandle Add(NativeHandle pointer, Int32 offset) noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `pointer`：输入参数 `pointer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::Add`（方法）

```cpp
constexpr static NativeHandle Add(NativeHandle pointer, NativeHandle offset) noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `pointer`：输入参数 `pointer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::Subtract`（方法）

```cpp
constexpr static NativeHandle Subtract(NativeHandle pointer, Int32 offset) noexcept
```

函数 `Subtract`：按参数完成对应操作。

- 参数 `pointer`：输入参数 `pointer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeHandle::ToInt64`（方法）

```cpp
constexpr static Int64 ToInt64(NativeHandle value) noexcept
```

函数 `ToInt64`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NativeHandle::ToIntPtr`（方法）

```cpp
static NativeHandle ToIntPtr(Int64 value) noexcept
```

函数 `ToIntPtr`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NativeHandle::Compare`（方法）

```cpp
constexpr static Int32 Compare(NativeHandle left, NativeHandle right) noexcept
```

函数 `Compare`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `NativeHandle::GetHashCode`（方法）

```cpp
constexpr UInt64 GetHashCode() const noexcept
```

函数 `GetHashCode`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeHandle::operator`（方法）

```cpp
constexpr bool operator==(const NativeHandle&) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const NativeHandle&`。
- 返回：操作结果。
#### `NativeHandle::operator`（方法）

```cpp
constexpr bool operator<(const NativeHandle& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `NativeUIntHandle`（类型）

```cpp
class NativeUIntHandle final {
```

.NET System.UIntPtr 风格的无符号句柄包装。

#### `NativeUIntHandle::NativeUIntHandle`（方法）

```cpp
constexpr NativeUIntHandle() noexcept
```

构造 `NativeUIntHandle`：按参数初始化实例。

#### `NativeUIntHandle::NativeUIntHandle`（方法）

```cpp
explicit NativeUIntHandle(UIntPtr value) noexcept : value_(reinterpret_cast<NativeUnsignedInteger>(value))
```

构造 `NativeUIntHandle`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `NativeUIntHandle::NativeUIntHandle`（方法）

```cpp
constexpr NativeUIntHandle(T) noexcept : value_(0)
```

用 `nullptr` 构造空的无符号句柄（值为 0）。

- 参数 `arg1`：仅接受 `std::nullptr_t` 的占位参数。
#### `NativeUIntHandle::NativeUIntHandle`（方法）

```cpp
constexpr explicit NativeUIntHandle(T value) noexcept : value_(static_cast<NativeUnsignedInteger>(value))
```

用无符号整数值构造句柄（显式转换）。

- 参数 `value`：句柄数值，按 `NativeUnsignedInteger` 宽度保存。
#### `NativeUIntHandle::UIntPtr`（方法）

```cpp
operator UIntPtr() const noexcept
```

函数 `UIntPtr`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::ToPointer`（方法）

```cpp
UIntPtr ToPointer() const noexcept
```

函数 `ToPointer`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::ToUInt64`（方法）

```cpp
constexpr UInt64 ToUInt64() const noexcept
```

函数 `ToUInt64`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::IsZero`（方法）

```cpp
constexpr bool IsZero() const noexcept
```

函数 `IsZero`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::bool`（方法）

```cpp
constexpr explicit operator bool() const noexcept
```

函数 `bool`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::Zero`（方法）

```cpp
constexpr static NativeUIntHandle Zero() noexcept
```

函数 `Zero`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::Size`（方法）

```cpp
constexpr static SizeType Size() noexcept
```

函数 `Size`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::Add`（方法）

```cpp
constexpr NativeUIntHandle Add(Int32 offset) const noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::Add`（方法）

```cpp
constexpr NativeUIntHandle Add(Int64 offset) const noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::Add`（方法）

```cpp
constexpr NativeUIntHandle Add(NativeUIntHandle offset) const noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::Subtract`（方法）

```cpp
constexpr NativeUIntHandle Subtract(Int32 offset) const noexcept
```

函数 `Subtract`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::Subtract`（方法）

```cpp
constexpr NativeUIntHandle Subtract(NativeUIntHandle offset) const noexcept
```

函数 `Subtract`：按参数完成对应操作。

- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::Add`（方法）

```cpp
constexpr static NativeUIntHandle Add(NativeUIntHandle pointer, Int32 offset) noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `pointer`：输入参数 `pointer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::Add`（方法）

```cpp
constexpr static NativeUIntHandle Add(NativeUIntHandle pointer, NativeUIntHandle offset) noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `pointer`：输入参数 `pointer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::Subtract`（方法）

```cpp
constexpr static NativeUIntHandle Subtract(NativeUIntHandle pointer, Int32 offset) noexcept
```

函数 `Subtract`：按参数完成对应操作。

- 参数 `pointer`：输入参数 `pointer`。
- 参数 `offset`：输入参数 `offset`。
- 返回：操作结果。
#### `NativeUIntHandle::ToUInt64`（方法）

```cpp
constexpr static UInt64 ToUInt64(NativeUIntHandle value) noexcept
```

函数 `ToUInt64`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NativeUIntHandle::ToUIntPtr`（方法）

```cpp
static NativeUIntHandle ToUIntPtr(UInt64 value) noexcept
```

函数 `ToUIntPtr`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NativeUIntHandle::Compare`（方法）

```cpp
constexpr static Int32 Compare(NativeUIntHandle left, NativeUIntHandle right) noexcept
```

函数 `Compare`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `NativeUIntHandle::GetHashCode`（方法）

```cpp
constexpr UInt64 GetHashCode() const noexcept
```

函数 `GetHashCode`：按参数完成对应操作。

- 返回：操作结果。
#### `NativeUIntHandle::operator`（方法）

```cpp
constexpr bool operator==(const NativeUIntHandle&) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const NativeUIntHandle&`。
- 返回：操作结果。
#### `NativeUIntHandle::operator`（方法）

```cpp
constexpr bool operator<(const NativeUIntHandle& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `NativeHandleExtensions`（类型）

```cpp
class NativeHandleExtensions final {
```

原生 void* 与句柄包装之间的互操作辅助。

#### `NativeHandleExtensions::Wrap`（方法）

```cpp
static NativeHandle Wrap(IntPtr value) noexcept
```

函数 `Wrap`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NativeHandleExtensions::WrapUInt`（方法）

```cpp
static NativeUIntHandle WrapUInt(UIntPtr value) noexcept
```

函数 `WrapUInt`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NativeHandleExtensions::Unwrap`（方法）

```cpp
static IntPtr Unwrap(NativeHandle value) noexcept
```

函数 `Unwrap`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `NativeHandleExtensions::Unwrap`（方法）

```cpp
static UIntPtr Unwrap(NativeUIntHandle value) noexcept
```

函数 `Unwrap`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
## ASL/Core/PerfKernelCommon.h

#### `CountByte`（方法）

```cpp
inline SizeType CountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `FindFirstInSet`（方法）

```cpp
inline SizeType FindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `EncodeHex`（方法）

```cpp
inline void EncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `Hash64`（方法）

```cpp
inline UInt64 Hash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `SlidingSum`（方法）

```cpp
inline void SlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `PopCountWords`（方法）

```cpp
inline SizeType PopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `EvaluatePoly`（方法）

```cpp
inline double EvaluatePoly(double x, const double* c) noexcept
```

7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。

- 参数 `x`：求值点。
- 参数 `c`：8 项系数数组（从常数项起）。
- 返回：多项式值。
#### `ParseUInt32`（方法）

```cpp
inline bool ParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `ApproxInvSqrt`（方法）

```cpp
inline double ApproxInvSqrt(double x) noexcept
```

快速倒数平方根（指数折半初值 + 一次 Newton 迭代，相对误差约 1e-3）。

- 参数 `x`：正实数。
- 返回：1 / sqrt(x) 的近似值；x 非正返回 0。
#### `PrefixSum`（方法）

```cpp
inline void PrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
#### `TrailingZeros64`（方法）

```cpp
inline int TrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `BlockedMatMul4`（方法）

```cpp
inline void BlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
```

4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。

- 参数 `a`：左矩阵（row-major，维度 n×n）。
- 参数 `b`：右矩阵（row-major，维度 n×n）。
- 参数 `out`：结果矩阵（row-major，维度 n×n）。
- 参数 `n`：矩阵阶数（4 的倍数）。
- 返回：无。
#### `CountAsciiClasses`（方法）

```cpp
inline void CountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
## ASL/Core/StringComparison.h

#### `StringComparer`（类型）

```cpp
class StringComparer : public IComparer<String>, public IEqualityComparer<String> {
```

类型 `StringComparer`：职责与用法见下列公开成员。

#### `StringComparer::Ordinal`（方法）

```cpp
static constexpr StringComparer Ordinal() noexcept
```

提供 `Ordinal` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparer::OrdinalIgnoreCase`（方法）

```cpp
static constexpr StringComparer OrdinalIgnoreCase() noexcept
```

提供 `OrdinalIgnoreCase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparer::InvariantCulture`（方法）

```cpp
static constexpr StringComparer InvariantCulture() noexcept
```

提供 `InvariantCulture` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparer::InvariantCultureIgnoreCase`（方法）

```cpp
static constexpr StringComparer InvariantCultureIgnoreCase() noexcept
```

提供 `InvariantCultureIgnoreCase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparer::Mode`（方法）

```cpp
constexpr StringComparison Mode() const noexcept
```

提供 `Mode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparer::IsIgnoreCase`（方法）

```cpp
constexpr bool IsIgnoreCase() const noexcept
```

判断 `IsIgnoreCase` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `StringComparer::Compare`（方法）

```cpp
Int32 Compare(const String& x, const String& y) const override
```

提供 `Compare` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparer::Equals`（方法）

```cpp
bool Equals(const String& x, const String& y) const override
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `StringComparer::GetHashCode`（方法）

```cpp
SizeType GetHashCode(const String& value) const override
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `StringComparer::Equals`（方法）

```cpp
bool Equals(const String& x, const char* y) const
```

便捷重载：直接对两个字符串做本比较器口径的相等判断

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `StringComparisonHelper`（类型）

```cpp
class StringComparisonHelper {
```

类型 `StringComparisonHelper`：职责与用法见下列公开成员。

#### `StringComparisonHelper::Comparer`（方法）

```cpp
static StringComparer Comparer(StringComparison comparison) noexcept
```

提供 `Comparer` 相关的功能；具体语义见实现。

- 参数 `comparison`：比较规则（序数、文化或大小写敏感性）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparisonHelper::Compare`（方法）

```cpp
static Int32 Compare(const String& a, const String& b, StringComparison comparison)
```

String.Compare(a, b, comparison)

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `comparison`：比较规则（序数、文化或大小写敏感性）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparisonHelper::Equals`（方法）

```cpp
static bool Equals(const String& a, const String& b, StringComparison comparison)
```

String.Equals(a, b, comparison)

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `comparison`：比较规则（序数、文化或大小写敏感性）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringComparisonHelper::GetHashCode`（方法）

```cpp
static SizeType GetHashCode(const String& value, StringComparison comparison)
```

大小写不敏感的哈希（对应 String.GetHashCode(StringComparison)）

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `comparison`：比较规则（序数、文化或大小写敏感性）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/SystemTypes.h

#### `TypeCode`（类型）

```cpp
enum class TypeCode : Int32 {
```

类型 `TypeCode`：职责与用法见下列公开成员。

#### `Empty`（枚举值）

```cpp
Empty = 0
```

枚举值 `Empty`。

#### `Object`（枚举值）

```cpp
Object = 1
```

枚举值 `Object`。

#### `DBNull`（枚举值）

```cpp
DBNull = 2
```

枚举值 `DBNull`。

#### `Boolean`（枚举值）

```cpp
Boolean = 3
```

枚举值 `Boolean`。

#### `Char`（枚举值）

```cpp
Char = 4
```

枚举值 `Char`。

#### `SByte`（枚举值）

```cpp
SByte = 5
```

枚举值 `SByte`。

#### `Byte`（枚举值）

```cpp
Byte = 6
```

枚举值 `Byte`。

#### `Int16`（枚举值）

```cpp
Int16 = 7
```

枚举值 `Int16`。

#### `UInt16`（枚举值）

```cpp
UInt16 = 8
```

枚举值 `UInt16`。

#### `Int32`（枚举值）

```cpp
Int32 = 9
```

枚举值 `Int32`。

#### `UInt32`（枚举值）

```cpp
UInt32 = 10
```

枚举值 `UInt32`。

#### `Int64`（枚举值）

```cpp
Int64 = 11
```

枚举值 `Int64`。

#### `UInt64`（枚举值）

```cpp
UInt64 = 12
```

枚举值 `UInt64`。

#### `Single`（枚举值）

```cpp
Single = 13
```

枚举值 `Single`。

#### `Double`（枚举值）

```cpp
Double = 14
```

枚举值 `Double`。

#### `Decimal`（枚举值）

```cpp
Decimal = 15
```

枚举值 `Decimal`。

#### `DateTime`（枚举值）

```cpp
DateTime = 16
```

枚举值 `DateTime`。

#### `String`（枚举值）

```cpp
String = 18
```

枚举值 `String`。

#### `PlatformID`（类型）

```cpp
enum class PlatformID : Int32 {
```

类型 `PlatformID`：职责与用法见下列公开成员。

#### `Win32S`（枚举值）

```cpp
Win32S = 0
```

枚举值 `Win32S`。

#### `Win32Windows`（枚举值）

```cpp
Win32Windows = 1
```

枚举值 `Win32Windows`。

#### `Win32NT`（枚举值）

```cpp
Win32NT = 2
```

枚举值 `Win32NT`。

#### `WinCE`（枚举值）

```cpp
WinCE = 3
```

枚举值 `WinCE`。

#### `Unix`（枚举值）

```cpp
Unix = 4
```

枚举值 `Unix`。

#### `Xbox`（枚举值）

```cpp
Xbox = 5
```

枚举值 `Xbox`。

#### `MacOSX`（枚举值）

```cpp
MacOSX = 6
```

枚举值 `MacOSX`。

#### `Other`（枚举值）

```cpp
Other = 7
```

枚举值 `Other`。

#### `ConsoleModifiers`（类型）

```cpp
enum class ConsoleModifiers : Int32 {
```

类型 `ConsoleModifiers`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Alt`（枚举值）

```cpp
Alt = 1
```

枚举值 `Alt`。

#### `Shift`（枚举值）

```cpp
Shift = 2
```

枚举值 `Shift`。

#### `Control`（枚举值）

```cpp
Control = 4
```

枚举值 `Control`。

#### `operator`（方法）

```cpp
constexpr ConsoleModifiers operator|(ConsoleModifiers left, ConsoleModifiers right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `HasFlag`（方法）

```cpp
constexpr bool HasFlag(ConsoleModifiers value, ConsoleModifiers flag) noexcept
```

判断当前对象是否具有 `HasFlag` 描述的特征或成员。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConsoleKey`（类型）

```cpp
enum class ConsoleKey : Int32 {
```

与 .NET ConsoleKey 一致（值就是 Win32 虚拟键码）

#### `Backspace`（枚举值）

```cpp
Backspace = 8
```

枚举值 `Backspace`。

#### `Tab`（枚举值）

```cpp
Tab = 9
```

枚举值 `Tab`。

#### `Clear`（枚举值）

```cpp
Clear = 12
```

枚举值 `Clear`。

#### `Enter`（枚举值）

```cpp
Enter = 13
```

枚举值 `Enter`。

#### `Pause`（枚举值）

```cpp
Pause = 19
```

枚举值 `Pause`。

#### `Escape`（枚举值）

```cpp
Escape = 27
```

枚举值 `Escape`。

#### `Spacebar`（枚举值）

```cpp
Spacebar = 32
```

枚举值 `Spacebar`。

#### `PageUp`（枚举值）

```cpp
PageUp = 33
```

枚举值 `PageUp`。

#### `PageDown`（枚举值）

```cpp
PageDown = 34
```

枚举值 `PageDown`。

#### `End`（枚举值）

```cpp
End = 35
```

枚举值 `End`。

#### `Home`（枚举值）

```cpp
Home = 36
```

枚举值 `Home`。

#### `LeftArrow`（枚举值）

```cpp
LeftArrow = 37
```

枚举值 `LeftArrow`。

#### `UpArrow`（枚举值）

```cpp
UpArrow = 38
```

枚举值 `UpArrow`。

#### `RightArrow`（枚举值）

```cpp
RightArrow = 39
```

枚举值 `RightArrow`。

#### `DownArrow`（枚举值）

```cpp
DownArrow = 40
```

枚举值 `DownArrow`。

#### `Select`（枚举值）

```cpp
Select = 41
```

枚举值 `Select`。

#### `Print`（枚举值）

```cpp
Print = 42
```

枚举值 `Print`。

#### `Execute`（枚举值）

```cpp
Execute = 43
```

枚举值 `Execute`。

#### `PrintScreen`（枚举值）

```cpp
PrintScreen = 44
```

枚举值 `PrintScreen`。

#### `Insert`（枚举值）

```cpp
Insert = 45
```

枚举值 `Insert`。

#### `Delete`（枚举值）

```cpp
Delete = 46
```

枚举值 `Delete`。

#### `Help`（枚举值）

```cpp
Help = 47
```

枚举值 `Help`。

#### `D0`（枚举值）

```cpp
D0 = 48
```

枚举值 `D0`。

#### `D1`（枚举值）

```cpp
D1 = 49
```

枚举值 `D1`。

#### `D2`（枚举值）

```cpp
D2 = 50
```

枚举值 `D2`。

#### `D3`（枚举值）

```cpp
D3 = 51
```

枚举值 `D3`。

#### `D4`（枚举值）

```cpp
D4 = 52
```

枚举值 `D4`。

#### `D5`（枚举值）

```cpp
D5 = 53
```

枚举值 `D5`。

#### `D6`（枚举值）

```cpp
D6 = 54
```

枚举值 `D6`。

#### `D7`（枚举值）

```cpp
D7 = 55
```

枚举值 `D7`。

#### `D8`（枚举值）

```cpp
D8 = 56
```

枚举值 `D8`。

#### `D9`（枚举值）

```cpp
D9 = 57
```

枚举值 `D9`。

#### `A`（枚举值）

```cpp
A = 65
```

枚举值 `A`。

#### `B`（枚举值）

```cpp
B = 66
```

枚举值 `B`。

#### `C`（枚举值）

```cpp
C = 67
```

枚举值 `C`。

#### `D`（枚举值）

```cpp
D = 68
```

枚举值 `D`。

#### `E`（枚举值）

```cpp
E = 69
```

枚举值 `E`。

#### `F`（枚举值）

```cpp
F = 70
```

枚举值 `F`。

#### `G`（枚举值）

```cpp
G = 71
```

枚举值 `G`。

#### `H`（枚举值）

```cpp
H = 72
```

枚举值 `H`。

#### `I`（枚举值）

```cpp
I = 73
```

枚举值 `I`。

#### `J`（枚举值）

```cpp
J = 74
```

枚举值 `J`。

#### `K`（枚举值）

```cpp
K = 75
```

枚举值 `K`。

#### `L`（枚举值）

```cpp
L = 76
```

枚举值 `L`。

#### `M`（枚举值）

```cpp
M = 77
```

枚举值 `M`。

#### `N`（枚举值）

```cpp
N = 78
```

枚举值 `N`。

#### `O`（枚举值）

```cpp
O = 79
```

枚举值 `O`。

#### `P`（枚举值）

```cpp
P = 80
```

枚举值 `P`。

#### `Q`（枚举值）

```cpp
Q = 81
```

枚举值 `Q`。

#### `R`（枚举值）

```cpp
R = 82
```

枚举值 `R`。

#### `S`（枚举值）

```cpp
S = 83
```

枚举值 `S`。

#### `T`（枚举值）

```cpp
T = 84
```

枚举值 `T`。

#### `U`（枚举值）

```cpp
U = 85
```

枚举值 `U`。

#### `V`（枚举值）

```cpp
V = 86
```

枚举值 `V`。

#### `W`（枚举值）

```cpp
W = 87
```

枚举值 `W`。

#### `X`（枚举值）

```cpp
X = 88
```

枚举值 `X`。

#### `Y`（枚举值）

```cpp
Y = 89
```

枚举值 `Y`。

#### `Z`（枚举值）

```cpp
Z = 90
```

枚举值 `Z`。

#### `LeftWindows`（枚举值）

```cpp
LeftWindows = 91
```

枚举值 `LeftWindows`。

#### `RightWindows`（枚举值）

```cpp
RightWindows = 92
```

枚举值 `RightWindows`。

#### `Applications`（枚举值）

```cpp
Applications = 93
```

枚举值 `Applications`。

#### `Sleep`（枚举值）

```cpp
Sleep = 95
```

枚举值 `Sleep`。

#### `NumPad0`（枚举值）

```cpp
NumPad0 = 96
```

枚举值 `NumPad0`。

#### `NumPad1`（枚举值）

```cpp
NumPad1 = 97
```

枚举值 `NumPad1`。

#### `NumPad2`（枚举值）

```cpp
NumPad2 = 98
```

枚举值 `NumPad2`。

#### `NumPad3`（枚举值）

```cpp
NumPad3 = 99
```

枚举值 `NumPad3`。

#### `NumPad4`（枚举值）

```cpp
NumPad4 = 100
```

枚举值 `NumPad4`。

#### `NumPad5`（枚举值）

```cpp
NumPad5 = 101
```

枚举值 `NumPad5`。

#### `NumPad6`（枚举值）

```cpp
NumPad6 = 102
```

枚举值 `NumPad6`。

#### `NumPad7`（枚举值）

```cpp
NumPad7 = 103
```

枚举值 `NumPad7`。

#### `NumPad8`（枚举值）

```cpp
NumPad8 = 104
```

枚举值 `NumPad8`。

#### `NumPad9`（枚举值）

```cpp
NumPad9 = 105
```

枚举值 `NumPad9`。

#### `Multiply`（枚举值）

```cpp
Multiply = 106
```

枚举值 `Multiply`。

#### `Add`（枚举值）

```cpp
Add = 107
```

枚举值 `Add`。

#### `Separator`（枚举值）

```cpp
Separator = 108
```

枚举值 `Separator`。

#### `Subtract`（枚举值）

```cpp
Subtract = 109
```

枚举值 `Subtract`。

#### `Decimal`（枚举值）

```cpp
Decimal = 110
```

枚举值 `Decimal`。

#### `Divide`（枚举值）

```cpp
Divide = 111
```

枚举值 `Divide`。

#### `F1`（枚举值）

```cpp
F1 = 112
```

枚举值 `F1`。

#### `F2`（枚举值）

```cpp
F2 = 113
```

枚举值 `F2`。

#### `F3`（枚举值）

```cpp
F3 = 114
```

枚举值 `F3`。

#### `F4`（枚举值）

```cpp
F4 = 115
```

枚举值 `F4`。

#### `F5`（枚举值）

```cpp
F5 = 116
```

枚举值 `F5`。

#### `F6`（枚举值）

```cpp
F6 = 117
```

枚举值 `F6`。

#### `F7`（枚举值）

```cpp
F7 = 118
```

枚举值 `F7`。

#### `F8`（枚举值）

```cpp
F8 = 119
```

枚举值 `F8`。

#### `F9`（枚举值）

```cpp
F9 = 120
```

枚举值 `F9`。

#### `F10`（枚举值）

```cpp
F10 = 121
```

枚举值 `F10`。

#### `F11`（枚举值）

```cpp
F11 = 122
```

枚举值 `F11`。

#### `F12`（枚举值）

```cpp
F12 = 123
```

枚举值 `F12`。

#### `F13`（枚举值）

```cpp
F13 = 124
```

枚举值 `F13`。

#### `F14`（枚举值）

```cpp
F14 = 125
```

枚举值 `F14`。

#### `F15`（枚举值）

```cpp
F15 = 126
```

枚举值 `F15`。

#### `F16`（枚举值）

```cpp
F16 = 127
```

枚举值 `F16`。

#### `F17`（枚举值）

```cpp
F17 = 128
```

枚举值 `F17`。

#### `F18`（枚举值）

```cpp
F18 = 129
```

枚举值 `F18`。

#### `F19`（枚举值）

```cpp
F19 = 130
```

枚举值 `F19`。

#### `F20`（枚举值）

```cpp
F20 = 131
```

枚举值 `F20`。

#### `F21`（枚举值）

```cpp
F21 = 132
```

枚举值 `F21`。

#### `F22`（枚举值）

```cpp
F22 = 133
```

枚举值 `F22`。

#### `F23`（枚举值）

```cpp
F23 = 134
```

枚举值 `F23`。

#### `F24`（枚举值）

```cpp
F24 = 135
```

枚举值 `F24`。

#### `NumLock`（枚举值）

```cpp
NumLock = 144
```

枚举值 `NumLock`。

#### `Scroll`（枚举值）

```cpp
Scroll = 145
```

枚举值 `Scroll`。

#### `LeftShift`（枚举值）

```cpp
LeftShift = 160
```

枚举值 `LeftShift`。

#### `RightShift`（枚举值）

```cpp
RightShift = 161
```

枚举值 `RightShift`。

#### `LeftControl`（枚举值）

```cpp
LeftControl = 162
```

枚举值 `LeftControl`。

#### `RightControl`（枚举值）

```cpp
RightControl = 163
```

枚举值 `RightControl`。

#### `LeftAlt`（枚举值）

```cpp
LeftAlt = 164
```

枚举值 `LeftAlt`。

#### `RightAlt`（枚举值）

```cpp
RightAlt = 165
```

枚举值 `RightAlt`。

#### `BrowserBack`（枚举值）

```cpp
BrowserBack = 166
```

枚举值 `BrowserBack`。

#### `BrowserForward`（枚举值）

```cpp
BrowserForward = 167
```

枚举值 `BrowserForward`。

#### `BrowserRefresh`（枚举值）

```cpp
BrowserRefresh = 168
```

枚举值 `BrowserRefresh`。

#### `BrowserStop`（枚举值）

```cpp
BrowserStop = 169
```

枚举值 `BrowserStop`。

#### `BrowserSearch`（枚举值）

```cpp
BrowserSearch = 170
```

枚举值 `BrowserSearch`。

#### `BrowserFavorites`（枚举值）

```cpp
BrowserFavorites = 171
```

枚举值 `BrowserFavorites`。

#### `BrowserHome`（枚举值）

```cpp
BrowserHome = 172
```

枚举值 `BrowserHome`。

#### `VolumeMute`（枚举值）

```cpp
VolumeMute = 173
```

枚举值 `VolumeMute`。

#### `VolumeDown`（枚举值）

```cpp
VolumeDown = 174
```

枚举值 `VolumeDown`。

#### `VolumeUp`（枚举值）

```cpp
VolumeUp = 175
```

枚举值 `VolumeUp`。

#### `MediaNext`（枚举值）

```cpp
MediaNext = 176
```

枚举值 `MediaNext`。

#### `MediaPrevious`（枚举值）

```cpp
MediaPrevious = 177
```

枚举值 `MediaPrevious`。

#### `MediaStop`（枚举值）

```cpp
MediaStop = 178
```

枚举值 `MediaStop`。

#### `MediaPlay`（枚举值）

```cpp
MediaPlay = 179
```

枚举值 `MediaPlay`。

#### `LaunchMail`（枚举值）

```cpp
LaunchMail = 180
```

枚举值 `LaunchMail`。

#### `LaunchMediaSelect`（枚举值）

```cpp
LaunchMediaSelect = 181
```

枚举值 `LaunchMediaSelect`。

#### `LaunchApp1`（枚举值）

```cpp
LaunchApp1 = 182
```

枚举值 `LaunchApp1`。

#### `LaunchApp2`（枚举值）

```cpp
LaunchApp2 = 183
```

枚举值 `LaunchApp2`。

#### `Oem1`（枚举值）

```cpp
Oem1 = 186
```

枚举值 `Oem1`。

#### `OemPlus`（枚举值）

```cpp
OemPlus = 187
```

枚举值 `OemPlus`。

#### `OemComma`（枚举值）

```cpp
OemComma = 188
```

枚举值 `OemComma`。

#### `OemMinus`（枚举值）

```cpp
OemMinus = 189
```

枚举值 `OemMinus`。

#### `OemPeriod`（枚举值）

```cpp
OemPeriod = 190
```

枚举值 `OemPeriod`。

#### `Oem2`（枚举值）

```cpp
Oem2 = 191
```

枚举值 `Oem2`。

#### `Oem3`（枚举值）

```cpp
Oem3 = 192
```

枚举值 `Oem3`。

#### `Oem4`（枚举值）

```cpp
Oem4 = 219
```

枚举值 `Oem4`。

#### `Oem5`（枚举值）

```cpp
Oem5 = 220
```

枚举值 `Oem5`。

#### `Oem6`（枚举值）

```cpp
Oem6 = 221
```

枚举值 `Oem6`。

#### `Oem7`（枚举值）

```cpp
Oem7 = 222
```

枚举值 `Oem7`。

#### `Oem8`（枚举值）

```cpp
Oem8 = 223
```

枚举值 `Oem8`。

#### `Oem102`（枚举值）

```cpp
Oem102 = 226
```

枚举值 `Oem102`。

#### `Process`（枚举值）

```cpp
Process = 229
```

枚举值 `Process`。

#### `Packet`（枚举值）

```cpp
Packet = 231
```

枚举值 `Packet`。

#### `Attention`（枚举值）

```cpp
Attention = 246
```

枚举值 `Attention`。

#### `CrSel`（枚举值）

```cpp
CrSel = 247
```

枚举值 `CrSel`。

#### `ExSel`（枚举值）

```cpp
ExSel = 248
```

枚举值 `ExSel`。

#### `EraseEndOfFile`（枚举值）

```cpp
EraseEndOfFile = 249
```

枚举值 `EraseEndOfFile`。

#### `Play`（枚举值）

```cpp
Play = 250
```

枚举值 `Play`。

#### `Zoom`（枚举值）

```cpp
Zoom = 251
```

枚举值 `Zoom`。

#### `NoName`（枚举值）

```cpp
NoName = 252
```

枚举值 `NoName`。

#### `Pa1`（枚举值）

```cpp
Pa1 = 253
```

枚举值 `Pa1`。

#### `OemClear`（枚举值）

```cpp
OemClear = 254
```

枚举值 `OemClear`。

#### `ConsoleKeyInfo`（类型）

```cpp
struct ConsoleKeyInfo {
```

对应 System.ConsoleKeyInfo

#### `ConsoleKeyInfo::KeyChar`（字段）

```cpp
char KeyChar = '\0'
```

保存 `KeyChar` 的状态；类型与取值范围见声明。

#### `ConsoleKeyInfo::Modifiers`（字段）

```cpp
ConsoleModifiers Modifiers = ConsoleModifiers::None
```

保存 `Modifiers` 的状态；类型与取值范围见声明。

#### `ConsoleKeyInfo::ConsoleKeyInfo`（方法）

```cpp
ConsoleKeyInfo()
```

提供 `ConsoleKeyInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConsoleKeyInfo::ConsoleKeyInfo`（方法）

```cpp
ConsoleKeyInfo(char keyChar, ConsoleKey key, bool shift, bool alt, bool control) : KeyChar(keyChar) , Key(key) , Modifiers((shift ? ConsoleModifiers::Shift : ConsoleModifiers::None) | (alt ? ConsoleModifiers::Alt : ConsoleModifiers::None) | (control ? ConsoleModifiers::Control : ConsoleModifiers:...
```

提供 `ConsoleKeyInfo` 相关的功能；具体语义见实现。

- 参数 `keyChar`：其类型与用途由方法签名决定。
- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `shift`：其类型与用途由方法签名决定。
- 参数 `alt`：其类型与用途由方法签名决定。
- 参数 `control`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConsoleKeyInfo::Shift`（方法）

```cpp
bool Shift() const noexcept
```

提供 `Shift` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConsoleKeyInfo::Alt`（方法）

```cpp
bool Alt() const noexcept
```

提供 `Alt` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConsoleKeyInfo::Control`（方法）

```cpp
bool Control() const noexcept
```

提供 `Control` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConsoleKeyInfo::operator`（方法）

```cpp
bool operator==(const ConsoleKeyInfo& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ConsoleKeyInfo::operator`（方法）

```cpp
bool operator!=(const ConsoleKeyInfo& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `AppContext`（类型）

```cpp
class AppContext final {
```

类型 `AppContext`：职责与用法见下列公开成员。

#### `AppContext::AppContext`（方法）

```cpp
AppContext()
```

提供 `AppContext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppContext::TryGetSwitch`（方法）

```cpp
static bool TryGetSwitch(const String& switchName, bool& isEnabled)
```

读取开关；未设置时返回 false（对应 .NET 的 TryGetSwitch）

- 参数 `switchName`：其类型与用途由方法签名决定。
- 参数 `isEnabled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppContext::SetSwitch`（方法）

```cpp
static void SetSwitch(const String& switchName, bool isEnabled)
```

设置 `SetSwitch` 对应的值；校验与副作用见实现。

- 参数 `switchName`：其类型与用途由方法签名决定。
- 参数 `isEnabled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppContext::GetData`（方法）

```cpp
static String GetData(const String& name)
```

对应 GetData；C++ 侧没有统一对象模型，值退化为字符串

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppContext::SetData`（方法）

```cpp
static void SetData(const String& name, const String& value)
```

设置 `SetData` 对应的值；校验与副作用见实现。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppContext::Reset`（方法）

```cpp
static void Reset()
```

清空全部开关与数据槽（测试用；.NET 没有对应 API）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppContext::TargetFrameworkName`（方法）

```cpp
static String TargetFrameworkName()
```

目标框架名（本库固定为 "ASL"）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/Traits.h

#### `RemoveRef`（别名）

```cpp
using RemoveRef = typename std::remove_reference<T>::type
```

别名 `RemoveRef`：等价于声明中的目标类型。

#### `RemoveCv`（别名）

```cpp
using RemoveCv = typename std::remove_cv<T>::type
```

别名 `RemoveCv`：等价于声明中的目标类型。

#### `RemoveCvRef`（别名）

```cpp
using RemoveCvRef = RemoveCv<RemoveRef<T>>
```

别名 `RemoveCvRef`：等价于声明中的目标类型。

#### `Decay`（别名）

```cpp
using Decay = typename std::decay<T>::type
```

别名 `Decay`：等价于声明中的目标类型。

#### `EnableIf`（别名）

```cpp
using EnableIf = typename std::enable_if<Condition, T>::type
```

别名 `EnableIf`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable`（类型）

```cpp
struct IsTriviallyRelocatable : std::bool_constant< std::is_trivially_move_constructible_v<T> && std::is_trivially_destructible_v<T>> {}
```

类型 `IsTriviallyRelocatable`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::IsTriviallyRelocatableV`（字段）

```cpp
inline constexpr bool IsTriviallyRelocatableV = IsTriviallyRelocatable<T>::value
```

保存 `IsTriviallyRelocatableV` 的状态；类型与取值范围见声明。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable`（类型）

```cpp
struct DeclareTriviallyRelocatable : std::true_type {}
```

用户侧打标记：可平凡重定位

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsRelocatableV`（字段）

```cpp
inline constexpr bool IsRelocatableV = IsTriviallyRelocatableV<T>
```

保存 `IsRelocatableV` 的状态；类型与取值范围见声明。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable`（类型）

```cpp
struct IsZeroInitializable : std::bool_constant<std::is_trivially_default_constructible_v<T> && std::is_trivially_destructible_v<T>> {}
```

类型 `IsZeroInitializable`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsZeroInitializableV`（字段）

```cpp
inline constexpr bool IsZeroInitializableV = IsZeroInitializable<T>::value
```

保存 `IsZeroInitializableV` 的状态；类型与取值范围见声明。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType`（类型）

```cpp
struct IsCharacterType : std::false_type {}
```

类型 `IsCharacterType`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::IsCharacterTypeV`（字段）

```cpp
inline constexpr bool IsCharacterTypeV = IsCharacterType<RemoveCv<T>>::value
```

保存 `IsCharacterTypeV` 的状态；类型与取值范围见声明。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::IntegralType`（字段）

```cpp
concept IntegralType = std::is_integral_v<RemoveCvRef<T>>
```

整型（含字符、布尔之外的所有整型）

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::UnsignedIntegralType`（字段）

```cpp
concept UnsignedIntegralType = std::is_integral_v<RemoveCvRef<T>> && std::is_unsigned_v<RemoveCvRef<T>>
```

无符号整型

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::FloatingPointType`（字段）

```cpp
concept FloatingPointType = std::is_floating_point_v<RemoveCvRef<T>>
```

浮点型

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::ArithmeticType`（字段）

```cpp
concept ArithmeticType = std::is_arithmetic_v<RemoveCvRef<T>>
```

算术类型

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::TriviallyCopyableType`（字段）

```cpp
concept TriviallyCopyableType = std::is_trivially_copyable_v<RemoveCvRef<T>>
```

可平凡拷贝：允许 memcpy 批量复制

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::EnumerationType`（字段）

```cpp
concept EnumerationType = std::is_enum_v<RemoveCvRef<T>>
```

枚举类型

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::RelocatableType`（字段）

```cpp
concept RelocatableType = IsTriviallyRelocatableV<T>
```

可平凡重定位：允许 memmove 批量搬迁

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::ForwardIteratorType`（字段）

```cpp
concept ForwardIteratorType = std::is_convertible_v< typename std::iterator_traits<T>::iterator_category, std::forward_iterator_tag>
```

前向迭代器

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::RandomAccessIteratorType`（字段）

```cpp
concept RandomAccessIteratorType = std::is_convertible_v< typename std::iterator_traits<T>::iterator_category, std::random_access_iterator_tag>
```

随机访问迭代器

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::TypeList`（类型）

```cpp
struct TypeList {
```

类型 `TypeList`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::TypeList`（类型）

```cpp
struct TypeList<T, Ts...> {
```

类型 `TypeList`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::TypeList::Head`（别名）

```cpp
using Head = T
```

别名 `Head`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::TypeList::Tail`（别名）

```cpp
using Tail = TypeList<Ts...>
```

别名 `Tail`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains`（类型）

```cpp
struct Contains<T, TypeList<>> : std::false_type {}
```

类型 `Contains`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains`（类型）

```cpp
struct Contains<T, TypeList<Head, Tail...>> : std::conditional_t<std::is_same_v<T, Head>, std::true_type, Contains<T, TypeList<Tail...>>> {}
```

类型 `Contains`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::ContainsV`（字段）

```cpp
inline constexpr bool ContainsV = Contains<T, TypeList<Ts...>>::value
```

保存 `ContainsV` 的状态；类型与取值范围见声明。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf`（类型）

```cpp
struct IsOneOf : std::bool_constant<(std::is_same_v<T, Ts> || ...)>
```

判断 T 是否为 Ts... 之一

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::IsOneOfV`（字段）

```cpp
inline constexpr bool IsOneOfV = IsOneOf<T, Ts...>::value
```

保存 `IsOneOfV` 的状态；类型与取值范围见声明。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits`（类型）

```cpp
struct FunctionTraits<R (*)(Args...)>
```

类型 `FunctionTraits`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::ReturnType`（别名）

```cpp
using ReturnType = R
```

别名 `ReturnType`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::Arguments`（别名）

```cpp
using Arguments = TypeList<Args...>
```

别名 `Arguments`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits`（类型）

```cpp
struct FunctionTraits<R (C::*)(Args...)>
```

类型 `FunctionTraits`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::ReturnType`（别名）

```cpp
using ReturnType = R
```

别名 `ReturnType`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::ClassType`（别名）

```cpp
using ClassType = C
```

别名 `ClassType`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::Arguments`（别名）

```cpp
using Arguments = TypeList<Args...>
```

别名 `Arguments`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits`（类型）

```cpp
struct FunctionTraits<R (C::*)(Args...) const>
```

类型 `FunctionTraits`：职责与用法见下列公开成员。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::ReturnType`（别名）

```cpp
using ReturnType = R
```

别名 `ReturnType`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::ClassType`（别名）

```cpp
using ClassType = C
```

别名 `ClassType`：等价于声明中的目标类型。

#### `IsTriviallyRelocatable::DeclareTriviallyRelocatable::IsZeroInitializable::IsCharacterType::Contains::Contains::IsOneOf::FunctionTraits::Arguments`（别名）

```cpp
using Arguments = TypeList<Args...>
```

别名 `Arguments`：等价于声明中的目标类型。

## ASL/Core/Tuple.h

#### `AppendTupleElement`（方法）

```cpp
inline void AppendTupleElement(StringBuilder& builder, const T& value, bool& isFirst)
```

把元素追加成 .NET 的 "(a, b, c)" 形式

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 参数 `isFirst`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TupleElementHash`（方法）

```cpp
inline SizeType TupleElementHash(const T& value) noexcept
```

单个元素的哈希：算术类型走数值哈希，字符串按内容，其余退化为 0

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CombineTupleHash`（方法）

```cpp
inline SizeType CombineTupleHash(SizeType seed, SizeType value) noexcept
```

把另一个对象的内容合并进当前对象；冲突处理见实现。

- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ValueTuple`（类型）

```cpp
struct ValueTuple<T1> {
```

类型 `ValueTuple`：职责与用法见下列公开成员。

#### `ValueTuple::operator`（方法）

```cpp
bool operator==(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::operator`（方法）

```cpp
bool operator!=(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ValueTuple::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ValueTuple`（类型）

```cpp
struct ValueTuple<T1, T2> {
```

类型 `ValueTuple`：职责与用法见下列公开成员。

#### `ValueTuple::operator`（方法）

```cpp
bool operator==(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::operator`（方法）

```cpp
bool operator!=(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ValueTuple::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ValueTuple`（类型）

```cpp
struct ValueTuple<T1, T2, T3> {
```

类型 `ValueTuple`：职责与用法见下列公开成员。

#### `ValueTuple::operator`（方法）

```cpp
bool operator==(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::operator`（方法）

```cpp
bool operator!=(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ValueTuple::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ValueTuple`（类型）

```cpp
struct ValueTuple<T1, T2, T3, T4> {
```

类型 `ValueTuple`：职责与用法见下列公开成员。

#### `ValueTuple::operator`（方法）

```cpp
bool operator==(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::operator`（方法）

```cpp
bool operator!=(const ValueTuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ValueTuple::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ValueTuple::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `CreateValueTuple`（方法）

```cpp
inline ValueTuple<T1> CreateValueTuple(T1 first)
```

对应 ValueTuple.Create

- 参数 `first`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `CreateValueTuple`（方法）

```cpp
inline ValueTuple<T1, T2> CreateValueTuple(T1 first, T2 second)
```

构造并返回 `CreateValueTuple` 描述的新实例或结果。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CreateValueTuple`（方法）

```cpp
inline ValueTuple<T1, T2, T3> CreateValueTuple(T1 first, T2 second, T3 third)
```

构造并返回 `CreateValueTuple` 描述的新实例或结果。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 参数 `third`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple`（类型）

```cpp
class Tuple<T1> {
```

类型 `Tuple`：职责与用法见下列公开成员。

#### `Tuple::Tuple`（方法）

```cpp
Tuple()
```

提供 `Tuple` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Tuple`（方法）

```cpp
explicit Tuple(T1 item1) : first(std::move(item1))
```

提供 `Tuple` 相关的功能；具体语义见实现。

- 参数 `item1`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Item1`（方法）

```cpp
const T1& Item1() const noexcept
```

提供 `Item1` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Equals`（方法）

```cpp
bool Equals(const Tuple& other) const
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Tuple::operator`（方法）

```cpp
bool operator==(const Tuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Tuple::operator`（方法）

```cpp
bool operator!=(const Tuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Tuple::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Tuple::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Tuple::Create`（方法）

```cpp
static Tuple Create(T1 item1)
```

对应 Tuple.Create

- 参数 `item1`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Tuple`（类型）

```cpp
class Tuple<T1, T2> {
```

类型 `Tuple`：职责与用法见下列公开成员。

#### `Tuple::Tuple`（方法）

```cpp
Tuple()
```

提供 `Tuple` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Tuple`（方法）

```cpp
Tuple(T1 item1, T2 item2) : first(std::move(item1)) , second(std::move(item2))
```

提供 `Tuple` 相关的功能；具体语义见实现。

- 参数 `item1`：其类型与用途由方法签名决定。
- 参数 `item2`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Item1`（方法）

```cpp
const T1& Item1() const noexcept
```

提供 `Item1` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Item2`（方法）

```cpp
const T2& Item2() const noexcept
```

提供 `Item2` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Equals`（方法）

```cpp
bool Equals(const Tuple& other) const
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Tuple::operator`（方法）

```cpp
bool operator==(const Tuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Tuple::operator`（方法）

```cpp
bool operator!=(const Tuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Tuple::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Tuple::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Tuple::Create`（方法）

```cpp
static Tuple Create(T1 item1, T2 item2)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `item1`：其类型与用途由方法签名决定。
- 参数 `item2`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple`（类型）

```cpp
class Tuple<T1, T2, T3> {
```

类型 `Tuple`：职责与用法见下列公开成员。

#### `Tuple::Tuple`（方法）

```cpp
Tuple()
```

提供 `Tuple` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Tuple`（方法）

```cpp
Tuple(T1 item1, T2 item2, T3 item3) : first(std::move(item1)) , second(std::move(item2)) , third(std::move(item3))
```

提供 `Tuple` 相关的功能；具体语义见实现。

- 参数 `item1`：其类型与用途由方法签名决定。
- 参数 `item2`：其类型与用途由方法签名决定。
- 参数 `item3`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Item1`（方法）

```cpp
const T1& Item1() const noexcept
```

提供 `Item1` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Item2`（方法）

```cpp
const T2& Item2() const noexcept
```

提供 `Item2` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Item3`（方法）

```cpp
const T3& Item3() const noexcept
```

提供 `Item3` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Tuple::Equals`（方法）

```cpp
bool Equals(const Tuple& other) const
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Tuple::operator`（方法）

```cpp
bool operator==(const Tuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Tuple::operator`（方法）

```cpp
bool operator!=(const Tuple& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Tuple::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Tuple::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Tuple::Create`（方法）

```cpp
static Tuple Create(T1 item1, T2 item2, T3 item3)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `item1`：其类型与用途由方法签名决定。
- 参数 `item2`：其类型与用途由方法签名决定。
- 参数 `item3`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/Types.h

#### `PrefetchRead`（方法）

```cpp
inline void PrefetchRead(const void* address) noexcept
```

把地址所在缓存行预取到一级缓存（哈希表等含串行随机访问的结构用）。

- 参数 `address`：要预取的地址；允许是尚未验证的推测地址。
- 说明：预取不改变程序语义，越界或未映射的近邻地址也只会被硬件忽略； 目标是在探测元数据的同时把元素所在缓存行的访存请求提前发出。
#### `RuntimeHasAvx2`（方法）

```cpp
inline bool RuntimeHasAvx2() noexcept
```

运行期探测当前 CPU 与操作系统是否允许执行 AVX2 指令（结果只计算一次）。

- 返回：支持 AVX2 时返回 true；否则返回 false。
- 说明：检查顺序：CPUID 最大叶、AVX/OSXSAVE 位、XCR0 对 XMM/YMM 状态的保存、 叶 7 的 AVX2 位。即使在未启用 -mavx2 的默认可移植构建里也能安全判断， 用于把 AVX2 内核限制在真正支持的机器上执行。
#### `Int8`（别名）

```cpp
using Int8 = signed char
```

别名 `Int8`：等价于声明中的目标类型。

#### `UInt8`（别名）

```cpp
using UInt8 = unsigned char
```

别名 `UInt8`：等价于声明中的目标类型。

#### `Int16`（别名）

```cpp
using Int16 = short
```

别名 `Int16`：等价于声明中的目标类型。

#### `UInt16`（别名）

```cpp
using UInt16 = unsigned short
```

别名 `UInt16`：等价于声明中的目标类型。

#### `Int32`（别名）

```cpp
using Int32 = int
```

别名 `Int32`：等价于声明中的目标类型。

#### `UInt32`（别名）

```cpp
using UInt32 = unsigned int
```

别名 `UInt32`：等价于声明中的目标类型。

#### `Int64`（别名）

```cpp
using Int64 = long long
```

别名 `Int64`：等价于声明中的目标类型。

#### `UInt64`（别名）

```cpp
using UInt64 = unsigned long long
```

别名 `UInt64`：等价于声明中的目标类型。

#### `Float32`（别名）

```cpp
using Float32 = float
```

别名 `Float32`：等价于声明中的目标类型。

#### `Float64`（别名）

```cpp
using Float64 = double
```

别名 `Float64`：等价于声明中的目标类型。

#### `SizeType`（别名）

```cpp
using SizeType = std::size_t
```

元素个数 / 字节长度 / 索引使用的无符号整型；命名为 SizeType 以避免与 Drawing::Size 及成员 Size() 冲突。

#### `Size`（别名）

```cpp
using Size = SizeType
```

兼容旧名的别名；新代码请统一使用 SizeType。

#### `Pointer`（别名）

```cpp
using Pointer = std::ptrdiff_t
```

别名 `Pointer`：等价于声明中的目标类型。

#### `Byte`（别名）

```cpp
using Byte = std::uint8_t
```

别名 `Byte`：等价于声明中的目标类型。

#### `NullPtr`（别名）

```cpp
using NullPtr = std::nullptr_t
```

别名 `NullPtr`：等价于声明中的目标类型。

#### `IntPtr`（别名）

```cpp
using IntPtr = void*
```

原生指针别名（对应 .NET IntPtr/UIntPtr 的 void* 语义）

#### `UIntPtr`（别名）

```cpp
using UIntPtr = void*
```

别名 `UIntPtr`：等价于声明中的目标类型。

#### `NativeInteger`（别名）

```cpp
using NativeInteger = std::intptr_t
```

地址宽度整数：指针与整数互转、地址算术使用，不表示句柄本身

#### `NativeUnsignedInteger`（别名）

```cpp
using NativeUnsignedInteger = std::uintptr_t
```

别名 `NativeUnsignedInteger`：等价于声明中的目标类型。

#### `MidpointRounding`（类型）

```cpp
enum class MidpointRounding : Int32 {
```

类型 `MidpointRounding`：职责与用法见下列公开成员。

#### `ToEven`（枚举值）

```cpp
ToEven             = 0
```

枚举值 `ToEven`。

#### `AwayFromZero`（枚举值）

```cpp
AwayFromZero       = 1
```

枚举值 `AwayFromZero`。

#### `ToZero`（枚举值）

```cpp
ToZero             = 2
```

枚举值 `ToZero`。

#### `ToNegativeInfinity`（枚举值）

```cpp
ToNegativeInfinity = 3
```

枚举值 `ToNegativeInfinity`。

#### `ToPositiveInfinity`（枚举值）

```cpp
ToPositiveInfinity = 4
```

枚举值 `ToPositiveInfinity`。

#### `Int128`（别名）

```cpp
using Int128 = __int128
```

别名 `Int128`：等价于声明中的目标类型。

#### `UInt128`（别名）

```cpp
using UInt128 = unsigned __int128
```

别名 `UInt128`：等价于声明中的目标类型。

#### `NumericLimits`（类型）

```cpp
class NumericLimits {
```

类型 `NumericLimits`：职责与用法见下列公开成员。

#### `NumericLimits::MaxValue`（方法）

```cpp
static inline constexpr T MaxValue() noexcept
```

返回整型 T 的最大可表示值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NumericLimits::MinValue`（方法）

```cpp
static inline constexpr T MinValue() noexcept
```

返回整型 T 的最小可表示值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NumericLimits::Epsilon`（方法）

```cpp
static inline constexpr T Epsilon() noexcept
```

返回浮点型 T 的最小正规格化值

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endian`（类型）

```cpp
enum class Endian : UInt8 {
```

类型 `Endian`：职责与用法见下列公开成员。

#### `Little`（枚举值）

```cpp
Little = 0
```

枚举值 `Little`。

#### `Big`（枚举值）

```cpp
Big    = 1
```

枚举值 `Big`。

#### `Unknown`（枚举值）

```cpp
Unknown = 2
```

枚举值 `Unknown`。

#### `NativeEndian`（字段）

```cpp
inline constexpr Endian NativeEndian = Endian::Big
```

当前目标机的字节序（编译期常量）

#### `Little`（字段）

```cpp
Endian::Little
```

字段 `Little`：保存所属类型的状态。

#### `BitOperations`（类型）

```cpp
class BitOperations final {
```

类型 `BitOperations`：职责与用法见下列公开成员。

#### `BitOperations::ByteSwap`（方法）

```cpp
static inline constexpr T ByteSwap(T value) noexcept
```

编译期字节交换（8/16/32/64 位）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::CountLeadingZeros`（方法）

```cpp
static inline int CountLeadingZeros(T value) noexcept
```

统计前导零个数（x == 0 时返回位宽）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::CountTrailingZeros`（方法）

```cpp
static inline int CountTrailingZeros(T value) noexcept
```

统计尾随零个数（x == 0 时返回位宽）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::PopCount`（方法）

```cpp
static inline int PopCount(T value) noexcept
```

统计置位个数（population count）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RoundUpToPowerOfTwo`（方法）

```cpp
static inline constexpr SizeType RoundUpToPowerOfTwo(SizeType value) noexcept
```

向上取整到 2 的幂（0 返回 1）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::IsPowerOfTwo`（方法）

```cpp
static inline constexpr bool IsPowerOfTwo(SizeType value) noexcept
```

判断是否为 2 的幂

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RotateLeft`（方法）

```cpp
static inline constexpr T RotateLeft(T value, int bits) noexcept
```

循环左移

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RotateRight`（方法）

```cpp
static inline constexpr T RotateRight(T value, int bits) noexcept
```

循环右移

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::Multiply64High`（方法）

```cpp
static inline UInt64 Multiply64High(UInt64 a, UInt64 b) noexcept
```

64 x 64 -> 128 的高 64 位

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::Multiply64To128`（方法）

```cpp
static inline void Multiply64To128(UInt64 a, UInt64 b, UInt64& high, UInt64& low) noexcept
```

64 x 64 -> 128，同时返回高 / 低两半

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::Multiply32To64`（方法）

```cpp
static inline constexpr UInt64 Multiply32To64(UInt32 a, UInt32 b) noexcept
```

32 x 32 -> 64（所有平台均由单条指令完成）

- 参数 `a`：其类型与用途由方法签名决定。
- 参数 `b`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endianness`（类型）

```cpp
class Endianness {
```

类型 `Endianness`：职责与用法见下列公开成员。

#### `Endianness::ToBigEndian`（方法）

```cpp
static inline constexpr T ToBigEndian(T value) noexcept
```

主机序 -> 大端（网络字节序）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endianness::ToLittleEndian`（方法）

```cpp
static inline constexpr T ToLittleEndian(T value) noexcept
```

主机序 -> 小端

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endianness::FromBigEndian`（方法）

```cpp
static inline constexpr T FromBigEndian(T value) noexcept
```

大端（网络字节序） -> 主机序

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endianness::FromLittleEndian`（方法）

```cpp
static inline constexpr T FromLittleEndian(T value) noexcept
```

小端 -> 主机序

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Endianness::ReadInteger`（方法）

```cpp
static inline T ReadInteger(const void* bytes, Endian order = Endian::Little) noexcept
```

从任意字节缓冲按指定字节序读取整数（未对齐安全）

#### `Endianness::WriteInteger`（方法）

```cpp
static inline void WriteInteger(void* bytes, T value, Endian order = Endian::Little) noexcept
```

将整数按指定字节序写入任意字节缓冲（未对齐安全）

#### `Alignment`（类型）

```cpp
class Alignment {
```

类型 `Alignment`：职责与用法见下列公开成员。

#### `Alignment::AlignUp`（方法）

```cpp
static inline constexpr SizeType AlignUp(SizeType value, SizeType alignment) noexcept
```

向上对齐：把 value 提升到 alignment 的整数倍

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `alignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Alignment::AlignDown`（方法）

```cpp
static inline constexpr SizeType AlignDown(SizeType value, SizeType alignment) noexcept
```

向下对齐

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `alignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCopyable`（类型）

```cpp
class NonCopyable {
```

禁止拷贝语义的基类（空基类优化，零开销）

#### `NonMovable`（类型）

```cpp
class NonMovable : private NonCopyable {
```

禁止拷贝与移动的基类

#### `FixedString`（类型）

```cpp
struct FixedString {
```

编译期字符串字面量容器：用于反射里携带类型名 / 字段名而不产生动态分配

#### `FixedString::FixedString`（方法）

```cpp
constexpr FixedString(const char (&text)[N]) noexcept
```

构造 `FixedString`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const char (&text)[N]`。
#### `FixedString::Length`（方法）

```cpp
constexpr SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `FixedString::CStr`（方法）

```cpp
constexpr const char* CStr() const noexcept
```

提供 `CStr` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FixedString::operator`（方法）

```cpp
operator const char* () const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Core/Utility.h

#### `Pair`（类型）

```cpp
struct Pair {
```

类型 `Pair`：职责与用法见下列公开成员。

#### `Pair::FirstArgumentType`（别名）

```cpp
using FirstArgumentType = FirstType
```

别名 `FirstArgumentType`：等价于声明中的目标类型。

#### `Pair::SecondArgumentType`（别名）

```cpp
using SecondArgumentType = SecondType
```

别名 `SecondArgumentType`：等价于声明中的目标类型。

#### `Pair::First`（字段）

```cpp
FirstType First
```

保存 `First` 的状态；类型与取值范围见声明。

#### `Pair::Second`（字段）

```cpp
SecondType Second
```

保存 `Second` 的状态；类型与取值范围见声明。

#### `Pair::Pair`（方法）

```cpp
Pair() noexcept(std::is_nothrow_default_constructible_v<FirstType> && std::is_nothrow_default_constructible_v<SecondType>) : First() , Second()
```

提供 `Pair` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pair::Pair`（方法）

```cpp
Pair(const FirstType& first, const SecondType& second) : First(first) , Second(second)
```

提供 `Pair` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pair::Pair`（方法）

```cpp
Pair(U1&& first, U2&& second) : First(std::forward<U1>(first)) , Second(std::forward<U2>(second))
```

提供 `Pair` 相关的功能；具体语义见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pair::Pair`（方法）

```cpp
Pair(const Pair&)
```

构造 `Pair`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Pair&`。
#### `Pair::Pair`（方法）

```cpp
Pair(Pair&&)
```

构造 `Pair`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Pair&&`。
#### `Pair::operator`（方法）

```cpp
Pair& operator=(const Pair&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Pair::operator`（方法）

```cpp
Pair& operator=(Pair&&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Pair::Swap`（方法）

```cpp
void Swap(Pair& other) noexcept
```

提供 `Swap` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pair::operator`（方法）

```cpp
bool operator==(const Pair& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Pair::operator`（方法）

```cpp
bool operator!=(const Pair& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Pair::operator`（方法）

```cpp
bool operator<(const Pair& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `MakePair`（方法）

```cpp
inline Pair<FirstType, SecondType> MakePair(FirstType&& first, SecondType&& second)
```

构造并返回 `MakePair` 描述的新实例或结果。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `KeyValuePair`（别名）

```cpp
using KeyValuePair = Pair<Key, Value>
```

.NET 风格别名

#### `Optional`（类型）

```cpp
class Optional {
```

类型 `Optional`：职责与用法见下列公开成员。

#### `Optional::Optional`（方法）

```cpp
Optional() noexcept : hasValue(false)
```

提供 `Optional` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::Optional`（方法）

```cpp
Optional(const T& value) : hasValue(true)
```

提供 `Optional` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::Optional`（方法）

```cpp
Optional(T&& value) : hasValue(true)
```

提供 `Optional` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::Optional`（方法）

```cpp
Optional(const Optional& other) : hasValue(other.hasValue)
```

提供 `Optional` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::Optional`（方法）

```cpp
Optional(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>) : hasValue(other.hasValue)
```

提供 `Optional` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::operator`（方法）

```cpp
Optional& operator=(const Optional& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Optional::operator`（方法）

```cpp
Optional& operator=(Optional&& other) noexcept(std::is_nothrow_move_constructible_v<T>)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Optional::~Optional`（方法）

```cpp
~Optional()
```

提供 `~Optional` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::HasValue`（方法）

```cpp
bool HasValue() const noexcept
```

判断当前对象是否具有 `HasValue` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Optional::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::Value`（方法）

```cpp
T& Value()
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::Value`（方法）

```cpp
const T& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Optional::operator`（方法）

```cpp
T& operator*() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Optional::operator`（方法）

```cpp
const T& operator*() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Optional::operator`（方法）

```cpp
T* operator->() noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Optional::operator`（方法）

```cpp
const T* operator->() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Optional::ValueOr`（方法）

```cpp
T ValueOr(const T& fallback) const
```

无值时返回 fallback

- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Swap`（方法）

```cpp
inline void Swap(T& lhs, T& rhs) noexcept(std::is_nothrow_move_constructible_v<T> && std::is_nothrow_move_assignable_v<T>)
```

通用交换：内置数组特化为逐元素交换

- 参数 `lhs`：其类型与用途由方法签名决定。
- 参数 `rhs`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Swap`（方法）

```cpp
inline void Swap(T (&lhs)[N], T (&rhs)[N]) noexcept(std::is_nothrow_swappable_v<T>)
```

函数 `Swap`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `T (&lhs)[N]`。
- 参数 `arg2`：输入参数 `T (&rhs)[N]`。
- 返回：操作结果。
#### `AddressOf`（方法）

```cpp
inline T* AddressOf(T& reference) noexcept
```

取对象真实地址（绕过 operator& 重载）

- 参数 `reference`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Exchange`（方法）

```cpp
inline T Exchange(T& target, U&& newValue)
```

用 newValue 替换 target，返回旧值

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `newValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Core/Version.h

#### `Version`（类型）

```cpp
class Version final {
```

类型 `Version`：职责与用法见下列公开成员。

#### `Version::Unset`（字段）

```cpp
static constexpr Int32 Unset = -1
```

未指定的分量

#### `Version::Version`（方法）

```cpp
constexpr Version() noexcept : major(0) , minor(0) , build(Unset) , revision(Unset)
```

提供 `Version` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Version`（方法）

```cpp
constexpr Version(Int32 majorValue, Int32 minorValue) noexcept : major(majorValue) , minor(minorValue) , build(Unset) , revision(Unset)
```

提供 `Version` 相关的功能；具体语义见实现。

- 参数 `majorValue`：其类型与用途由方法签名决定。
- 参数 `minorValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Version`（方法）

```cpp
constexpr Version(Int32 majorValue, Int32 minorValue, Int32 buildValue) noexcept : major(majorValue) , minor(minorValue) , build(buildValue) , revision(Unset)
```

提供 `Version` 相关的功能；具体语义见实现。

- 参数 `majorValue`：其类型与用途由方法签名决定。
- 参数 `minorValue`：其类型与用途由方法签名决定。
- 参数 `buildValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Version`（方法）

```cpp
constexpr Version(Int32 majorValue, Int32 minorValue, Int32 buildValue, Int32 revisionValue) noexcept : major(majorValue) , minor(minorValue) , build(buildValue) , revision(revisionValue)
```

提供 `Version` 相关的功能；具体语义见实现。

- 参数 `majorValue`：其类型与用途由方法签名决定。
- 参数 `minorValue`：其类型与用途由方法签名决定。
- 参数 `buildValue`：其类型与用途由方法签名决定。
- 参数 `revisionValue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Major`（方法）

```cpp
constexpr Int32 Major() const noexcept
```

提供 `Major` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Minor`（方法）

```cpp
constexpr Int32 Minor() const noexcept
```

提供 `Minor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Build`（方法）

```cpp
constexpr Int32 Build() const noexcept
```

构造并返回 `Build` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Revision`（方法）

```cpp
constexpr Int32 Revision() const noexcept
```

提供 `Revision` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::MajorRevision`（方法）

```cpp
constexpr Int16 MajorRevision() const noexcept
```

Revision 的高 16 位（对应 Version.MajorRevision）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::MinorRevision`（方法）

```cpp
constexpr Int16 MinorRevision() const noexcept
```

Revision 的低 16 位（对应 Version.MinorRevision）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::FieldCount`（方法）

```cpp
constexpr Int32 FieldCount() const noexcept
```

有效分量个数：2 / 3 / 4

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::CompareTo`（方法）

```cpp
constexpr Int32 CompareTo(const Version& other) const noexcept
```

提供 `CompareTo` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::Equals`（方法）

```cpp
constexpr bool Equals(const Version& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Version::GetHashCode`（方法）

```cpp
constexpr SizeType GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Version::operator`（方法）

```cpp
constexpr bool operator==(const Version& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Version::operator`（方法）

```cpp
constexpr bool operator!=(const Version& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Version::operator`（方法）

```cpp
constexpr bool operator<(const Version& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Version::operator`（方法）

```cpp
constexpr bool operator>(const Version& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Version::operator`（方法）

```cpp
constexpr bool operator<=(const Version& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Version::operator`（方法）

```cpp
constexpr bool operator>=(const Version& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Version::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Version::ToString`（方法）

```cpp
String ToString(Int32 fieldCount) const
```

输出前 fieldCount 段（2 / 3 / 4）

- 参数 `fieldCount`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Version::Parse`（方法）

```cpp
static Version Parse(const String& text)
```

解析 "major[.minor[.build[.revision]]]"

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Version::Parse`（方法）

```cpp
static Version Parse(StringView text)
```

解析版本文本（视图版，零拷贝）。

- 参数 `text`：版本视图。
- 返回：解析结果。
#### `Version::Parse`（方法）

```cpp
static Version Parse(const char* data, SizeType length)
```

解析版本文本（指针 + 长度，零分配）。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 返回：解析结果。
#### `Version::Parse`（方法）

```cpp
static Version Parse(const char* text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Version::TryParse`（方法）

```cpp
static bool TryParse(const String& text, Version& result)
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `Version::TryParse`（方法）

```cpp
static bool TryParse(const char* text, Version& result)
```

解析 "major[.minor[.build[.revision]]]"（C 字符串版，不构造 `String`）。

- 参数 `text`：以 '\0' 结尾的版本文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Version::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Version& result)
```

解析版本的视图版（零拷贝）。

- 参数 `text`：版本视图。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Version::TryParse`（方法）

```cpp
static bool TryParse(const char* data, SizeType length, Version& result)
```

指针 + 长度核心：直接按索引扫描，零分配。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
## Bridge/Core/BridgeCAbi.h

#### `BridgeRuntime`（类型）

```cpp
struct BridgeRuntime final {
```

C ABI 运行时上下文：持有注册表与最近一次错误。

#### `BridgeRuntime::registry`（字段）

```cpp
BridgeRegistry registry
```

函数注册表。

#### `BridgeRuntime::lastError`（字段）

```cpp
BridgeError lastError
```

最近一次调用的错误状态。

#### `BridgeRuntime::limits`（字段）

```cpp
BridgeLimits limits
```

资源上限。

#### `BridgeAbiVersion`（方法）

```cpp
inline Int32 BridgeAbiVersion() noexcept
```

取得 C ABI 版本号（十进制 100 表示 1.00）。

- 返回：版本号。
#### `std::int32_t`（别名）

```cpp
typedef std::int32_t ASLBridgeStatus
```

ABI 状态码：与 ASL::Bridge::BridgeStatus 数值一致。

#### `struct`（别名）

```cpp
typedef struct ASLBridgeRuntimeTag ASLBridgeRuntime
```

不透明桥接运行时指针。

#### `ASLBridge_Version`（方法）

```cpp
inline ASLBridgeStatus ASLBridge_Version(void)
```

返回 ABI 版本号。

- 返回：100 表示 1.00。
#### `ASLBridge_RuntimeCreate`（方法）

```cpp
inline ASLBridgeRuntime* ASLBridge_RuntimeCreate(void)
```

创建桥接运行时；失败返回 nullptr。

- 返回：不透明运行时指针。
#### `ASLBridge_RuntimeDestroy`（方法）

```cpp
inline void ASLBridge_RuntimeDestroy(ASLBridgeRuntime* runtime)
```

销毁桥接运行时（nullptr 安全）。

- 参数 `runtime`：运行时指针。
#### `ASLBridge_Register`（方法）

```cpp
inline ASLBridgeStatus ASLBridge_Register( ASLBridgeRuntime* runtime, const char* name, std::int32_t minArity, std::int32_t maxArity, ASLBridgeStatus (*handler)(const ASL::Bridge::BridgeValue*, std::size_t, ASL::Bridge::BridgeValue*))
```

注册一个可由外部语言调用的函数。

- 参数 `runtime`：运行时指针。
- 参数 `name`：函数名（UTF-8）。
- 参数 `minArity`：最少参数个数。
- 参数 `maxArity`：最多参数个数（0 表示不限）。
- 参数 `handler`：C ABI 回调，签名 int32(const ASL::Bridge::BridgeValue*, size_t, ASL::Bridge::BridgeValue*)。
- 返回：状态码；成功为 0。
#### `ASLBridge_CallJson`（方法）

```cpp
inline ASLBridgeStatus ASLBridge_CallJson(ASLBridgeRuntime* runtime, const char* name, const char* argsJson, char** outJson)
```

以 JSON 参数数组调用已注册函数，返回 JSON 结果（需 ASLBridge_FreeString 释放）。

- 参数 `runtime`：运行时指针。
- 参数 `name`：函数名。
- 参数 `argsJson`：JSON 数组文本。
- 参数 `outJson`：输出：JSON 结果文本指针；失败时置为 nullptr。
- 返回：状态码；成功为 0。
#### `ASLBridge_LastError`（方法）

```cpp
inline char* ASLBridge_LastError(ASLBridgeRuntime* runtime)
```

取得最近一次错误的格式化文本（需 ASLBridge_FreeString 释放）。

- 参数 `runtime`：运行时指针。
- 返回：错误文本或空串。
#### `ASLBridge_FreeString`（方法）

```cpp
inline void ASLBridge_FreeString(char* text)
```

释放由 C ABI 分配的 UTF-8 字符串。

- 参数 `text`：字符串指针（nullptr 安全）。
#### `ASLBridge_Count`（方法）

```cpp
inline std::int32_t ASLBridge_Count(ASLBridgeRuntime* runtime)
```

取得已注册函数数量。

- 参数 `runtime`：运行时指针。
- 返回：函数个数；runtime 为空返回 0。
## Bridge/Core/BridgeDynamicLibrary.h

#### `LoadLibraryA`（方法）

```cpp
void* __stdcall LoadLibraryA(const char* fileName)
```

Win32 LoadLibraryA 声明（与 SDK 一致）。

#### `FreeLibrary`（方法）

```cpp
int __stdcall FreeLibrary(void* module)
```

Win32 FreeLibrary 声明。

#### `GetProcAddress`（方法）

```cpp
void* __stdcall GetProcAddress(void* module, const char* name)
```

Win32 GetProcAddress 声明。

#### `BridgeDynamicLibrary`（类型）

```cpp
class BridgeDynamicLibrary final {
```

动态库句柄持有者：RAII 加载与符号解析。

#### `BridgeDynamicLibrary::BridgeDynamicLibrary`（方法）

```cpp
BridgeDynamicLibrary() noexcept
```

构造空的库持有者。

#### `BridgeDynamicLibrary::~BridgeDynamicLibrary`（方法）

```cpp
~BridgeDynamicLibrary()
```

析构时自动卸载动态库。

#### `BridgeDynamicLibrary::BridgeDynamicLibrary`（方法）

```cpp
BridgeDynamicLibrary(const BridgeDynamicLibrary&)
```

禁止拷贝（避免重复释放库句柄）。

#### `BridgeDynamicLibrary::operator`（方法）

```cpp
BridgeDynamicLibrary& operator=(const BridgeDynamicLibrary&)
```

禁止拷贝赋值。

#### `BridgeDynamicLibrary::BridgeDynamicLibrary`（方法）

```cpp
BridgeDynamicLibrary(BridgeDynamicLibrary&& other) noexcept : handle(other.handle)
```

移动构造并转移库句柄所有权。

- 参数 `other`：被移动的库持有者。
#### `BridgeDynamicLibrary::operator`（方法）

```cpp
BridgeDynamicLibrary& operator=(BridgeDynamicLibrary&& other) noexcept
```

移动赋值并释放当前库句柄。

- 参数 `other`：被移动的库持有者。
- 返回：当前对象引用。
#### `BridgeDynamicLibrary::Open`（方法）

```cpp
bool Open(const String& fileName, BridgeError& error)
```

按平台名称加载动态库。

- 参数 `fileName`：库文件名或绝对路径；Windows 可为 "python313.dll"。
- 参数 `error`：输出错误信息。
- 返回：加载成功返回 true。
#### `BridgeDynamicLibrary::Close`（方法）

```cpp
void Close() noexcept
```

卸载当前动态库（可重复调用）。

#### `BridgeDynamicLibrary::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断是否已成功加载库。

- 返回：句柄非空返回 true。
#### `BridgeDynamicLibrary::ResolveRaw`（方法）

```cpp
void* ResolveRaw(const char* symbolName, BridgeError& error) const noexcept
```

解析符号为无类型函数地址。

- 参数 `symbolName`：导出符号名。
- 参数 `error`：输出错误信息。
- 返回：符号地址；缺失时返回 nullptr。
#### `BridgeDynamicLibrary::Resolve`（方法）

```cpp
Fn Resolve(const char* symbolName, BridgeError& error) const noexcept
```

把符号解析为指定函数指针类型（C++ 严格别名安全的 memcpy 转换）。

- 参数 `symbolName`：导出符号名。
- 参数 `error`：输出错误信息。
- 类型参数 `Fn`：目标函数指针类型。
- 返回：函数指针；失败时为 nullptr。
## Bridge/Core/BridgeError.h

#### `BridgeStatus`（类型）

```cpp
enum class BridgeStatus : Int32 {
```

跨语言桥接状态码。

#### `Ok`（枚举值）

```cpp
Ok = 0
```

调用成功。

#### `InvalidArgument`（枚举值）

```cpp
InvalidArgument = 1
```

参数为空、数量不符或格式错误。

#### `TypeMismatch`（枚举值）

```cpp
TypeMismatch = 2
```

值类型与目标语言期望类型不匹配。

#### `OutOfRange`（枚举值）

```cpp
OutOfRange = 3
```

数值或长度超出允许范围。

#### `NotFound`（枚举值）

```cpp
NotFound = 4
```

名字、句柄或符号不存在。

#### `AlreadyExists`（枚举值）

```cpp
AlreadyExists = 5
```

同名函数或句柄已存在。

#### `Timeout`（枚举值）

```cpp
Timeout = 6
```

操作超时。

#### `PermissionDenied`（枚举值）

```cpp
PermissionDenied = 7
```

权限或沙箱策略不允许本次操作。

#### `Unsupported`（枚举值）

```cpp
Unsupported = 8
```

目标语言或运行时不支持该操作。

#### `RuntimeError`（枚举值）

```cpp
RuntimeError = 9
```

目标语言抛出的运行时异常。

#### `Aborted`（枚举值）

```cpp
Aborted = 10
```

调用被主动取消或中止。

#### `LibraryLoadFailed`（枚举值）

```cpp
LibraryLoadFailed = 11
```

动态库加载失败。

#### `SymbolNotFound`（枚举值）

```cpp
SymbolNotFound = 12
```

动态库中没有 requested 符号。

#### `LimitExceeded`（枚举值）

```cpp
LimitExceeded = 13
```

超过输入字节或递归深度上限。

#### `InvalidHandle`（枚举值）

```cpp
InvalidHandle = 14
```

目标对象生命周期已结束或句柄失效。

#### `StatusName`（方法）

```cpp
inline const char* StatusName(BridgeStatus status) noexcept
```

把状态码转成稳定的英文标识，便于日志与跨语言错误映射。

- 参数 `status`：状态码。
- 返回：不含空格的标识文本。
#### `IsOk`（方法）

```cpp
inline bool IsOk(BridgeStatus status) noexcept
```

判断状态码是否表示成功。

- 参数 `status`：状态码。
- 返回：为 Ok 返回 true。
#### `BridgeError`（类型）

```cpp
class BridgeError final {
```

桥接错误：状态码 + 来源 + 可读描述。

#### `BridgeError::BridgeError`（方法）

```cpp
BridgeError() noexcept : status(BridgeStatus::Ok)
```

构造一个成功状态。

#### `BridgeError::BridgeError`（方法）

```cpp
BridgeError(BridgeStatus code, String message, String origin = String()) : status(code), text(std::move(message)), source(std::move(origin))
```

构造带描述的错误。

- 参数 `code`：错误状态码。
- 参数 `message`：UTF-8 错误描述。
- 参数 `origin`：发生错误的模块名，如 "Python" 或 "CAbi"。
#### `BridgeError::Clear`（方法）

```cpp
void Clear() noexcept
```

重置为成功状态并清空文本。

#### `BridgeError::Status`（方法）

```cpp
BridgeStatus Status() const noexcept
```

取得状态码。

- 返回：当前状态码。
#### `BridgeError::IsOk`（方法）

```cpp
bool IsOk() const noexcept
```

判断是否成功。

- 返回：状态码为 Ok 时返回 true。
#### `BridgeError::Message`（方法）

```cpp
const String& Message() const noexcept
```

取得错误描述文本。

- 返回：UTF-8 描述；成功时为空串。
#### `BridgeError::Origin`（方法）

```cpp
const String& Origin() const noexcept
```

取得错误来源模块名。

- 返回：来源标识；未提供时为空串。
#### `BridgeError::Format`（方法）

```cpp
String Format() const
```

生成 "Source[StatusName]: message" 形式的可读文本。

- 返回：便于日志输出的完整描述。
#### `BridgeError::status`（字段）

```cpp
BridgeStatus status
```

状态码字段。

#### `BridgeError::text`（字段）

```cpp
String text
```

错误描述文本。

#### `BridgeError::source`（字段）

```cpp
String source
```

错误来源标识。

## Bridge/Core/BridgeHandleTable.h

#### `BridgeHandle`（类型）

```cpp
class BridgeHandle final {
```

不透明句柄位模式：低 48 位槽号，高 16 位代际（0 表示空句柄）。

#### `BridgeHandle::BridgeHandle`（方法）

```cpp
BridgeHandle() noexcept : bits(0)
```

构造空句柄。

#### `BridgeHandle::BridgeHandle`（方法）

```cpp
explicit BridgeHandle(UInt64 raw) noexcept : bits(raw)
```

从原始位模式构造句柄。

- 参数 `raw`：句柄位模式。
#### `BridgeHandle::Raw`（方法）

```cpp
UInt64 Raw() const noexcept
```

取得原始位模式。

- 返回：可跨 ABI 传递的 UInt64。
#### `BridgeHandle::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断是否为空句柄。

- 返回：位模式为 0 返回 true。
#### `BridgeHandle::Slot`（方法）

```cpp
UInt32 Slot() const noexcept
```

提取槽号。

- 返回：低 48 位槽号。
#### `BridgeHandle::Generation`（方法）

```cpp
UInt16 Generation() const noexcept
```

提取代际。

- 返回：高 16 位代际。
#### `BridgeHandle::ToValue`（方法）

```cpp
BridgeValue ToValue() const noexcept
```

包装为 BridgeValue 的 Handle 类型。

- 返回：Handle 值。
#### `BridgeHandle::FromValue`（方法）

```cpp
static BridgeHandle FromValue(const BridgeValue& value) noexcept
```

从 BridgeValue 还原句柄（类型不符时返回空句柄）。

- 参数 `value`：待转换的值。
- 返回：句柄；类型不为 Handle 时为空。
#### `BridgeHandle::operator`（方法）

```cpp
bool operator==(const BridgeHandle& other) const noexcept
```

比较句柄位模式是否相等。

- 参数 `other`：另一个句柄。
- 返回：位模式相同返回 true。
#### `BridgeHandleTable`（类型）

```cpp
class BridgeHandleTable final {
```

带代际校验的对象句柄表，跨语言只暴露 BridgeHandle。

- 类型参数 `T`：被托管的对象类型。
#### `BridgeHandleTable::Slot`（类型）

```cpp
struct Slot final {
```

槽位条目：代际、占用标记与对象。

#### `BridgeHandleTable::Slot::Slot`（方法）

```cpp
Slot() noexcept : generation(1), occupied(false)
```

构造空槽。

#### `BridgeHandleTable::Slot::generation`（字段）

```cpp
UInt16 generation
```

当前代际。

#### `BridgeHandleTable::Slot::occupied`（字段）

```cpp
bool occupied
```

槽位是否被占用。

#### `BridgeHandleTable::Slot::object`（字段）

```cpp
T object
```

托管对象。

#### `BridgeHandleTable::BridgeHandleTable`（方法）

```cpp
BridgeHandleTable()
```

构造空句柄表。

#### `BridgeHandleTable::Create`（方法）

```cpp
BridgeHandle Create(T value)
```

把对象托管进表并返回不透明句柄。

- 参数 `value`：要托管的对象。
- 返回：新的唯一句柄。
- 说明：优先从空闲槽栈取槽，均摊 O(1)；栈空时追加新槽。
#### `BridgeHandleTable::TryGet`（方法）

```cpp
T* TryGet(BridgeHandle handle) noexcept
```

按句柄读取对象指针。

- 参数 `handle`：不透明句柄。
- 返回：对象指针；句柄失效时返回 nullptr。
#### `BridgeHandleTable::TryGet`（方法）

```cpp
const T* TryGet(BridgeHandle handle) const noexcept
```

按句柄读取只读对象指针。

- 参数 `handle`：不透明句柄。
- 返回：只读对象指针；句柄失效时返回 nullptr。
#### `BridgeHandleTable::Release`（方法）

```cpp
bool Release(BridgeHandle handle) noexcept
```

按句柄释放对象并使该代际句柄永久失效。

- 参数 `handle`：不透明句柄。
- 返回：释放成功返回 true；句柄无效或重复释放返回 false。
#### `BridgeHandleTable::Contains`（方法）

```cpp
bool Contains(BridgeHandle handle) const noexcept
```

判断句柄当前是否有效。

- 参数 `handle`：不透明句柄。
- 返回：有效返回 true。
#### `BridgeHandleTable::Count`（方法）

```cpp
SizeType Count() const noexcept
```

取得当前存活对象数量。

- 返回：存活句柄数。
#### `BridgeHandleTable::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部对象并递增所有槽的代际。

#### `BridgeHandleTable::ResolveOrError`（方法）

```cpp
T* ResolveOrError(const BridgeValue& value, BridgeError& error) noexcept
```

按桥接错误约定校验句柄，失败时填写错误对象。

- 参数 `value`：待校验的 Handle 值。
- 参数 `error`：输出错误。
- 返回：对象指针；无效时返回 nullptr。
## Bridge/Core/BridgeMarshalling.h

#### `BridgeScalar`（类型）

```cpp
class BridgeScalar final {
```

把 BridgeValue 编组为指定 C++ 标量的强类型编组器。

- 类型参数 `T`：目标 C++ 类型（布尔、整数、浮点或 String）。
#### `BridgeScalar::Read`（方法）

```cpp
static bool Read(const BridgeValue& source, T& output, BridgeError& error)
```

从 BridgeValue 解出目标标量。

- 参数 `source`：源值。
- 参数 `output`：输出值。
- 参数 `error`：输出错误信息。
- 返回：转换成功返回 true。
#### `BridgeScalar::Write`（方法）

```cpp
static BridgeValue Write(const T& value)
```

把 C++ 标量包装成 BridgeValue。

- 参数 `value`：源标量。
- 返回：对应的 BridgeValue。
#### `BridgeRecord`（类型）

```cpp
class BridgeRecord final {
```

对象字段访问器：提供必填字段、选填字段与类型化读取。

#### `BridgeRecord::BridgeRecord`（方法）

```cpp
explicit BridgeRecord(const BridgeValue& value) noexcept : value_(&value)
```

包装一个对象值（非对象时按空对象处理）。

- 参数 `value`：对象值。
#### `BridgeRecord::Value`（方法）

```cpp
const BridgeValue& Value() const noexcept
```

取得底层值引用。

- 返回：包装的 BridgeValue。
#### `BridgeRecord::IsObject`（方法）

```cpp
bool IsObject() const noexcept
```

判断是否为对象类型。

- 返回：为 Object 返回 true。
#### `BridgeRecord::Require`（方法）

```cpp
const BridgeValue* Require(const String& key, BridgeError& error) const
```

读取必填字段。

- 参数 `key`：字段名。
- 参数 `error`：输出错误信息。
- 返回：字段值指针；缺失时返回 nullptr 并填写错误。
#### `BridgeRecord::Optional`（方法）

```cpp
BridgeValue Optional(const String& key, BridgeValue fallback = BridgeValue::Null()) const
```

读取选填字段。

- 参数 `key`：字段名。
- 参数 `fallback`：字段缺失时的返回值。
- 返回：字段值或回退值。
#### `BridgeRecord::ReadRequired`（方法）

```cpp
bool ReadRequired(const String& key, T& output, BridgeError& error) const
```

按强类型读取必填字段。

- 参数 `key`：字段名。
- 参数 `output`：输出值。
- 参数 `error`：输出错误信息。
- 类型参数 `T`：目标标量类型。
- 返回：读取与转换成功返回 true。
#### `BridgeRecord::ReadOptional`（方法）

```cpp
bool ReadOptional(const String& key, T& output, const T& fallback, BridgeError& error) const
```

按强类型读取选填字段。

- 参数 `key`：字段名。
- 参数 `output`：输出值；缺失时保持不变。
- 参数 `fallback`：缺失时的默认值。
- 参数 `error`：输出错误信息。
- 类型参数 `T`：目标标量类型。
- 返回：字段存在且转换成功返回 true；缺失返回 true 且不修改 output。
#### `BridgeJsonBridge`（类型）

```cpp
class BridgeJsonBridge final {
```

BridgeValue 与 ASL JSON 的双向编组门面。

#### `BridgeJsonBridge::Serialize`（方法）

```cpp
static String Serialize(const BridgeValue& value)
```

把 BridgeValue 编为 JSON 文本。

- 参数 `value`：源值。
- 返回：UTF-8 JSON 文本。
#### `BridgeJsonBridge::Deserialize`（方法）

```cpp
static bool Deserialize(const String& text, BridgeValue& output, BridgeError& error)
```

从 JSON 文本解出 BridgeValue。

- 参数 `text`：JSON 文本。
- 参数 `output`：输出值。
- 参数 `error`：输出错误信息。
- 返回：解析成功返回 true。
#### `BridgeJsonBridge::ConvertKeyStyle`（方法）

```cpp
static BridgeValue ConvertKeyStyle(const BridgeValue& value, bool toCamel)
```

为对象键名转换命名风格（snake_case ↔ camelCase）。

- 参数 `value`：源值。
- 参数 `toCamel`：为 true 转 camelCase，否则转 snake_case。
- 返回：键名转换后的新值；非对象原样返回。
## Bridge/Core/BridgeRegistry.h

#### `BridgeFunction`（别名）

```cpp
using BridgeFunction = std::function<BridgeValue(const BridgeValue*, SizeType)>
```

函数签名：参数为连续的 BridgeValue 数组，返回 BridgeValue。

#### `BridgeFunctionDescriptor`（类型）

```cpp
struct BridgeFunctionDescriptor final {
```

一个已注册函数的元信息，供绑定生成器生成强类型存根。

#### `BridgeFunctionDescriptor::BridgeFunctionDescriptor`（方法）

```cpp
BridgeFunctionDescriptor()
```

构造空描述符。

#### `BridgeFunctionDescriptor::BridgeFunctionDescriptor`（方法）

```cpp
BridgeFunctionDescriptor(String functionName, SizeType minArgs, SizeType maxArgs, BridgeValueKind returnKind, String summary) : name(std::move(functionName)), minArity(minArgs), maxArity(maxArgs), returnType(returnKind), description(std::move(summary))
```

构造完整描述符。

- 参数 `functionName`：函数名。
- 参数 `minArgs`：最少参数个数。
- 参数 `maxArgs`：最多参数个数（0 表示不限制）。
- 参数 `returnKind`：返回值的中立类型。
- 参数 `summary`：一句话说明。
#### `BridgeFunctionDescriptor::name`（字段）

```cpp
String name
```

函数名。

#### `BridgeFunctionDescriptor::minArity`（字段）

```cpp
SizeType minArity
```

最少参数个数。

#### `BridgeFunctionDescriptor::maxArity`（字段）

```cpp
SizeType maxArity
```

最多参数个数（0 表示可变长）。

#### `BridgeFunctionDescriptor::returnType`（字段）

```cpp
BridgeValueKind returnType = BridgeValueKind::Null
```

返回类型标签。

#### `BridgeFunctionDescriptor::parameterTypes`（字段）

```cpp
std::vector<BridgeValueKind> parameterTypes
```

参数类型标签列表（可用于生成强类型绑定）。

#### `BridgeFunctionDescriptor::description`（字段）

```cpp
String description
```

函数用途说明。

#### `BridgeCallContext`（类型）

```cpp
class BridgeCallContext final {
```

单次调用的作用域守卫：限制嵌套深度与累计调用次数。

#### `BridgeCallContext::BridgeCallContext`（方法）

```cpp
explicit BridgeCallContext(BridgeLimits limits) noexcept : limits_(limits)
```

构造调用上下文。

- 参数 `limits`：资源上限。
#### `BridgeCallContext::Enter`（方法）

```cpp
bool Enter(BridgeError& error)
```

进入一层调用；超过 MaxCallDepth 或总次数上限返回 false。

- 参数 `error`：输出错误信息。
- 返回：允许进入返回 true。
#### `BridgeCallContext::Leave`（方法）

```cpp
void Leave() noexcept
```

离开一层调用。

#### `BridgeCallContext::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

取得当前嵌套深度。

- 返回：深度值。
#### `BridgeCallContext::Calls`（方法）

```cpp
SizeType Calls() const noexcept
```

取得累计调用次数。

- 返回：调用次数。
#### `BridgeCallContext::Limits`（方法）

```cpp
const BridgeLimits& Limits() const noexcept
```

取得资源上限。

- 返回：上限配置。
#### `BridgeRegistry`（类型）

```cpp
class BridgeRegistry final {
```

跨语言函数注册表：名称 → 函数 + 元信息 + 异常屏障。

#### `BridgeRegistry::EntryView`（别名）

```cpp
using EntryView = const BridgeFunctionDescriptor*
```

描述符视图别名。

#### `BridgeRegistry::Register`（方法）

```cpp
bool Register(const BridgeFunctionDescriptor& descriptor, BridgeFunction function, BridgeError& error)
```

注册一个函数。

- 参数 `descriptor`：函数元信息（含名称与参数约束）。
- 参数 `function`：可调用对象。
- 参数 `error`：输出错误信息（同名冲突时填写）。
- 返回：注册成功返回 true。
#### `BridgeRegistry::Unregister`（方法）

```cpp
bool Unregister(const String& name)
```

注销函数。

- 参数 `name`：函数名。
- 返回：注销成功返回 true；不存在返回 false。
#### `BridgeRegistry::Contains`（方法）

```cpp
bool Contains(const String& name) const noexcept
```

判断是否已注册指定函数。

- 参数 `name`：函数名。
- 返回：存在返回 true。
#### `BridgeRegistry::Count`（方法）

```cpp
SizeType Count() const noexcept
```

取得已注册函数数量。

- 返回：函数个数。
#### `BridgeRegistry::Describe`（方法）

```cpp
const BridgeFunctionDescriptor* Describe(const String& name) const noexcept
```

取得函数描述符。

- 参数 `name`：函数名。
- 返回：描述符指针；不存在返回 nullptr。
#### `BridgeRegistry::Descriptors`（方法）

```cpp
const std::vector<EntryView> Descriptors() const
```

取得全部函数描述符。

- 返回：描述符列表常量引用。
#### `BridgeRegistry::Call`（方法）

```cpp
BridgeValue Call(const String& name, const BridgeValue* args, SizeType count, BridgeError& error, const BridgeLimits& limits = BridgeLimits()) const
```

通过 BridgeValue 参数调用函数（含异常屏障与限额校验）。

- 参数 `name`：函数名。
- 参数 `args`：参数数组指针（可为 null，此时 count 必须为 0）。
- 参数 `count`：参数个数。
- 参数 `error`：输出错误信息。
- 参数 `limits`：资源上限（默认构造使用 BridgeLimits）。
- 返回：函数返回值；失败时返回 Null。
#### `BridgeRegistry::InvokeJson`（方法）

```cpp
String InvokeJson(const String& name, const String& argsJson, BridgeError& error) const
```

以 JSON 数组文本调用指定函数并返回 JSON 文本。

- 参数 `name`：函数名。
- 参数 `argsJson`：JSON 数组文本，如 "[1,2]"。
- 参数 `error`：输出错误信息。
- 返回：函数返回值的 JSON 文本；失败时返回空串。
#### `BridgeRegistry::Clear`（方法）

```cpp
void Clear() noexcept
```

清空注册表。

## Bridge/Core/BridgeValue.h

#### `BridgeValueKind`（类型）

```cpp
enum class BridgeValueKind : UInt8 {
```

BridgeValue 的九种中立类型标签。

#### `Null`（枚举值）

```cpp
Null = 0
```

空值，对应 Python None / JS null / C# null / Lua nil。

#### `Boolean`（枚举值）

```cpp
Boolean = 1
```

布尔值。

#### `Integer`（枚举值）

```cpp
Integer = 2
```

64 位有符号整数。

#### `Float`（枚举值）

```cpp
Float = 3
```

64 位 IEEE-754 浮点数。

#### `String`（枚举值）

```cpp
String = 4
```

UTF-8 字符串。

#### `Bytes`（枚举值）

```cpp
Bytes = 5
```

原始字节序列（可含 NUL）。

#### `Array`（枚举值）

```cpp
Array = 6
```

有序值数组。

#### `Object`（枚举值）

```cpp
Object = 7
```

保持插入顺序的键值对对象。

#### `Handle`（枚举值）

```cpp
Handle = 8
```

不透明句柄（高 16 位为代际，低 48 位为槽号）。

#### `KindName`（方法）

```cpp
inline const char* KindName(BridgeValueKind kind) noexcept
```

把值类型标签转成稳定英文名称。

- 参数 `kind`：类型标签。
- 返回：类型名。
#### `BridgeLimits`（类型）

```cpp
struct BridgeLimits final {
```

桥接输入校验的资源上限。

#### `BridgeLimits::MaxDepth`（字段）

```cpp
SizeType MaxDepth = 32
```

值最大嵌套深度（默认 32）。

#### `BridgeLimits::MaxEntries`（字段）

```cpp
SizeType MaxEntries = 65536
```

单个数组或对象的最大元素数（默认 65536）。

#### `BridgeLimits::MaxBytes`（字段）

```cpp
SizeType MaxBytes = 16u * 1024u * 1024u
```

整棵值树允许占用的最大估算字节数（默认 16 MiB）。

#### `BridgeLimits::MaxStringBytes`（字段）

```cpp
SizeType MaxStringBytes = 4u * 1024u * 1024u
```

单个字符串或字节串的最大长度（默认 4 MiB）。

#### `BridgeLimits::MaxCallDepth`（字段）

```cpp
SizeType MaxCallDepth = 16
```

单次调用允许的最大嵌套调用深度（默认 16）。

#### `BridgeValue`（类型）

```cpp
class BridgeValue final {
```

跨语言桥接的中立值：自包含、深拷贝、可校验。

#### `BridgeValue::Member`（别名）

```cpp
using Member = Pair<String, BridgeValue>
```

对象成员类型（保留插入顺序）。

#### `BridgeValue::ObjectStorage`（别名）

```cpp
using ObjectStorage = std::vector<Member>
```

成员容器类型。

#### `BridgeValue::ArrayStorage`（别名）

```cpp
using ArrayStorage = std::vector<BridgeValue>
```

数组容器类型。

#### `BridgeValue::ByteStorage`（别名）

```cpp
using ByteStorage = std::vector<UInt8>
```

字节容器类型。

#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue() noexcept : kind(BridgeValueKind::Null), booleanValue(false), integerValue(0), floatValue(0.0), handleValue(0)
```

默认构造为 null。

#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(bool value) noexcept : kind(BridgeValueKind::Boolean), booleanValue(value), integerValue(0), floatValue(0.0), handleValue(0)
```

构造布尔值。

- 参数 `value`：布尔值。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(Int32 value) noexcept : kind(BridgeValueKind::Integer), booleanValue(false), integerValue(static_cast<Int64>(value)), floatValue(0.0), handleValue(0)
```

构造 32 位有符号整数值（消除整数字面量的重载歧义）。

- 参数 `value`：32 位整数。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(UInt32 value) noexcept : kind(BridgeValueKind::Integer), booleanValue(false), integerValue(static_cast<Int64>(value)), floatValue(0.0), handleValue(0)
```

构造 32 位无符号整数值。

- 参数 `value`：32 位无符号整数。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(Int64 value) noexcept : kind(BridgeValueKind::Integer), booleanValue(false), integerValue(value), floatValue(0.0), handleValue(0)
```

构造有符号整数值。

- 参数 `value`：64 位整数。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(Float64 value) noexcept : kind(BridgeValueKind::Float), booleanValue(false), integerValue(0), floatValue(value), handleValue(0)
```

构造浮点数值。

- 参数 `value`：双精度浮点。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(String value) : kind(BridgeValueKind::String), booleanValue(false), integerValue(0), floatValue(0.0), handleValue(0), stringValue(std::move(value))
```

构造 UTF-8 字符串值。

- 参数 `value`：字符串内容。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(const char* text) : BridgeValue(text != nullptr ? String(text) : String())
```

构造 UTF-8 字符串值（从 C 字符串）。

- 参数 `text`：NUL 结尾文本。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(ByteStorage bytes) : kind(BridgeValueKind::Bytes), booleanValue(false), integerValue(0), floatValue(0.0), handleValue(0), bytesValue(std::move(bytes))
```

构造字节序列值。

- 参数 `bytes`：原始字节。
#### `BridgeValue::BridgeValue`（方法）

```cpp
BridgeValue(ArrayStorage items) : kind(BridgeValueKind::Array), booleanValue(false), integerValue(0), floatValue(0.0), handleValue(0), arrayValue(std::move(items))
```

构造数组值。

- 参数 `items`：数组元素。
#### `BridgeValue::BridgeValue`（方法）

```cpp
explicit BridgeValue(UInt64 handle) noexcept : kind(BridgeValueKind::Handle), booleanValue(false), integerValue(0), floatValue(0.0), handleValue(handle)
```

构造不透明句柄值。

- 参数 `handle`：句柄位模式。
#### `BridgeValue::Null`（方法）

```cpp
static BridgeValue Null() noexcept
```

创建 null 值。

- 返回：Null 类型的值。
#### `BridgeValue::Boolean`（方法）

```cpp
static BridgeValue Boolean(bool value) noexcept
```

创建布尔值。

- 参数 `value`：布尔值。
- 返回：Boolean 类型的值。
#### `BridgeValue::Integer`（方法）

```cpp
static BridgeValue Integer(Int64 value) noexcept
```

创建整数值。

- 参数 `value`：64 位整数。
- 返回：Integer 类型的值。
#### `BridgeValue::Float`（方法）

```cpp
static BridgeValue Float(Float64 value) noexcept
```

创建浮点值。

- 参数 `value`：双精度浮点。
- 返回：Float 类型的值。
#### `BridgeValue::Text`（方法）

```cpp
static BridgeValue Text(String value)
```

创建字符串值。

- 参数 `value`：UTF-8 文本。
- 返回：String 类型的值。
#### `BridgeValue::Binary`（方法）

```cpp
static BridgeValue Binary(const UInt8* data, SizeType length)
```

创建二进制字节值。

- 参数 `data`：数据指针，可为 null（此时要求长度为 0）。
- 参数 `length`：字节数。
- 返回：Bytes 类型的值；参数非法时返回 Null。
#### `BridgeValue::Array`（方法）

```cpp
static BridgeValue Array()
```

创建数组值。

- 返回：空数组值。
#### `BridgeValue::Object`（方法）

```cpp
static BridgeValue Object()
```

创建对象值。

- 返回：空对象值。
#### `BridgeValue::Kind`（方法）

```cpp
BridgeValueKind Kind() const noexcept
```

取得类型标签。

- 返回：当前值的类型。
#### `BridgeValue::TypeName`（方法）

```cpp
const char* TypeName() const noexcept
```

取得类型名。

- 返回：稳定英文类型名。
#### `BridgeValue::Is`（方法）

```cpp
bool Is(BridgeValueKind expected) const noexcept
```

判断是否为指定类型。

- 参数 `expected`：期望类型。
- 返回：类型相符返回 true。
#### `BridgeValue::IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

判断是否为 null。

- 返回：为 Null 返回 true。
#### `BridgeValue::IsBoolean`（方法）

```cpp
bool IsBoolean() const noexcept
```

判断是否为布尔。

- 返回：为 Boolean 返回 true。
#### `BridgeValue::IsInteger`（方法）

```cpp
bool IsInteger() const noexcept
```

判断是否为整数。

- 返回：为 Integer 返回 true。
#### `BridgeValue::IsFloat`（方法）

```cpp
bool IsFloat() const noexcept
```

判断是否为浮点数。

- 返回：为 Float 返回 true。
#### `BridgeValue::IsNumber`（方法）

```cpp
bool IsNumber() const noexcept
```

判断是否为数值（整数或浮点）。

- 返回：为 Integer 或 Float 返回 true。
#### `BridgeValue::IsString`（方法）

```cpp
bool IsString() const noexcept
```

判断是否为字符串。

- 返回：为 String 返回 true。
#### `BridgeValue::IsBytes`（方法）

```cpp
bool IsBytes() const noexcept
```

判断是否为字节序列。

- 返回：为 Bytes 返回 true。
#### `BridgeValue::IsArray`（方法）

```cpp
bool IsArray() const noexcept
```

判断是否为数组。

- 返回：为 Array 返回 true。
#### `BridgeValue::IsObject`（方法）

```cpp
bool IsObject() const noexcept
```

判断是否为对象。

- 返回：为 Object 返回 true。
#### `BridgeValue::IsHandle`（方法）

```cpp
bool IsHandle() const noexcept
```

判断是否为不透明句柄。

- 返回：为 Handle 返回 true。
#### `BridgeValue::AsBoolean`（方法）

```cpp
bool AsBoolean(bool fallback = false) const noexcept
```

取布尔值。

- 参数 `fallback`：类型不符时的返回值。
- 返回：布尔值或回退值。
#### `BridgeValue::AsInteger`（方法）

```cpp
Int64 AsInteger(Int64 fallback = 0) const noexcept
```

取整数值；浮点值向零截断。

- 参数 `fallback`：非数值时的返回值。
- 返回：64 位整数或回退值。
#### `BridgeValue::AsFloat`（方法）

```cpp
Float64 AsFloat(Float64 fallback = 0.0) const noexcept
```

取双精度浮点值；整数值按 double 转换。

- 参数 `fallback`：非数值时的返回值。
- 返回：浮点值或回退值。
#### `BridgeValue::AsString`（方法）

```cpp
const String& AsString() const noexcept
```

取字符串引用。

- 返回：String 引用；非 String 时返回静态空串。
#### `BridgeValue::AsBytes`（方法）

```cpp
const ByteStorage& AsBytes() const noexcept
```

取字节容器引用。

- 返回：字节向量引用；非 Bytes 时返回静态空向量。
#### `BridgeValue::AsArray`（方法）

```cpp
const ArrayStorage& AsArray() const noexcept
```

取数组容器引用。

- 返回：数组引用；非 Array 时返回静态空数组。
#### `BridgeValue::AsObject`（方法）

```cpp
const ObjectStorage& AsObject() const noexcept
```

取对象成员容器引用。

- 返回：成员引用；非 Object 时返回静态空容器。
#### `BridgeValue::AsHandle`（方法）

```cpp
UInt64 AsHandle() const noexcept
```

取不透明句柄位模式。

- 返回：句柄值；非 Handle 时返回 0。
#### `BridgeValue::MutableArray`（方法）

```cpp
ArrayStorage& MutableArray()
```

取得可写数组容器（非数组时置为 Array 类型）。

- 返回：可写数组引用。
#### `BridgeValue::MutableObject`（方法）

```cpp
ObjectStorage& MutableObject()
```

取得可写对象容器（非对象时置为 Object 类型）。

- 返回：可写成员引用。
#### `BridgeValue::Push`（方法）

```cpp
void Push(BridgeValue value)
```

向数组追加元素（非数组时自动转为数组）。

- 参数 `value`：待追加元素。
#### `BridgeValue::Set`（方法）

```cpp
void Set(String key, BridgeValue value)
```

按 key 设置对象成员（不存在则追加，存在则覆盖）。

- 参数 `key`：UTF-8 键名。
- 参数 `value`：成员值。
#### `BridgeValue::Find`（方法）

```cpp
const BridgeValue* Find(const String& key) const noexcept
```

查找对象成员。

- 参数 `key`：键名。
- 返回：成员值指针；不存在或类型不符时返回 nullptr。
#### `BridgeValue::FindView`（方法）

```cpp
const BridgeValue* FindView(const StringView& key) const noexcept
```

按键视图查找对象成员（热路径零分配）。

- 参数 `key`：键名视图。
- 返回：成员值指针；不存在或类型不符时返回 nullptr。
#### `BridgeValue::FindPath`（方法）

```cpp
const BridgeValue* FindPath(const String& path) const
```

按路径查找嵌套成员（点号分隔；数组用十进制下标）。

- 参数 `path`：例如 "user.address.city" 或 "items.0.name"。
- 返回：命中的值指针；任何一段不存在或类型不符返回 nullptr。
#### `BridgeValue::EstimateBytes`（方法）

```cpp
SizeType EstimateBytes() const
```

估算整棵值树占用的字节数（用于限额检查）。

- 返回：估算字节数，不含 C++ 对象自身固定开销。
#### `BridgeValue::Validate`（方法）

```cpp
bool Validate(const BridgeLimits& limits, BridgeError& error) const
```

按资源上限校验整棵值树。

- 参数 `limits`：资源上限。
- 参数 `error`：输出：失败时的 BridgeError。
- 返回：全部在限额内返回 true。
#### `BridgeValue::Equals`（方法）

```cpp
bool Equals(const BridgeValue& other) const
```

按结构相等比较两个值（浮点精确比较）。

- 参数 `other`：另一个值。
- 返回：类型与内容完全一致返回 true。
#### `BridgeValue::ToJsonText`（方法）

```cpp
String ToJsonText() const
```

把值序列化为 JSON 文本（Handle 写为无符号整数）。

- 返回：JSON 文本；Bytes 写为 base64 字符串。
- 说明：直接写入 StringBuilder，不经中间 JsonValue 树，与 `ToJson().ToText(false)` 的输出逐字节一致。
#### `BridgeValue::ToJson`（方法）

```cpp
Serialization::JsonValue ToJson() const
```

转换为 ASL JSON 值。

- 返回：等价的 JsonValue；Bytes 编为 base64。
#### `BridgeValue::FromJsonText`（方法）

```cpp
static bool FromJsonText(const String& text, BridgeValue& output, BridgeError& error)
```

从 JSON 文本解析 BridgeValue（Bytes 不支持自动还原，保持为 String）。

- 参数 `text`：UTF-8 JSON 文本。
- 参数 `output`：输出值。
- 参数 `error`：输出错误信息。
- 返回：解析成功返回 true。
#### `BridgeValue::FromJson`（方法）

```cpp
static BridgeValue FromJson(const Serialization::JsonValue& json)
```

从 ASL JsonValue 转换为 BridgeValue。

- 参数 `json`：JSON 值。
- 返回：等价的 BridgeValue。
#### `BridgeValue::EncodeBase64`（方法）

```cpp
static String EncodeBase64(const UInt8* data, SizeType length)
```

把字节序列编码为规范 Base64 文本。

- 参数 `data`：字节指针。
- 参数 `length`：字节数。
- 返回：Base64 文本。
#### `BridgeValue::DecodeBase64`（方法）

```cpp
static bool DecodeBase64(const String& text, ByteStorage& output)
```

解码规范 Base64 文本（拒绝非法字符与尾位非零）。

- 参数 `text`：Base64 文本。
- 参数 `output`：输出字节容器。
- 返回：解码成功返回 true。
#### `BridgeValue::Reset`（方法）

```cpp
void Reset(BridgeValueKind newKind) noexcept
```

重置为指定类型并清空旧容器。

- 参数 `newKind`：目标类型。