# ASL API 参考 · ReverseEngineering

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 47 |
| 方法 / 函数 | 77 |
| 字段 | 168 |
| 枚举值 | 126 |
| 符号总数 | 418 |
| 已文档化 | 418 |

## 头文件

- `ASL/ReverseEngineering/Arm32Decoder.h`
- `ASL/ReverseEngineering/Arm64Decoder.h`
- `ASL/ReverseEngineering/BinaryPatternPerfKernels.h`
- `ASL/ReverseEngineering/BytePattern.h`
- `ASL/ReverseEngineering/CoffSymbols.h`
- `ASL/ReverseEngineering/DwarfLineTable.h`
- `ASL/ReverseEngineering/ElfSections.h`
- `ASL/ReverseEngineering/MachOSections.h`
- `ASL/ReverseEngineering/PeSections.h`
- `ASL/ReverseEngineering/ReverseEngineering.h`
- `ASL/ReverseEngineering/StringExtractor.h`

## ASL/ReverseEngineering/Arm32Decoder.h

#### `ArmState`（类型）

```cpp
enum class ArmState : UInt8 {
```

ARM 指令集状态。

#### `Arm`（枚举值）

```cpp
Arm = 0,   ///< A32（4 字节对齐）
```

枚举值 `Arm`。

#### `Thumb`（枚举值）

```cpp
Thumb = 1, ///< T32（2 字节对齐，可变长）
```

枚举值 `Thumb`。

#### `Arm32Opcode`（类型）

```cpp
enum class Arm32Opcode : UInt8 {
```

ARM32 / Thumb 指令类别。

#### `Unknown`（枚举值）

```cpp
Unknown = 0
```

枚举值 `Unknown`。

#### `Add`（枚举值）

```cpp
Add
```

枚举值 `Add`。

#### `Sub`（枚举值）

```cpp
Sub
```

枚举值 `Sub`。

#### `Move`（枚举值）

```cpp
Move
```

枚举值 `Move`。

#### `MoveNot`（枚举值）

```cpp
MoveNot
```

枚举值 `MoveNot`。

#### `Compare`（枚举值）

```cpp
Compare
```

枚举值 `Compare`。

#### `Test`（枚举值）

```cpp
Test
```

枚举值 `Test`。

#### `Load`（枚举值）

```cpp
Load
```

枚举值 `Load`。

#### `Store`（枚举值）

```cpp
Store
```

枚举值 `Store`。

#### `LoadByte`（枚举值）

```cpp
LoadByte
```

枚举值 `LoadByte`。

#### `StoreByte`（枚举值）

```cpp
StoreByte
```

枚举值 `StoreByte`。

#### `Branch`（枚举值）

```cpp
Branch
```

枚举值 `Branch`。

#### `BranchLink`（枚举值）

```cpp
BranchLink
```

枚举值 `BranchLink`。

#### `BranchExchange`（枚举值）

```cpp
BranchExchange
```

枚举值 `BranchExchange`。

#### `BranchLinkExchange`（枚举值）

```cpp
BranchLinkExchange
```

枚举值 `BranchLinkExchange`。

#### `Push`（枚举值）

```cpp
Push
```

枚举值 `Push`。

#### `Pop`（枚举值）

```cpp
Pop
```

枚举值 `Pop`。

#### `MoveWide`（枚举值）

```cpp
MoveWide
```

枚举值 `MoveWide`。

#### `MoveTop`（枚举值）

```cpp
MoveTop
```

枚举值 `MoveTop`。

#### `NoOperation`（枚举值）

```cpp
NoOperation
```

枚举值 `NoOperation`。

#### `Arm32Condition`（类型）

```cpp
enum class Arm32Condition : UInt8 {
```

ARM32 / Thumb 条件码（高 4 位，与 A32 一致）。

#### `Equal`（枚举值）

```cpp
Equal = 0,           ///< EQ
```

枚举值 `Equal`。

#### `NotEqual`（枚举值）

```cpp
NotEqual = 1,        ///< NE
```

枚举值 `NotEqual`。

#### `CarrySet`（枚举值）

```cpp
CarrySet = 2,        ///< CS / HS
```

枚举值 `CarrySet`。

#### `CarryClear`（枚举值）

```cpp
CarryClear = 3,      ///< CC / LO
```

枚举值 `CarryClear`。

#### `Minus`（枚举值）

```cpp
Minus = 4,           ///< MI
```

枚举值 `Minus`。

#### `Plus`（枚举值）

```cpp
Plus = 5,            ///< PL
```

枚举值 `Plus`。

#### `Overflow`（枚举值）

```cpp
Overflow = 6,        ///< VS
```

枚举值 `Overflow`。

#### `NoOverflow`（枚举值）

```cpp
NoOverflow = 7,      ///< VC
```

枚举值 `NoOverflow`。

#### `Higher`（枚举值）

```cpp
Higher = 8,          ///< HI
```

枚举值 `Higher`。

#### `LowerOrSame`（枚举值）

```cpp
LowerOrSame = 9,     ///< LS
```

枚举值 `LowerOrSame`。

#### `GreaterOrEqual`（枚举值）

```cpp
GreaterOrEqual = 10, ///< GE
```

枚举值 `GreaterOrEqual`。

#### `LessThan`（枚举值）

```cpp
LessThan = 11,       ///< LT
```

枚举值 `LessThan`。

#### `GreaterThan`（枚举值）

```cpp
GreaterThan = 12,    ///< GT
```

枚举值 `GreaterThan`。

#### `LessOrEqual`（枚举值）

```cpp
LessOrEqual = 13,    ///< LE
```

枚举值 `LessOrEqual`。

#### `Always`（枚举值）

```cpp
Always = 14,         ///< AL
```

枚举值 `Always`。

#### `Never`（枚举值）

```cpp
Never = 15,          ///< NV（A32 里也用作 BLX 的条件域编码）
```

枚举值 `Never`。

#### `Arm32Instruction`（类型）

```cpp
struct Arm32Instruction final {
```

一条解码后的 ARM32 / Thumb 指令。

#### `Arm32Instruction::Encoding`（字段）

```cpp
UInt32 Encoding
```

原始编码（Thumb 16 位时只用低 16 位）。

#### `Arm32Instruction::Opcode`（字段）

```cpp
Arm32Opcode Opcode = Arm32Opcode::Unknown
```

指令类别。

#### `Arm32Instruction::Size`（字段）

```cpp
SizeType Size = 4
```

本条指令占用的字节数（2 或 4）。

- 说明：**必须用它来前进**。见文件头关于「按 4 字节前进会切碎 Thumb」的说明。
#### `Arm32Instruction::Destination`（字段）

```cpp
UInt8 Destination
```

目标寄存器（R0..R15）。

#### `Arm32Instruction::Source`（字段）

```cpp
UInt8 Source
```

第一个源寄存器。

#### `Arm32Instruction::Source2`（字段）

```cpp
UInt8 Source2
```

第二个源寄存器。

#### `Arm32Instruction::Immediate`（字段）

```cpp
Int64 Immediate
```

立即数。

#### `Arm32Instruction::Offset`（字段）

```cpp
Int64 Offset
```

内存访问位移。

#### `Arm32Instruction::Target`（字段）

```cpp
UInt64 Target
```

分支目标（绝对地址，已按状态修正 bit0）。

#### `Arm32Instruction::Condition`（字段）

```cpp
Arm32Condition Condition = Arm32Condition::Always
```

条件码。

#### `Arm32Instruction::RegisterList`（字段）

```cpp
UInt16 RegisterList
```

寄存器列表掩码（仅 PUSH / POP / LDM / STM 族有效）。

#### `Arm32Instruction::State`（字段）

```cpp
ArmState State = ArmState::Arm
```

本条指令执行时的指令集状态。

#### `Arm32Instruction::TargetIsThumb`（字段）

```cpp
bool TargetIsThumb = false
```

是否在目标地址上切换到 Thumb（BX / BLX 的 bit0 判定结果）。

#### `Arm32Decoder`（类型）

```cpp
class Arm32Decoder final {
```

ARM32 / Thumb 指令解码器。

- 说明：全部函数静态、无状态。只处理小端字节序。 返回 `false` 表示编码不在覆盖范围内，调用方应据 `Size` 前进 并记作「未知」。
#### `Arm32Decoder::kThumbSize`（字段）

```cpp
static constexpr SizeType kThumbSize = 2
```

Thumb 指令的最小长度。

#### `Arm32Decoder::kArmSize`（字段）

```cpp
static constexpr SizeType kArmSize = 4
```

ARM 指令长度。

#### `Arm32Decoder::Arm32Decoder`（方法）

```cpp
Arm32Decoder()
```

禁止实例化。

#### `Arm32Decoder::Decode`（方法）

```cpp
static bool Decode(Collections::Span<const Byte> data, SizeType available, UInt64 address, ArmState state, Arm32Instruction& instruction)
```

从字节流读一条指令并解码。

- 参数 `data`：字节流起始。
- 参数 `available`：可读字节数。
- 参数 `address`：该处地址（用于分支目标计算）。
- 参数 `state`：当前指令集状态。
- 参数 `instruction`：输出：解码结果。
- 返回：至少读到一个完整的指令单元并识别成功时返回 true。
- 说明：即使返回 `false`，`instruction.Size` 也会被填成 「这一单元有多长」，以便调用方继续扫描 —— 否则遇到一条未知编码 就只能停下整段分析。这是与 AArch64 定长解码器最大的接口差别。
#### `Arm32Decoder::ConditionName`（方法）

```cpp
static String ConditionName(Arm32Condition condition)
```

把条件码转成两位助记符。

- 参数 `condition`：条件码。
- 返回：形如 `"eq"` 的文本。
## ASL/ReverseEngineering/Arm64Decoder.h

#### `Arm64Opcode`（类型）

```cpp
enum class Arm64Opcode : UInt8 {
```

ARM64 指令类别。

#### `Unknown`（枚举值）

```cpp
Unknown = 0
```

枚举值 `Unknown`。

#### `Add`（枚举值）

```cpp
Add
```

枚举值 `Add`。

#### `Sub`（枚举值）

```cpp
Sub
```

枚举值 `Sub`。

#### `Movz`（枚举值）

```cpp
Movz
```

枚举值 `Movz`。

#### `Movn`（枚举值）

```cpp
Movn
```

枚举值 `Movn`。

#### `Movk`（枚举值）

```cpp
Movk
```

枚举值 `Movk`。

#### `MovRegister`（枚举值）

```cpp
MovRegister
```

枚举值 `MovRegister`。

#### `Load`（枚举值）

```cpp
Load
```

枚举值 `Load`。

#### `Store`（枚举值）

```cpp
Store
```

枚举值 `Store`。

#### `LoadByte`（枚举值）

```cpp
LoadByte
```

枚举值 `LoadByte`。

#### `StoreByte`（枚举值）

```cpp
StoreByte
```

枚举值 `StoreByte`。

#### `Branch`（枚举值）

```cpp
Branch
```

枚举值 `Branch`。

#### `BranchLink`（枚举值）

```cpp
BranchLink
```

枚举值 `BranchLink`。

#### `BranchConditional`（枚举值）

```cpp
BranchConditional
```

枚举值 `BranchConditional`。

#### `CompareBranchZero`（枚举值）

```cpp
CompareBranchZero
```

枚举值 `CompareBranchZero`。

#### `CompareBranchNonZero`（枚举值）

```cpp
CompareBranchNonZero
```

枚举值 `CompareBranchNonZero`。

#### `TestBitZero`（枚举值）

```cpp
TestBitZero
```

枚举值 `TestBitZero`。

#### `TestBitNonZero`（枚举值）

```cpp
TestBitNonZero
```

枚举值 `TestBitNonZero`。

#### `Return`（枚举值）

```cpp
Return
```

枚举值 `Return`。

#### `BranchRegister`（枚举值）

```cpp
BranchRegister
```

枚举值 `BranchRegister`。

#### `BranchLinkRegister`（枚举值）

```cpp
BranchLinkRegister
```

枚举值 `BranchLinkRegister`。

#### `NoOperation`（枚举值）

```cpp
NoOperation
```

枚举值 `NoOperation`。

#### `AddressOf`（枚举值）

```cpp
AddressOf
```

枚举值 `AddressOf`。

#### `AddressOfPage`（枚举值）

```cpp
AddressOfPage
```

枚举值 `AddressOfPage`。

#### `Arm64Condition`（类型）

```cpp
enum class Arm64Condition : UInt8 {
```

ARM64 条件码（与编码里的 4 位一致）。

#### `Equal`（枚举值）

```cpp
Equal = 0,           ///< EQ
```

枚举值 `Equal`。

#### `NotEqual`（枚举值）

```cpp
NotEqual = 1,        ///< NE
```

枚举值 `NotEqual`。

#### `CarrySet`（枚举值）

```cpp
CarrySet = 2,        ///< CS / HS
```

枚举值 `CarrySet`。

#### `CarryClear`（枚举值）

```cpp
CarryClear = 3,      ///< CC / LO
```

枚举值 `CarryClear`。

#### `Minus`（枚举值）

```cpp
Minus = 4,           ///< MI
```

枚举值 `Minus`。

#### `Plus`（枚举值）

```cpp
Plus = 5,            ///< PL
```

枚举值 `Plus`。

#### `Overflow`（枚举值）

```cpp
Overflow = 6,        ///< VS
```

枚举值 `Overflow`。

#### `NoOverflow`（枚举值）

```cpp
NoOverflow = 7,      ///< VC
```

枚举值 `NoOverflow`。

#### `Higher`（枚举值）

```cpp
Higher = 8,          ///< HI
```

枚举值 `Higher`。

#### `LowerOrSame`（枚举值）

```cpp
LowerOrSame = 9,     ///< LS
```

枚举值 `LowerOrSame`。

#### `GreaterOrEqual`（枚举值）

```cpp
GreaterOrEqual = 10, ///< GE
```

枚举值 `GreaterOrEqual`。

#### `LessThan`（枚举值）

```cpp
LessThan = 11,       ///< LT
```

枚举值 `LessThan`。

#### `GreaterThan`（枚举值）

```cpp
GreaterThan = 12,    ///< GT
```

枚举值 `GreaterThan`。

#### `LessOrEqual`（枚举值）

```cpp
LessOrEqual = 13,    ///< LE
```

枚举值 `LessOrEqual`。

#### `Always`（枚举值）

```cpp
Always = 14,         ///< AL（同时用作 B 的无条件编码）
```

枚举值 `Always`。

#### `Never`（枚举值）

```cpp
Never = 15,          ///< NV
```

枚举值 `Never`。

#### `Arm64Instruction`（类型）

```cpp
struct Arm64Instruction final {
```

一条解码后的 ARM64 指令。

#### `Arm64Instruction::Encoding`（字段）

```cpp
UInt32 Encoding
```

原始 4 字节编码（按小端读出的整数）。

#### `Arm64Instruction::Opcode`（字段）

```cpp
Arm64Opcode Opcode = Arm64Opcode::Unknown
```

指令类别。

#### `Arm64Instruction::Destination`（字段）

```cpp
UInt8 Destination
```

目标寄存器编号（0..31；31 的语义随指令变化）。

#### `Arm64Instruction::Source`（字段）

```cpp
UInt8 Source
```

第一个源寄存器。

#### `Arm64Instruction::Source2`（字段）

```cpp
UInt8 Source2
```

第二个源寄存器（仅寄存器形式有效）。

#### `Arm64Instruction::Is64Bit`（字段）

```cpp
bool Is64Bit = false
```

是否使用 64 位宽度（`true` = X 寄存器，`false` = W）。

#### `Arm64Instruction::Immediate`（字段）

```cpp
Int64 Immediate
```

立即数（已按指令语义算好，例如 ADD 的移位后值）。

#### `Arm64Instruction::Offset`（字段）

```cpp
Int64 Offset
```

内存访问的位移或偏移量。

#### `Arm64Instruction::Target`（字段）

```cpp
UInt64 Target
```

分支 / 跳转目标（绝对地址，以 `Address` 为基准算好）。

#### `Arm64Instruction::Condition`（字段）

```cpp
Arm64Condition Condition = Arm64Condition::Always
```

条件码（仅条件分支与 CSEL 类有效）。

#### `Arm64Instruction::WriteBack`（字段）

```cpp
bool WriteBack = false
```

是否写回基址（前后变址寻址）。

#### `Arm64Instruction::PreIndex`（字段）

```cpp
bool PreIndex = false
```

是否在访问前/后应用偏移（前后变址）。

#### `Arm64Decoder`（类型）

```cpp
class Arm64Decoder final {
```

ARM64 指令解码器。

- 说明：全部函数静态、无状态。不读全局，不依赖指令顺序，因此可以随意跳读。 返回 `false` 表示该 32 位编码不在本模块覆盖范围内 —— 这是**正常结果**，不是错误。调用方应当据此把该处标为「未知」并 前进 4 字节，而不是试图解释它。
#### `Arm64Decoder::kInstructionSize`（字段）

```cpp
static constexpr SizeType kInstructionSize = 4
```

ARM64 指令固定长度。

#### `Arm64Decoder::Arm64Decoder`（方法）

```cpp
Arm64Decoder()
```

禁止实例化。

#### `Arm64Decoder::Decode`（方法）

```cpp
static bool Decode(UInt32 encoding, UInt64 address, Arm64Instruction& instruction)
```

解码一条指令。

- 参数 `encoding`：4 字节编码（小端读出的 32 位整数）。
- 参数 `address`：该指令的运行时地址，用于计算分支目标。
- 参数 `instruction`：输出：解码结果。
- 返回：识别成功返回 true。
- 说明：是**当前指令**的地址。分支偏移按 「当前地址 + 立即数 × 4」计算；写成「下一条 + ...」会让所有目标 统一偏 4 字节，而这个偏差在本函数内看不出来。
#### `Arm64Decoder::Format`（方法）

```cpp
static String Format(const Arm64Instruction& instruction)
```

把指令格式化成可读文本（用于调试与测试对齐）。

- 参数 `instruction`：已解码的指令。
- 返回：形如 `"add x0, x1, #4"` 的文本。
- 说明：只用于人工核对与测试输出，**不追求与任何汇编器逐字一致**。 特别是位移量一律按十进制打印（除 ADRP 用十六进制页偏移）， 因为这里的目标是「人能读懂」，而不是「能再汇编回去」。
#### `Arm64Decoder::ConditionName`（方法）

```cpp
static String ConditionName(Arm64Condition condition)
```

把条件码转成两位助记符。

- 参数 `condition`：条件码。
- 返回：形如 `"eq"` 的文本。
#### `Arm64Decoder::IsBlockTerminator`（方法）

```cpp
static bool IsBlockTerminator(const Arm64Instruction& instruction, UInt64 address)
```

判断一条指令是否是「控制流结束」（可用于基本块切分）。

- 参数 `instruction`：已解码的指令。
- 返回：是终结指令返回 true。
- 说明：这里的判据只包含**无条件**的终结：`ret`、`br`、以及指向非下一条的 无条件 `b`。条件分支、`bl`/`blr` 是**不**终结基本块的 —— 它们都还有一条「不跳」的后继。把条件分支当终结会让基本块切分 凭空少一半后继，后续的数据流分析随之全错。
## ASL/ReverseEngineering/BinaryPatternPerfKernels.h

#### `BinaryPatternPerfKernels`（类型）

```cpp
class BinaryPatternPerfKernels final {
```

二进制模式扫描与编码内核。

#### `BinaryPatternPerfKernels::BinaryPatternPerfKernels`（方法）

```cpp
BinaryPatternPerfKernels()
```

静态类，禁止实例化。

#### `BinaryPatternPerfKernels::BinaryPatternPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType BinaryPatternPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `BinaryPatternPerfKernels::BinaryPatternPerfKernelsEncodeHex`（方法）

```cpp
static void BinaryPatternPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `BinaryPatternPerfKernels::BinaryPatternPerfKernelsCountByte`（方法）

```cpp
static SizeType BinaryPatternPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/ReverseEngineering/BytePattern.h

#### `CompiledPattern`（类型）

```cpp
struct CompiledPattern final {
```

编译后的字节模式：用于快速重复扫描。

- 说明：编译后把「固定字节」与「掩码」拆成两张等长数组， 匹配时只比较 mask 非 0 的位置。这样连「哪几位要比较」的分支 都被提到循环外，扫描内层只有一个比较。
#### `CompiledPattern::Length`（字段）

```cpp
SizeType Length
```

模式长度（字节）。

#### `CompiledPattern::Values`（字段）

```cpp
Collections::List<Byte> Values
```

期望字节值；与 `Mask` 逐位相与后比较。

#### `CompiledPattern::Mask`（字段）

```cpp
Collections::List<Byte> Mask
```

掩码；0 表示该字节任意，0xFF 表示必须精确相等。

#### `CompiledPattern::AnchorIndex`（字段）

```cpp
SizeType AnchorIndex
```

第一个固定字节的位置；没有固定字节时等于 `Length`。

#### `CompiledPattern::AnchorValue`（字段）

```cpp
Byte AnchorValue
```

第一个固定字节的期望值。

#### `CompiledPattern::HasAnchor`（方法）

```cpp
bool HasAnchor() const noexcept
```

全部字节都可任意时仍要求长度匹配。

#### `PatternMatch`（类型）

```cpp
struct PatternMatch final {
```

一次匹配命中。

#### `PatternMatch::Offset`（字段）

```cpp
SizeType Offset
```

命中位置（相对于被扫描缓冲区的起始）。

#### `PatternMatch::PatternIndex`（字段）

```cpp
SizeType PatternIndex
```

命中的模式下标（多模式扫描时用于区分）。

#### `PatternParseResult`（类型）

```cpp
struct PatternParseResult final {
```

签名解析结果。

#### `PatternParseResult::Valid`（字段）

```cpp
bool Valid = false
```

是否解析成功。

#### `PatternParseResult::Pattern`（字段）

```cpp
CompiledPattern Pattern
```

解析出的编译模式。

#### `PatternParseResult::ErrorOffset`（字段）

```cpp
SizeType ErrorOffset = PatternNPos
```

出错时的字符位置（从 0 开始）；成功时为 `NPos`。

#### `PatternParseResult::Error`（字段）

```cpp
String Error
```

出错说明。

#### `BytePatternScanner`（类型）

```cpp
class BytePatternScanner final {
```

二进制字节签名扫描器。

- 说明：全部函数静态、无状态、可并发调用。不读文件、不抛异常。 支持三种签名写法，都表示同一个意思（0x48 0x8B 然后两个任意字节）： "48 8B ?? ??" 双问号（IDA / x64dbg 常用） "48 8B ? ?" 单问号 "488B????" 无分隔符的紧凑写法 十六进制大小写不限。
#### `BytePatternScanner::NPos`（字段）

```cpp
static constexpr SizeType NPos = PatternNPos
```

无效下标。

#### `BytePatternScanner::BytePatternScanner`（方法）

```cpp
BytePatternScanner()
```

禁止实例化。

#### `BytePatternScanner::TryParse`（方法）

```cpp
static bool TryParse(StringView signature, PatternParseResult& result)
```

把一个签名文本解析成可复用的编译模式。

- 参数 `signature`：签名文本，例如 `"48 8B 05 ?? ?? ?? ??"`。
- 参数 `result`：输出：解析结果与错误位置。
- 返回：解析成功返回 true。
- 说明：接受的字符集合只有：十六进制数字、空白、`?`、`*`。 其它字符会让解析在该处失败并报出偏移，而不是被静默跳过 —— 静默跳过会把 `"48 8B 0x05"`（把 `0x` 当成十六进制） 解析成一个**看起来正常**的模式，然后永远扫不到东西。 空签名被拒绝：长度为 0 的模式会在任意位置「匹配成功」， 让调用方拿到一片虚假的命中。
#### `BytePatternScanner::TryCompileMasked`（方法）

```cpp
static bool TryCompileMasked(const Collections::List<Byte>& values, const Collections::List<Byte>& mask, CompiledPattern& pattern)
```

直接用「值数组 + 掩码数组」构造编译模式。

- 参数 `values`：期望字节值。
- 参数 `mask`：等长掩码；`0xFF` 精确比较、`0x00` 任意。 中间值表示按位比较（例如 `0xF0` 只比较高 4 位）。
- 参数 `pattern`：输出：编译模式。
- 返回：长度一致且非空返回 true。
- 说明：这是给「半字节有效」这类精细模糊度留的入口。 掩码中间值必须被真正支持：把它当成布尔（非 0 即要求相等）会让 `0xF0` 掩码退化成 `0xFF`，从而漏掉所有低半字节不同的匹配。
#### `BytePatternScanner::FindFirst`（方法）

```cpp
static SizeType FindFirst(Collections::Span<const Byte> data, const CompiledPattern& pattern)
```

找到第一个与模式匹配的位置。

- 参数 `data`：被扫描的字节。
- 参数 `pattern`：已编译的模式。
- 返回：命中的偏移；未找到返回 `NPos`。
- 说明：按偏移升序返回第一个，等价于 `ScanAll(...)[0]`。
#### `BytePatternScanner::ScanAll`（方法）

```cpp
static bool ScanAll(Collections::Span<const Byte> data, const CompiledPattern& pattern, Collections::List<SizeType>& matches)
```

找到全部匹配位置（升序、允许重叠）。

- 参数 `data`：被扫描的字节。
- 参数 `pattern`：已编译的模式。
- 参数 `matches`：输出：全部命中偏移，升序。
- 返回：至少命中一次返回 true。
- 说明：**允许重叠**：模式 `"AA AA"` 在 `"AA AA AA"` 上返回 {0, 1} 而不是 {0}。重叠命中在逆向里常常是需要的 （例如找重复的指令前缀），因此不做去重；若调用方只想要互不重叠的 结果，自己在拿到列表后过滤即可。
#### `BytePatternScanner::ScanMultiple`（方法）

```cpp
static bool ScanMultiple(Collections::Span<const Byte> data, const Collections::List<CompiledPattern>& patterns, Collections::List<PatternMatch>& matches)
```

一次遍历同时匹配多个模式，结果按偏移升序。

- 参数 `data`：被扫描的字节。
- 参数 `patterns`：已编译的模式集合。
- 参数 `matches`：输出：命中列表，先按偏移升序、再按模式下标升序。
- 返回：至少命中一次返回 true。
- 说明：用「首固定字节」建 256 个桶。扫描到位置 `p` 时， 只看 `data[p]` 对应的桶 —— 桶里是「锚点恰好等于该字节」的模式。 没有固定字节的模式（全通配）单独放在一组，每个位置都要试。 这个索引只有在**有锚点**的模式上才有意义。若把所有模式都塞进 「每个位置都试」的慢路径，功能上没错，但多模式扫描就退化成 「每个位置 × 每个模式」，与逐个 `ScanAll` 没有区别 —— 那这个 API 就失去了存在理由。
#### `BytePatternScanner::MatchesAt`（方法）

```cpp
static bool MatchesAt(Collections::Span<const Byte> data, SizeType start, const CompiledPattern& pattern)
```

判定模式是否在指定位置匹配。

- 参数 `data`：被扫描的字节。
- 参数 `start`：候选起点（调用方保证 `start + Length` 不越界）。
- 参数 `pattern`：已编译的模式。
- 返回：匹配返回 true。
- 说明：逐字节按掩码比较：`(data & mask) == (value & mask)`。 注意右边也要与 mask 相与 —— 只对左边相与会让未定义位参与比较， 从而把「掩码允许差异」的字节判成不匹配。
## ASL/ReverseEngineering/CoffSymbols.h

#### `CoffSection`（类型）

```cpp
struct CoffSection final {
```

COFF 节头。

#### `CoffSection::Name`（字段）

```cpp
String Name
```

节名（已解出字符串表间接命名）。

#### `CoffSection::VirtualSize`（字段）

```cpp
UInt32 VirtualSize
```

虚拟大小。

#### `CoffSection::VirtualAddress`（字段）

```cpp
UInt32 VirtualAddress
```

虚拟地址。

#### `CoffSection::RawSize`（字段）

```cpp
UInt32 RawSize
```

原始数据大小。

#### `CoffSection::RawPointer`（字段）

```cpp
UInt32 RawPointer
```

原始数据偏移。

#### `CoffSection::Characteristics`（字段）

```cpp
UInt32 Characteristics
```

节属性。

#### `CoffSymbol`（类型）

```cpp
struct CoffSymbol final {
```

COFF 符号表项（辅助符号已跳过）。

#### `CoffSymbol::Name`（字段）

```cpp
String Name
```

符号名（已解出字符串表间接命名）。

#### `CoffSymbol::Value`（字段）

```cpp
UInt32 Value
```

值（节内偏移或地址）。

#### `CoffSymbol::SectionNumber`（字段）

```cpp
Int16 SectionNumber
```

所属节号；0 表示未定义，负数表示绝对/调试。

#### `CoffSymbol::Type`（字段）

```cpp
UInt16 Type
```

类型字段（原始值）。

#### `CoffSymbol::StorageClass`（字段）

```cpp
UInt8 StorageClass
```

存储类。

#### `CoffSymbol::AuxiliaryCount`（字段）

```cpp
UInt8 AuxiliaryCount
```

跟随的辅助符号个数（已跳过）。

#### `CoffObject`（类型）

```cpp
struct CoffObject final {
```

COFF 解析结果。

#### `CoffObject::Valid`（字段）

```cpp
bool Valid = false
```

是否解析成功。

#### `CoffObject::Machine`（字段）

```cpp
UInt16 Machine
```

机器类型。

#### `CoffObject::TimeDateStamp`（字段）

```cpp
UInt32 TimeDateStamp
```

时间戳。

#### `CoffObject::PointerToSymbolTable`（字段）

```cpp
UInt32 PointerToSymbolTable
```

符号表文件偏移。

#### `CoffObject::NumberOfSymbols`（字段）

```cpp
UInt32 NumberOfSymbols
```

符号表项数（含辅助符号）。

#### `CoffObject::Sections`（字段）

```cpp
Collections::List<CoffSection> Sections
```

节列表。

#### `CoffObject::Symbols`（字段）

```cpp
Collections::List<CoffSymbol> Symbols
```

符号列表。

#### `CoffObject::Error`（字段）

```cpp
String Error
```

错误说明（`Valid` 为 false 时有效）。

#### `CoffObject::MachineName`（方法）

```cpp
String MachineName() const
```

机器类型的可读名字。

- 返回：x86 / x64 / ARM / ARM64 / unknown。
#### `CoffFile`（类型）

```cpp
class CoffFile final {
```

COFF 解析器。

#### `CoffFile::CoffFile`（方法）

```cpp
CoffFile()
```

静态类，禁止实例化。

#### `CoffFile::Parse`（方法）

```cpp
static bool Parse(Collections::Span<const Byte> image, CoffObject& result)
```

解析一个 COFF 目标文件。

- 参数 `image`：完整文件内容。
- 参数 `result`：输出结果（失败时 `Valid` 为 false 且带 `Error`）。
- 返回：成功返回 true。
#### `CoffFile::MachineName`（方法）

```cpp
static String MachineName(UInt16 machine)
```

机器类型映射。

- 参数 `machine`：机器字段。
- 返回：可读名字。
#### `CoffFile::Read16`（方法）

```cpp
static UInt16 Read16(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 16 位小端；越界返回 0。

- 参数 `image`：文件内容。
- 参数 `offset`：偏移。
- 返回：读到的值。
#### `CoffFile::Read32`（方法）

```cpp
static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 32 位小端；越界返回 0。

- 参数 `image`：文件内容。
- 参数 `offset`：偏移。
- 返回：读到的值。
#### `MachineName`（方法）

```cpp
inline String CoffObject::MachineName() const
```

机器类型的可读名字（结果对象方法实现）。

- 返回：x86 / x64 / ARM / ARM64 / unknown。
## ASL/ReverseEngineering/DwarfLineTable.h

#### `DwarfLineFile`（类型）

```cpp
struct DwarfLineFile {
```

一个源文件条目。

#### `DwarfLineFile::Name`（字段）

```cpp
String Name
```

文件名。

#### `DwarfLineFile::DirectoryIndex`（字段）

```cpp
UInt32 DirectoryIndex
```

目录下标（1 起；0 表示编译目录）。

#### `DwarfLineFile::ModifiedTime`（字段）

```cpp
UInt32 ModifiedTime
```

修改时间（原样保留）。

#### `DwarfLineFile::Length`（字段）

```cpp
UInt32 Length
```

文件长度（原样保留）。

#### `DwarfLineRow`（类型）

```cpp
struct DwarfLineRow {
```

行号表中的一行。

#### `DwarfLineRow::Address`（字段）

```cpp
UInt64 Address
```

指令地址。

#### `DwarfLineRow::File`（字段）

```cpp
UInt32 File = 1
```

文件下标（1 起）。

#### `DwarfLineRow::Line`（字段）

```cpp
Int64 Line = 1
```

行号（可因 advance_line 出现负值，保留原始语义）。

#### `DwarfLineRow::Column`（字段）

```cpp
UInt32 Column
```

列号。

#### `DwarfLineRow::EndSequence`（字段）

```cpp
bool EndSequence = false
```

是否为序列结束行。

#### `DwarfLineRow::Statement`（字段）

```cpp
bool Statement = false
```

该行是否对应一条语句。

#### `DwarfLineProgram`（类型）

```cpp
struct DwarfLineProgram {
```

行号程序解析结果。

#### `DwarfLineProgram::Valid`（字段）

```cpp
bool Valid = false
```

是否解析成功。

#### `DwarfLineProgram::Version`（字段）

```cpp
UInt16 Version
```

版本。

#### `DwarfLineProgram::MinimumInstructionLength`（字段）

```cpp
UInt8 MinimumInstructionLength = 1
```

最小指令长度。

#### `DwarfLineProgram::MaximumOperationsPerInstruction`（字段）

```cpp
UInt8 MaximumOperationsPerInstruction = 1
```

每条指令的最大操作数（v4 起有效）。

#### `DwarfLineProgram::DefaultIsStatement`（字段）

```cpp
bool DefaultIsStatement = true
```

默认 is_stmt。

#### `DwarfLineProgram::LineBase`（字段）

```cpp
Int8 LineBase
```

行增量基数（有符号）。

#### `DwarfLineProgram::LineRange`（字段）

```cpp
UInt8 LineRange = 1
```

行增量范围。

#### `DwarfLineProgram::OpcodeBase`（字段）

```cpp
UInt8 OpcodeBase = 13
```

操作码基数。

#### `DwarfLineProgram::IncludeDirectories`（字段）

```cpp
Collections::List<String> IncludeDirectories
```

include_directories。

#### `DwarfLineProgram::Files`（字段）

```cpp
Collections::List<DwarfLineFile> Files
```

文件表。

#### `DwarfLineProgram::Rows`（字段）

```cpp
Collections::List<DwarfLineRow> Rows
```

行表。

#### `DwarfLineProgram::Error`（字段）

```cpp
String Error
```

错误说明。

#### `DwarfLineTable`（类型）

```cpp
class DwarfLineTable final {
```

.debug_line 行号程序解析器。

#### `DwarfLineTable::DwarfLineTable`（方法）

```cpp
DwarfLineTable()
```

静态类，禁止实例化。

#### `DwarfLineTable::Parse`（方法）

```cpp
static bool Parse(Collections::Span<const Byte> unit, DwarfLineProgram& result)
```

解析一个行号程序单元。

- 参数 `unit`：从单元长度字段开始的字节。
- 参数 `result`：输出结果；失败时 `Valid` 为 false。
- 返回：成功返回 true。
## ASL/ReverseEngineering/ElfSections.h

#### `ElfSectionType`（类型）

```cpp
enum class ElfSectionType : UInt32 {
```

ELF 节类型（常用子集）。

#### `Null`（枚举值）

```cpp
Null = 0,        ///< SHT_NULL
```

枚举值 `Null`。

#### `ProgBits`（枚举值）

```cpp
ProgBits = 1,    ///< SHT_PROGBITS（代码/数据）
```

枚举值 `ProgBits`。

#### `SymbolTable`（枚举值）

```cpp
SymbolTable = 2, ///< SHT_SYMTAB
```

枚举值 `SymbolTable`。

#### `StringTable`（枚举值）

```cpp
StringTable = 3, ///< SHT_STRTAB
```

枚举值 `StringTable`。

#### `Rela`（枚举值）

```cpp
Rela = 4,        ///< SHT_RELA（带显式加数）
```

枚举值 `Rela`。

#### `Hash`（枚举值）

```cpp
Hash = 5,        ///< SHT_HASH
```

枚举值 `Hash`。

#### `Dynamic`（枚举值）

```cpp
Dynamic = 6,     ///< SHT_DYNAMIC
```

枚举值 `Dynamic`。

#### `Note`（枚举值）

```cpp
Note = 7,        ///< SHT_NOTE
```

枚举值 `Note`。

#### `NoBits`（枚举值）

```cpp
NoBits = 8,      ///< SHT_NOBITS（.bss：文件里不占字节）
```

枚举值 `NoBits`。

#### `Rel`（枚举值）

```cpp
Rel = 9,         ///< SHT_REL（加数在目标处）
```

枚举值 `Rel`。

#### `DynamicSymbolTable`（枚举值）

```cpp
DynamicSymbolTable = 11, ///< SHT_DYNSYM
```

枚举值 `DynamicSymbolTable`。

#### `InitArray`（枚举值）

```cpp
InitArray = 14,  ///< SHT_INIT_ARRAY
```

枚举值 `InitArray`。

#### `FiniArray`（枚举值）

```cpp
FiniArray = 15,  ///< SHT_FINI_ARRAY
```

枚举值 `FiniArray`。

#### `Other`（枚举值）

```cpp
Other = 0xFFFFFFFFu, ///< 其它（未解码）
```

枚举值 `Other`。

#### `ElfSectionFlags`（类型）

```cpp
enum class ElfSectionFlags : UInt64 {
```

ELF 节标志位（`sh_flags`）。

#### `Write`（枚举值）

```cpp
Write = 0x1,      ///< SHF_WRITE
```

枚举值 `Write`。

#### `Alloc`（枚举值）

```cpp
Alloc = 0x2,      ///< SHF_ALLOC（占用内存映像）
```

枚举值 `Alloc`。

#### `Executable`（枚举值）

```cpp
Executable = 0x4, ///< SHF_EXECINSTR（可执行）
```

枚举值 `Executable`。

#### `Merge`（枚举值）

```cpp
Merge = 0x10,     ///< SHF_MERGE
```

枚举值 `Merge`。

#### `Strings`（枚举值）

```cpp
Strings = 0x20,   ///< SHF_STRINGS
```

枚举值 `Strings`。

#### `Tls`（枚举值）

```cpp
Tls = 0x400,      ///< SHF_TLS
```

枚举值 `Tls`。

#### `ElfSymbolBinding`（类型）

```cpp
enum class ElfSymbolBinding : UInt8 {
```

ELF 符号绑定类型。

#### `Local`（枚举值）

```cpp
Local = 0,  ///< STB_LOCAL
```

枚举值 `Local`。

#### `Global`（枚举值）

```cpp
Global = 1, ///< STB_GLOBAL
```

枚举值 `Global`。

#### `Weak`（枚举值）

```cpp
Weak = 2,   ///< STB_WEAK
```

枚举值 `Weak`。

#### `Other`（枚举值）

```cpp
Other = 0xFF
```

枚举值 `Other`。

#### `ElfSymbolType`（类型）

```cpp
enum class ElfSymbolType : UInt8 {
```

ELF 符号类型。

#### `NoType`（枚举值）

```cpp
NoType = 0,  ///< STT_NOTYPE
```

枚举值 `NoType`。

#### `Object`（枚举值）

```cpp
Object = 1,  ///< STT_OBJECT（数据）
```

枚举值 `Object`。

#### `Function`（枚举值）

```cpp
Function = 2,///< STT_FUNC（代码）
```

枚举值 `Function`。

#### `Section`（枚举值）

```cpp
Section = 3, ///< STT_SECTION
```

枚举值 `Section`。

#### `File`（枚举值）

```cpp
File = 4,    ///< STT_FILE
```

枚举值 `File`。

#### `Common`（枚举值）

```cpp
Common = 5,  ///< STT_COMMON
```

枚举值 `Common`。

#### `Tls`（枚举值）

```cpp
Tls = 6,     ///< STT_TLS
```

枚举值 `Tls`。

#### `Other`（枚举值）

```cpp
Other = 0xFF
```

枚举值 `Other`。

#### `ElfSection`（类型）

```cpp
struct ElfSection final {
```

一个 ELF 节。

#### `ElfSection::Name`（字段）

```cpp
String Name
```

节名（已从字符串表解出）。

#### `ElfSection::Type`（字段）

```cpp
ElfSectionType Type = ElfSectionType::Null
```

节类型（未识别的归入 `Other`）。

#### `ElfSection::RawType`（字段）

```cpp
UInt32 RawType
```

原始类型字段（保留给 `Other` 的情形）。

#### `ElfSection::Flags`（字段）

```cpp
UInt64 Flags
```

原始标志位。

#### `ElfSection::Address`（字段）

```cpp
UInt64 Address
```

加载后的虚拟地址。

#### `ElfSection::Offset`（字段）

```cpp
UInt64 Offset
```

文件内偏移（`SHT_NOBITS` 时无意义）。

#### `ElfSection::Size`（字段）

```cpp
UInt64 Size
```

大小（字节）。

#### `ElfSection::Link`（字段）

```cpp
UInt32 Link
```

链接目标（例如符号表指向其字符串表的节下标）。

#### `ElfSection::EntrySize`（字段）

```cpp
UInt64 EntrySize
```

实体项大小。

#### `ElfSection::HasFileData`（方法）

```cpp
bool HasFileData() const noexcept
```

该节在文件里是否真的有字节（`NOBITS` 为 false）。

#### `ElfSection::IsExecutable`（方法）

```cpp
bool IsExecutable() const noexcept
```

该节是否可执行。

#### `ElfSection::IsAllocated`（方法）

```cpp
bool IsAllocated() const noexcept
```

该节是否占用内存映像。

#### `ElfSection::IsWritable`（方法）

```cpp
bool IsWritable() const noexcept
```

该节是否可写。

#### `ElfSymbol`（类型）

```cpp
struct ElfSymbol final {
```

一个 ELF 符号。

#### `ElfSymbol::Name`（字段）

```cpp
String Name
```

符号名（已从字符串表解出）。

#### `ElfSymbol::Value`（字段）

```cpp
UInt64 Value
```

值（函数/对象的虚拟地址，或常量）。

#### `ElfSymbol::Size`（字段）

```cpp
UInt64 Size
```

大小。

#### `ElfSymbol::SectionIndex`（字段）

```cpp
UInt32 SectionIndex
```

所在节下标（`SHN_UNDEF` = 0 表示未定义）。

#### `ElfSymbol::Binding`（字段）

```cpp
ElfSymbolBinding Binding = ElfSymbolBinding::Local
```

绑定类型。

#### `ElfSymbol::Type`（字段）

```cpp
ElfSymbolType Type = ElfSymbolType::NoType
```

符号类型。

#### `ElfSymbol::Visibility`（字段）

```cpp
UInt8 Visibility
```

可见性（低 2 位）。

#### `ElfSymbol::IsUndefined`（方法）

```cpp
bool IsUndefined() const noexcept
```

是否为未定义符号（需要外部提供）。

#### `ElfSymbol::IsFunction`（方法）

```cpp
bool IsFunction() const noexcept
```

是否为函数。

#### `ElfSymbol::IsExported`（方法）

```cpp
bool IsExported() const noexcept
```

是否对外可见（全局或弱绑定）。

#### `ElfRelocation`（类型）

```cpp
struct ElfRelocation final {
```

一条 ELF 重定位。

#### `ElfRelocation::Offset`（字段）

```cpp
UInt64 Offset
```

重定位所在节的虚拟地址（`r_offset`）。

#### `ElfRelocation::SymbolIndex`（字段）

```cpp
UInt32 SymbolIndex
```

符号表下标（0 表示无符号）。

#### `ElfRelocation::Type`（字段）

```cpp
UInt32 Type
```

重定位类型（`r_type`，已从 info 里拆出）。

#### `ElfRelocation::Addend`（字段）

```cpp
Int64 Addend
```

加数（`RELA` 显式给出；`REL` 时为 0）。

#### `ElfRelocation::HasExplicitAddend`（字段）

```cpp
bool HasExplicitAddend = false
```

是否来自带显式加数的 `SHT_RELA`。

#### `ElfLayoutResult`（类型）

```cpp
struct ElfLayoutResult final {
```

ELF 布局解析结果。

#### `ElfLayoutResult::Valid`（字段）

```cpp
bool Valid = false
```

是否为合法的 ELF（小端、ELF32 或 ELF64）。

#### `ElfLayoutResult::Is64Bit`（字段）

```cpp
bool Is64Bit = false
```

是否 64 位（`ELFCLASS64`）。

#### `ElfLayoutResult::Machine`（字段）

```cpp
UInt16 Machine
```

目标机器码（`e_machine`，未解码的原始值）。

#### `ElfLayoutResult::FileType`（字段）

```cpp
UInt16 FileType
```

文件类型（`e_type`：1 = 可重定位, 2 = 可执行, 3 = 共享）。

#### `ElfLayoutResult::Entry`（字段）

```cpp
UInt64 Entry
```

入口点虚拟地址。

#### `ElfLayoutResult::Sections`（字段）

```cpp
Collections::List<ElfSection> Sections
```

节区列表（按节头表顺序，含下标 0 的空节）。

#### `ElfLayoutResult::Error`（字段）

```cpp
String Error
```

错误说明。

#### `ElfLayout`（类型）

```cpp
class ElfLayout final {
```

以只读视图方式解析 ELF 文件结构。

- 说明：只支持**小端** ELF32 / ELF64。大端文件在 `Parse` 阶段即被拒绝。 不分配整个文件的副本，全部数据来自调用方提供的 `Span`。
#### `ElfLayout::ElfLayout`（方法）

```cpp
ElfLayout()
```

禁止实例化。

#### `ElfLayout::Read16`（方法）

```cpp
static UInt16 Read16(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 16 位小端；越界返回 0。

- 参数 `image`：完整文件映像。
- 参数 `offset`：文件偏移。
- 返回：读到的值，或 0。
#### `ElfLayout::Read32`（方法）

```cpp
static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 32 位小端；越界返回 0。

- 参数 `image`：完整文件映像。
- 参数 `offset`：文件偏移。
- 返回：读到的值，或 0。
#### `ElfLayout::Read64`（方法）

```cpp
static UInt64 Read64(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 64 位小端；越界返回 0。

- 参数 `image`：完整文件映像。
- 参数 `offset`：文件偏移。
- 返回：读到的值，或 0。
#### `ElfLayout::Parse`（方法）

```cpp
static bool Parse(Collections::Span<const Byte> image, ElfLayoutResult& result)
```

解析 ELF 头与节头表。

- 参数 `image`：完整文件映像。
- 参数 `result`：输出：布局信息。
- 返回：合法 ELF 返回 true。
- 说明：校验链：魔数 `0x7F 'E' 'L' 'F'` → `EI_CLASS` 是 1 或 2 → `EI_DATA` 是 1（小端）→ `e_shoff` 非 0 → 节头表落在文件内 → 节名字符串表可用。 支持 ELF 扩展编号：`e_shnum == 0` 时真实节数取自 `section[0].sh_size`，`e_shstrndx == SHN_XINDEX`（0xFFFF）时 真实节名表下标取自 `section[0].sh_link`。 节头表步长取自 `e_shentsize`（大于自然大小时按它走）。 **不做**的校验：`e_version`、`e_flags`、节头 `sh_addralign`。 这些字段在真实样本里常年不规范（尤其固件与手写链接脚本产物）， 用它们做门禁会把正常文件判死，而它们对「读节区」毫无影响。
#### `ElfLayout::ReadSymbols`（方法）

```cpp
static bool ReadSymbols(Collections::Span<const Byte> image, const ElfLayoutResult& layout, Collections::List<ElfSymbol>& symbols)
```

解析符号表（优先 `SHT_SYMTAB`，退回 `SHT_DYNSYM`）。

- 参数 `image`：完整文件映像。
- 参数 `layout`：已解析的布局。
- 参数 `symbols`：输出：符号列表（含索引 0 的空符号）。
- 返回：找到符号表且解析成功返回 true。
- 说明：字段布局随 32/64 位变化，**且顺序不同**： Elf64_Sym：name(4) info(1) other(1) shndx(2) value(8) size(8)，共 24 字节 Elf32_Sym：name(4) value(4) size(4) info(1) other(1) shndx(2)，共 16 字节 用同一个结构体读两种文件会把 `size` 与 `info` 对调， 于是「局部函数」被读成「全局对象」。这里按类分支，各自算偏移。
#### `ElfLayout::ReadRelocations`（方法）

```cpp
static bool ReadRelocations(Collections::Span<const Byte> image, const ElfLayoutResult& layout, Collections::List<ElfRelocation>& relocations)
```

解析全部重定位节（`SHT_RELA` 与 `SHT_REL`）。

- 参数 `image`：完整文件映像。
- 参数 `layout`：已解析的布局。
- 参数 `relocations`：输出：重定位列表（按节顺序、节内升序）。
- 返回：至少解析出一个重定位节返回 true。
- 说明：64 位与 32 位的 `r_info` **打包方式不同**： Elf64_Rela：offset(8) info(8) addend(8)；符号下标 = info >> 32，类型 = info & 0xFFFFFFFF Elf32_Rel：offset(4) info(4)；符号下标 = info >> 8，类型 = info & 0xFF 把 32 位的拆法用到 64 位上会让符号下标变成 0，于是每条重定位 都「指向第一个符号」，看起来像解析成功。
#### `ElfLayout::FindSection`（方法）

```cpp
static SizeType FindSection(const ElfLayoutResult& layout, const String& name)
```

按名字查节下标。

- 参数 `layout`：已解析的布局。
- 参数 `name`：节名。
- 返回：节下标，或 `NPos`。
#### `ElfLayout::FirstExecutableSection`（方法）

```cpp
static SizeType FirstExecutableSection(const ElfLayoutResult& layout)
```

找第一个可执行的已分配节（代码节）。

- 参数 `layout`：已解析的布局。
- 返回：节下标，或 `NPos`。
- 说明：判据是「SHF_EXECINSTR 且 SHF_ALLOC」。只看 EXECINSTR 会命中 某些链接脚本里的元数据节；只看 ALLOC 会命中 .data。
#### `ElfLayout::CollectExports`（方法）

```cpp
static bool CollectExports(const Collections::List<ElfSymbol>& symbols, Collections::List<ElfSymbol>& exports)
```

列出全部导出（全局或弱绑定、已定义、非文件符号）。

- 参数 `symbols`：已解析的符号表。
- 参数 `exports`：输出：导出符号。
- 返回：有导出返回 true。
- 说明：排除条件必须写全： `IsUndefined()`（`shndx == 0`）表示需要外部提供，不是导出； `STT_FILE` 只是源文件名，不是代码或数据； `STT_SECTION` 是节占位符，通常没有名字。 漏掉任何一条都会让导出列表里混进「未定义的 printf」这类项。
## ASL/ReverseEngineering/MachOSections.h

#### `MachOFileType`（类型）

```cpp
enum class MachOFileType : UInt32 {
```

Mach-O 文件类型（filetype 字段的常见值）。

#### `Object`（枚举值）

```cpp
Object = 1
```

可重定位目标文件（.o）。

#### `Executable`（枚举值）

```cpp
Executable = 2
```

可执行文件。

#### `FixedVm`（枚举值）

```cpp
FixedVm = 3
```

固定 VM 共享库（旧式）。

#### `Core`（枚举值）

```cpp
Core = 4
```

核心转储。

#### `Dylib`（枚举值）

```cpp
Dylib = 6
```

动态库（.dylib）。

#### `Dylinker`（枚举值）

```cpp
Dylinker = 7
```

动态链接器。

#### `Bundle`（枚举值）

```cpp
Bundle = 8
```

Bundle（插件）。

#### `MachOCpuType`（类型）

```cpp
enum class MachOCpuType : UInt32 {
```

Mach-O CPU 类型（cputype 字段；64 位变体带 0x01000000 位）。

#### `X86`（枚举值）

```cpp
X86 = 7
```

i386。

#### `X86_64`（枚举值）

```cpp
X86_64 = 7u | 0x01000000u
```

x86_64。

#### `Arm`（枚举值）

```cpp
Arm = 12
```

ARM。

#### `Arm64`（枚举值）

```cpp
Arm64 = 12u | 0x01000000u
```

ARM64。

#### `PowerPc`（枚举值）

```cpp
PowerPc = 18
```

PowerPC（历史）。

#### `MachOLoadCommand`（类型）

```cpp
enum class MachOLoadCommand : UInt32 {
```

本类识别并展开的加载命令（其余按 cmdsize 跳过）。

#### `Segment`（枚举值）

```cpp
Segment = 0x1
```

LC_SEGMENT（32 位段）。

#### `Symtab`（枚举值）

```cpp
Symtab = 0x2
```

LC_SYMTAB（符号表）。

#### `Segment64`（枚举值）

```cpp
Segment64 = 0x19
```

LC_SEGMENT_64（64 位段）。

#### `Uuid`（枚举值）

```cpp
Uuid = 0x1B
```

LC_UUID（构建 UUID，仅计数跳过）。

#### `MachOSection`（类型）

```cpp
struct MachOSection final {
```

一条 Mach-O 节（LC_SEGMENT(_64) 的子结构）。

#### `MachOSection::Name`（字段）

```cpp
String Name
```

节名（sectname，最多 16 字节，已去尾部 NUL）。

#### `MachOSection::SegmentName`（字段）

```cpp
String SegmentName
```

所属段名（segname，最多 16 字节）。

#### `MachOSection::Address`（字段）

```cpp
UInt64 Address
```

加载后的虚拟地址。

#### `MachOSection::Size`（字段）

```cpp
UInt64 Size
```

大小（字节）。

#### `MachOSection::Offset`（字段）

```cpp
UInt32 Offset
```

文件内偏移。

#### `MachOSection::Flags`（字段）

```cpp
UInt32 Flags
```

节 flags（S_ATTR_* 原样保留）。

#### `MachOSection::Alignment`（字段）

```cpp
UInt32 Alignment
```

对齐（2 的幂）。

#### `MachOSection::HasFileData`（方法）

```cpp
bool HasFileData() const noexcept
```

该节是否占用文件字节（offset+size 有意义）。

#### `MachOSection::IsExecutable`（方法）

```cpp
bool IsExecutable() const noexcept
```

是否可执行节（S_ATTR_PURE_INSTRUCTIONS / SOME_INSTRUCTIONS）。

#### `MachOSegment`（类型）

```cpp
struct MachOSegment final {
```

一个 Mach-O 段（LC_SEGMENT / LC_SEGMENT_64）。

#### `MachOSegment::Name`（字段）

```cpp
String Name
```

段名（segname，最多 16 字节，已去尾部 NUL）。

#### `MachOSegment::VmAddress`（字段）

```cpp
UInt64 VmAddress
```

加载后的虚拟地址。

#### `MachOSegment::VmSize`（字段）

```cpp
UInt64 VmSize
```

虚拟大小。

#### `MachOSegment::FileOffset`（字段）

```cpp
UInt64 FileOffset
```

文件内偏移。

#### `MachOSegment::FileSize`（字段）

```cpp
UInt64 FileSize
```

文件内大小。

#### `MachOSegment::SectionCount`（字段）

```cpp
UInt32 SectionCount
```

段内节数。

#### `MachOSegment::Flags`（字段）

```cpp
UInt32 Flags
```

段 flags。

#### `MachOSymbol`（类型）

```cpp
struct MachOSymbol final {
```

一个 Mach-O 符号（LC_SYMTAB 的 nlist 条目）。

#### `MachOSymbol::Name`（字段）

```cpp
String Name
```

符号名（已从字符串表解出）。

#### `MachOSymbol::Value`（字段）

```cpp
UInt64 Value
```

值（函数/对象的虚拟地址）。

#### `MachOSymbol::RawType`（字段）

```cpp
UInt8 RawType
```

n_type 原始字节（N_EXT=0x01 / N_TYPE=0x0E，N_SECT=0x0E）。

#### `MachOSymbol::SectionIndex`（字段）

```cpp
UInt8 SectionIndex
```

所在节下标（1 起；0 = 无节，如未定义符号）。

#### `MachOSymbol::RawDesc`（字段）

```cpp
UInt16 RawDesc
```

n_desc 原始 16 位。

#### `MachOSymbol::IsExternal`（方法）

```cpp
bool IsExternal() const noexcept
```

是否外部符号（N_EXT = 0x01 置位）。

#### `MachOSymbol::IsDefined`（方法）

```cpp
bool IsDefined() const noexcept
```

是否有定义（N_TYPE == N_SECT 且节下标非 0）。

#### `MachOSymbol::IsUndefined`（方法）

```cpp
bool IsUndefined() const noexcept
```

是否未定义（需要外部提供；N_TYPE == N_UNDF）。

#### `MachOLayoutResult`（类型）

```cpp
struct MachOLayoutResult final {
```

Mach-O 布局解析结果。

#### `MachOLayoutResult::Valid`（字段）

```cpp
bool Valid = false
```

是否为合法的小端 Mach-O32 / Mach-O64。

#### `MachOLayoutResult::Is64Bit`（字段）

```cpp
bool Is64Bit = false
```

是否 64 位（魔数 0xFEEDFACF）。

#### `MachOLayoutResult::CpuType`（字段）

```cpp
UInt32 CpuType
```

CPU 类型（cputype 原始值）。

#### `MachOLayoutResult::FileType`（字段）

```cpp
UInt32 FileType
```

文件类型（filetype 原始值）。

#### `MachOLayoutResult::Flags`（字段）

```cpp
UInt32 Flags
```

头 flags（MH_ 位组合原样保留）。

#### `MachOLayoutResult::LoadCommandCount`（字段）

```cpp
UInt32 LoadCommandCount
```

实际遍历到的加载命令条数（含被跳过的未知命令）。

#### `MachOLayoutResult::Segments`（字段）

```cpp
Collections::List<MachOSegment> Segments
```

段列表（按加载命令顺序）。

#### `MachOLayoutResult::Sections`（字段）

```cpp
Collections::List<MachOSection> Sections
```

节列表（按加载命令顺序，跨段展平）。

#### `MachOLayoutResult::Symbols`（字段）

```cpp
Collections::List<MachOSymbol> Symbols
```

符号列表（存在 LC_SYMTAB 时按符号表顺序）。

#### `MachOLayoutResult::Error`（字段）

```cpp
String Error
```

错误说明（Valid=false 时非空）。

#### `MachOLayout`（类型）

```cpp
class MachOLayout final {
```

以只读视图方式解析 Mach-O 文件结构。

- 说明：只支持**小端** Mach-O32 / Mach-O64（魔数 0xFEEDFACE / 0xFEEDFACF， 即常见 macOS 产物的前四字节 CE FA ED FE / CF FA ED FE）。 不分配整个文件的副本，全部数据来自调用方提供的 `Span`。
#### `MachOLayout::MachOLayout`（方法）

```cpp
MachOLayout()
```

禁止实例化。

#### `MachOLayout::Read16`（方法）

```cpp
static UInt16 Read16(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 16 位小端；越界返回 0。

#### `MachOLayout::Read32`（方法）

```cpp
static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 32 位小端；越界返回 0。

#### `MachOLayout::Read64`（方法）

```cpp
static UInt64 Read64(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 64 位小端；越界返回 0。

#### `MachOLayout::Parse`（方法）

```cpp
static bool Parse(Collections::Span<const Byte> image, MachOLayoutResult& result)
```

解析 Mach-O 头、加载命令、段/节与符号表。

- 参数 `image`：完整文件映像。
- 参数 `result`：解析结果；失败时 Valid=false 且 Error 说明原因。
- 返回：解析成功返回 true（与 result.Valid 一致）。
- 说明：任何结构性异常（魔数不对、cmdsize 过小、命令区越界、符号/字符串 表越界）都以 false + Error 结束，绝不越界读、绝不把部分结果交给 调用方。未知加载命令按 cmdsize 跳过并计入 LoadCommandCount。
#### `MachOLayout::FindSection`（方法）

```cpp
static SizeType FindSection(const MachOLayoutResult& result, const StringView& name)
```

按名字查节（大小写敏感，Mach-O 节名本就区分）。

- 参数 `result`：已解析的结果。
- 参数 `name`：节名（如 "__text"）。
- 返回：下标或 NPos。
#### `MachOLayout::FindSegment`（方法）

```cpp
static SizeType FindSegment(const MachOLayoutResult& result, const StringView& name)
```

按名字查段。

- 参数 `result`：已解析的结果。
- 参数 `name`：段名（如 "__TEXT"）。
- 返回：下标或 NPos。
#### `MachOLayout::FirstExecutableSection`（方法）

```cpp
static SizeType FirstExecutableSection(const MachOLayoutResult& result)
```

取第一个可执行节的下标；没有返回 NPos。

- 参数 `result`：已解析的结果。
- 返回：下标或 NPos。
## ASL/ReverseEngineering/PeSections.h

#### `PeSection`（类型）

```cpp
struct PeSection final {
```

PE 节的布局信息（文件视角 + 内存视角）。

#### `PeSection::Name`（字段）

```cpp
String Name
```

节名（最多 8 字节，已补 0）。

#### `PeSection::VirtualAddress`（字段）

```cpp
UInt32 VirtualAddress
```

加载后的虚拟地址（RVA）。

#### `PeSection::VirtualSize`（字段）

```cpp
UInt32 VirtualSize
```

加载后的大小；可能大于 `RawSize`。

#### `PeSection::RawSize`（字段）

```cpp
UInt32 RawSize
```

文件中实际存在的字节数。

#### `PeSection::RawOffset`（字段）

```cpp
UInt32 RawOffset
```

文件内的起始偏移。

#### `PeSection::Characteristics`（字段）

```cpp
UInt32 Characteristics
```

节属性标志（未解码，原样保留）。

#### `PeSection::EffectiveSize`（方法）

```cpp
UInt32 EffectiveSize() const noexcept
```

该节在文件中可安全读取的字节数。

- 说明：取 `min(RawSize, VirtualSize)` 之外还要与文件长度取小 —— 但文件长度检查在 `PeLayout` 的读取函数里统一做， 这里只表达「节声称有多少字节」。 注意必须取两者较小者：`RawSize` 是按 `FileAlignment` 对齐过的， 常常大于真实内容；而 `VirtualSize` 是我们真正关心的有效长度。
#### `PeSection::ContainsRva`（方法）

```cpp
bool ContainsRva(UInt32 rva) const noexcept
```

RVA 是否落在该节（按虚拟地址与虚拟大小判断）。

- 参数 `rva`：待判断的相对虚拟地址。
- 返回：落在范围内返回 true。
#### `PeSection::IsExecutable`（方法）

```cpp
bool IsExecutable() const noexcept
```

该节是否可执行（`IMAGE_SCN_MEM_EXECUTE`）。

- 返回：可执行返回 true。
- 说明：用于定位代码节，是后续反汇编的入口筛选条件。
#### `PeSection::IsWritable`（方法）

```cpp
bool IsWritable() const noexcept
```

该节是否可写（`IMAGE_SCN_MEM_WRITE`）。

- 返回：可写返回 true。
#### `PeImport`（类型）

```cpp
struct PeImport final {
```

一个导入符号（按名称或按序号）。

#### `PeImport::Module`（字段）

```cpp
String Module
```

所属 DLL 名。

#### `PeImport::Name`（字段）

```cpp
String Name
```

函数名；按序号导入时为空。

#### `PeImport::Ordinal`（字段）

```cpp
UInt16 Ordinal
```

序号；按名称导入时为 0 且 `ByName` 为 true。

#### `PeImport::ByName`（字段）

```cpp
bool ByName = false
```

是否按名称导入。

#### `PeImport::IatRva`（字段）

```cpp
UInt32 IatRva
```

该导入项的 IAT 槽位 RVA（可用于定位调用点）。

#### `PeExport`（类型）

```cpp
struct PeExport final {
```

一个导出符号。

#### `PeExport::Name`（字段）

```cpp
String Name
```

导出名；无名导出为空。

#### `PeExport::Ordinal`（字段）

```cpp
UInt32 Ordinal
```

序号。

#### `PeExport::Rva`（字段）

```cpp
UInt32 Rva
```

符号 RVA。

#### `PeExport::Forwarded`（字段）

```cpp
bool Forwarded = false
```

是否转发到别的 DLL（转发时 `Forwarder` 非空）。

#### `PeExport::Forwarder`（字段）

```cpp
String Forwarder
```

转发目标（形如 `"KERNEL32.Sleep"`）。

#### `PeLayoutResult`（类型）

```cpp
struct PeLayoutResult final {
```

PE 布局解析结果。

#### `PeLayoutResult::Valid`（字段）

```cpp
bool Valid = false
```

是否为合法的 PE32 / PE32+ 映像。

#### `PeLayoutResult::Is64Bit`（字段）

```cpp
bool Is64Bit = false
```

是否 PE32+（64 位）。

#### `PeLayoutResult::ImageBase`（字段）

```cpp
UInt64 ImageBase
```

首选加载基址。

#### `PeLayoutResult::Sections`（字段）

```cpp
Collections::List<PeSection> Sections
```

节区列表（按节表顺序）。

#### `PeLayoutResult::Error`（字段）

```cpp
String Error
```

错误说明（`Valid` 为 false 时有效）。

#### `PeLayout`（类型）

```cpp
class PeLayout final {
```

以「只读视图」方式解析 PE 文件的结构。

- 说明：不分配额外缓冲区、不修改输入、不抛异常。全部数据来自调用方 提供的 `Span`，因此生命周期由调用方保证。 只支持 **PE32 / PE32+**（Windows 可执行与 DLL）。ELF / Mach-O 不在本模块范围内 —— 若要支持，应当新增独立的布局类型， 而不是在这个类里加分支：两种格式的节语义相差太大， 合并后每个函数都要先判断格式，反而更容易出错。
#### `PeLayout::PeLayout`（方法）

```cpp
PeLayout()
```

禁止实例化。

#### `PeLayout::Read16`（方法）

```cpp
static UInt16 Read16(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 16 位小端；越界返回 0。

- 参数 `image`：完整的文件映像。
- 参数 `offset`：文件偏移。
- 返回：读到的值，或 0。
#### `PeLayout::Read32`（方法）

```cpp
static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 32 位小端；越界返回 0。

- 参数 `image`：完整的文件映像。
- 参数 `offset`：文件偏移。
- 返回：读到的值，或 0。
#### `PeLayout::Read64`（方法）

```cpp
static UInt64 Read64(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 64 位小端；越界返回 0。

- 参数 `image`：完整的文件映像。
- 参数 `offset`：文件偏移。
- 返回：读到的值，或 0。
#### `PeLayout::Parse`（方法）

```cpp
static bool Parse(Collections::Span<const Byte> image, PeLayoutResult& result)
```

解析 DOS 头 / NT 头 / 节表。

- 参数 `image`：完整的文件映像。
- 参数 `result`：输出：布局信息。
- 返回：是合法 PE 返回 true。
- 说明：校验链条（任一步失败即返回 false 并写 `Error`）： DOS 头 `"MZ"`，且 `e_lfanew` 指向合法范围； NT 签名 `"PE\0\0"`； 可选头魔数必须是 `0x10B`（PE32）或 `0x20B`（PE32+）； 节表本身必须完整落在映像内。 **不校验** `SizeOfImage`、`CheckSum` 之类装饰性字段： 加壳/重构样本里这些常年是错的，用它们做门禁会把正常样本判死。
#### `PeLayout::RvaToOffset`（方法）

```cpp
static bool RvaToOffset(Collections::Span<const Byte> image, const PeLayoutResult& layout, UInt32 rva, UInt32& offset, UInt32& available)
```

把 RVA 转成文件偏移，同时给出该处可读的字节数。

- 参数 `image`：完整的文件映像。
- 参数 `layout`：已解析的布局。
- 参数 `rva`：相对虚拟地址。
- 参数 `offset`：输出：文件偏移。
- 参数 `available`：输出：从该偏移起在文件内实际可读的字节数。
- 返回：转换成功返回 true。
- 说明：**必须同时返回可用长度**。只返回偏移的话，调用方会按 `VirtualSize` 去读，而文件里可能只有 `RawSize` 字节 —— 这就是 `.bss` 段越界读的来源。 头部的 RVA（小于第一个节的 `VirtualAddress`）按「文件偏移 = RVA」 处理：这是 PE 的约定，头部不参与对齐。
#### `PeLayout::ReadImports`（方法）

```cpp
static bool ReadImports(Collections::Span<const Byte> image, const PeLayoutResult& layout, Collections::List<PeImport>& imports)
```

解析导入表。

- 参数 `image`：完整的文件映像。
- 参数 `layout`：已解析的布局。
- 参数 `imports`：输出：导入符号列表（按 DLL、按 thunk 顺序）。
- 返回：导出表存在且解析成功返回 true。
- 说明：遍历顺序：导入描述符数组（以 20 个 0 字节结束）→ 每个 DLL 的 `OriginalFirstThunk`（名称表）/ `FirstThunk`（IAT 表）→ 每个 thunk。 三个细节必须处理对： 优先用 `OriginalFirstThunk`（名称表）；它为 0 时退回 `FirstThunk`。绑定过的样本里两者不同，用错会读到改写过 的地址而不是名称 RVA。 thunk 最高位为 1 → 按序号导入；否则低 31 位是 `IMAGE_IMPORT_BY_NAME` 的 RVA，前两字节是 Hint， 名字从第 3 字节开始。 IAT 槽位的 RVA 要用描述符里的 `FirstThunk` 加下标算， 不能用名称表地址 —— 两者在同一 DLL 里常常相差很远。
#### `PeLayout::ReadExports`（方法）

```cpp
static bool ReadExports(Collections::Span<const Byte> image, const PeLayoutResult& layout, Collections::List<PeExport>& exports)
```

解析导出表（仅按名称导出的一览）。

- 参数 `image`：完整的文件映像。
- 参数 `layout`：已解析的布局。
- 参数 `exports`：输出：导出符号列表（按名称表顺序）。
- 返回：导出表存在且解析成功返回 true。
- 说明：只用 **名称表**（`AddressOfNames` + `AddressOfNameOrdinals`）。 序号导出的符号（有 RVA 但没有名字）不在结果里 —— 这是有意的： 反向工程里按序号引用的情况极少，而把它们混进 name→rva 映射 会让「按名字找函数」的调用方拿到空名字项。 若确实需要完整导出表，应当另加一个只返回 RVA 的入口。 「转发」判定：`SymbolRva` 落在导出目录自身范围内时， 它其实是一个指向 `"DLL.Func"` 字符串的 RVA，而不是代码地址。 漏掉这一步会把转发字符串当代码去反汇编。
#### `PeLayout::TryFindExport`（方法）

```cpp
static bool TryFindExport(const Collections::List<PeExport>& exports, const String& name, UInt32& rva)
```

按名称查找导出符号的 RVA。

- 参数 `exports`：已解析的导出列表。
- 参数 `name`：符号名（区分大小写，与 PE 导出表一致）。
- 参数 `rva`：输出：符号 RVA。
- 返回：找到返回 true。
- 说明：只在已解析的列表里查，不重新解析映像。
#### `PeLayout::FirstExecutableSection`（方法）

```cpp
static SizeType FirstExecutableSection(const PeLayoutResult& layout)
```

找到第一个可执行节。

- 参数 `layout`：已解析的布局。
- 返回：节下标；没有可执行节返回 `NPos`。
- 说明：反汇编的入口筛选：只扫代码节，避免把数据当指令。
## ASL/ReverseEngineering/StringExtractor.h

#### `StringExtractOptions`（类型）

```cpp
struct StringExtractOptions {
```

字符串提取选项。

#### `StringExtractOptions::MinimumLength`（字段）

```cpp
SizeType MinimumLength = 4
```

最短字符数（小于该长度的连续可打印段会被丢弃）。

#### `StringExtractOptions::Ascii`（字段）

```cpp
bool Ascii = true
```

是否扫描单字节 ASCII 串。

#### `StringExtractOptions::Utf16Le`（字段）

```cpp
bool Utf16Le = false
```

是否扫描 UTF-16LE 宽串。

#### `StringExtractOptions::TrimSpace`（字段）

```cpp
bool TrimSpace = false
```

是否裁掉首尾空格。

#### `ExtractedString`（类型）

```cpp
struct ExtractedString {
```

一个被提取到的字符串。

#### `ExtractedString::Offset`（字段）

```cpp
SizeType Offset
```

在输入缓冲区中的字节偏移。

#### `ExtractedString::Text`（字段）

```cpp
String Text
```

文本内容。

#### `ExtractedString::Wide`（字段）

```cpp
bool Wide = false
```

是否为 UTF-16LE 宽串。

#### `ExtractedString::ByteLength`（字段）

```cpp
SizeType ByteLength
```

占用的原始字节数（宽串为字符数 × 2）。

#### `StringExtractor`（类型）

```cpp
class StringExtractor final {
```

二进制字符串提取器。

#### `StringExtractor::StringExtractor`（方法）

```cpp
StringExtractor()
```

静态类，禁止实例化。

#### `StringExtractor::Extract`（方法）

```cpp
static void Extract(Collections::Span<const Byte> data, const StringExtractOptions& options, Collections::List<ExtractedString>& results)
```

按选项提取字符串。

- 参数 `data`：输入字节。
- 参数 `options`：提取选项。
- 参数 `results`：输出列表（会先清空）。
#### `StringExtractor::Extract`（方法）

```cpp
static Collections::List<ExtractedString> Extract( Collections::Span<const Byte> data, const StringExtractOptions& options = StringExtractOptions())
```

按选项提取字符串并返回列表。

- 参数 `data`：输入字节。
- 参数 `options`：提取选项。
- 返回：按偏移升序的字符串列表。
#### `StringExtractor::IsPrintable`（方法）

```cpp
static bool IsPrintable(Byte value) noexcept
```

是否是可打印 ASCII 字符。

- 参数 `value`：字节值。
- 返回：可打印返回 true。