# ASL API 参考 · Emulation

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 35 |
| 类型 / 别名 | 102 |
| 方法 / 函数 | 448 |
| 字段 | 290 |
| 枚举值 | 229 |
| 符号总数 | 1069 |
| 已文档化 | 1069 |

## 头文件

- `ASL/Emulation/Chip8.h`
- `ASL/Emulation/Chip8Disassembler.h`
- `ASL/Emulation/DecodePerfKernels.h`
- `ASL/Emulation/Emulation.h`
- `ASL/Emulation/ProcessScheduler.h`
- `ASL/Emulation/Cisc/Eflags.h`
- `ASL/Emulation/Cisc/MicrocodeRom.h`
- `ASL/Emulation/Cisc/Scoreboard.h`
- `ASL/Emulation/Cisc/X86Decoder.h`
- `ASL/Emulation/Risc/DependencyScheduler.h`
- `ASL/Emulation/Risc/MipsDecoder.h`
- `ASL/Emulation/Risc/RvcDecoder.h`
- `ASL/Emulation/Risc/ThumbDecoder.h`
- `ASL/Emulation/RiscV/Rv32Assembler.h`
- `ASL/Emulation/RiscV/Rv32CodeBuilder.h`
- `ASL/Emulation/RiscV/Rv32ControlFlow.h`
- `ASL/Emulation/RiscV/Rv32Cpu.h`
- `ASL/Emulation/RiscV/Rv32Debugger.h`
- `ASL/Emulation/RiscV/Rv32Disassembler.h`
- `ASL/Emulation/RiscV/Rv32Dominance.h`
- `ASL/Emulation/RiscV/Rv32ElfLoader.h`
- `ASL/Emulation/RiscV/Rv32ElfWriter.h`
- `ASL/Emulation/RiscV/Rv32Encoder.h`
- `ASL/Emulation/RiscV/Rv32ExprCompiler.h`
- `ASL/Emulation/RiscV/Rv32Host.h`
- `ASL/Emulation/RiscV/Rv32Linker.h`
- `ASL/Emulation/RiscV/Rv32Memory.h`
- `ASL/Emulation/RiscV/Rv32MiniCompiler.h`
- `ASL/Emulation/RiscV/Rv32PeepholeOptimizer.h`
- `ASL/Emulation/Wasm/Leb128.h`
- `ASL/Emulation/Wasm/WasmInterpreter.h`
- `ASL/Emulation/Wasm/WasmModule.h`
- `ASL/Emulation/Wasm/WasmMvpInterpreter.h`
- `ASL/Emulation/Wasm/WasmSectionParser.h`
- `ASL/Emulation/Wasm/WasmValidator.h`

## ASL/Emulation/Chip8.h

#### `Chip8`（类型）

```cpp
class Chip8 final {
```

CHIP-8 解释器。

#### `Chip8::MemorySize`（字段）

```cpp
static constexpr SizeType MemorySize = 4096
```

内存大小（字节）。

#### `Chip8::DisplayWidth`（字段）

```cpp
static constexpr UInt32 DisplayWidth = 64
```

显示宽度（像素）。

#### `Chip8::DisplayHeight`（字段）

```cpp
static constexpr UInt32 DisplayHeight = 32
```

显示高度（像素）。

#### `Chip8::RegisterCount`（字段）

```cpp
static constexpr UInt32 RegisterCount = 16
```

寄存器数量。

#### `Chip8::StackDepth`（字段）

```cpp
static constexpr UInt32 StackDepth = 16
```

栈深度。

#### `Chip8::ProgramStart`（字段）

```cpp
static constexpr UInt16 ProgramStart = 0x200
```

默认程序加载地址。

#### `Chip8::FontAddress`（字段）

```cpp
static constexpr UInt16 FontAddress = 0x50
```

字体集地址。

#### `Chip8::Chip8`（方法）

```cpp
Chip8() noexcept
```

构造并复位机器。

#### `Chip8::Reset`（方法）

```cpp
void Reset() noexcept
```

复位：清内存、装字体、清寄存器与显示。

#### `Chip8::LoadProgram`（方法）

```cpp
bool LoadProgram(const UInt8* data, SizeType size, UInt16 address = ProgramStart) noexcept
```

加载程序。

- 参数 `data`：程序字节。
- 参数 `size`：字节数，必须大于零。
- 参数 `address`：加载地址，默认 0x200。
- 返回：地址与长度均落在内存内时返回 true。
#### `Chip8::LoadProgram`（方法）

```cpp
bool LoadProgram(const std::vector<UInt8>& program, UInt16 address = ProgramStart) noexcept
```

加载程序（vector 版本）。

- 参数 `program`：程序字节。
- 参数 `address`：加载地址，默认 0x200。
- 返回：地址与长度均落在内存内时返回 true。
#### `Chip8::Step`（方法）

```cpp
bool Step() noexcept
```

执行一条指令。

- 返回：指令合法（或正在等待按键）时返回 true。
#### `Chip8::TickTimers`（方法）

```cpp
void TickTimers() noexcept
```

按 60 Hz 递减延迟与声音定时器。

#### `Chip8::SetKey`（方法）

```cpp
void SetKey(UInt8 key, bool down) noexcept
```

设置按键状态；等待按键时同时解除 FX0A。

- 参数 `key`：0..15，越界忽略。
- 参数 `down`：是否按下。
#### `Chip8::ClearDisplay`（方法）

```cpp
void ClearDisplay() noexcept
```

清屏。

#### `Chip8::Register`（方法）

```cpp
UInt8 Register(UInt8 index) const noexcept
```

读取寄存器。

- 参数 `index`：0..15，越界返回 0。
- 返回：寄存器值。
#### `Chip8::ReadMemory`（方法）

```cpp
UInt8 ReadMemory(UInt16 address) const noexcept
```

读取内存字节。

- 参数 `address`：0..4095，越界返回 0。
- 返回：内存值。
#### `Chip8::Index`（方法）

```cpp
UInt16 Index() const noexcept
```

索引寄存器 I。

- 返回：当前 I（12 位范围内由指令写入）。
#### `Chip8::ProgramCounter`（方法）

```cpp
UInt16 ProgramCounter() const noexcept
```

程序计数器。

- 返回：当前 PC。
#### `Chip8::StackPointer`（方法）

```cpp
UInt8 StackPointer() const noexcept
```

栈指针（已压入项数）。

- 返回：0..16。
#### `Chip8::DelayTimer`（方法）

```cpp
UInt8 DelayTimer() const noexcept
```

延迟定时器。

- 返回：剩余 tick 数。
#### `Chip8::SoundTimer`（方法）

```cpp
UInt8 SoundTimer() const noexcept
```

声音定时器。

- 返回：剩余 tick 数。
#### `Chip8::SoundActive`（方法）

```cpp
bool SoundActive() const noexcept
```

是否应当发声。

- 返回：声音定时器非零时返回 true。
#### `Chip8::IsWaitingForKey`（方法）

```cpp
bool IsWaitingForKey() const noexcept
```

是否处于 FX0A 等待按键状态。

- 返回：等待中返回 true。
#### `Chip8::Pixel`（方法）

```cpp
bool Pixel(UInt32 x, UInt32 y) const noexcept
```

查询显示像素。

- 参数 `x`：0..63，越界返回 false。
- 参数 `y`：0..31，越界返回 false。
- 返回：像素点亮时返回 true。
#### `Chip8::Key`（方法）

```cpp
bool Key(UInt8 key) const noexcept
```

查询按键状态。

- 参数 `key`：0..15，越界返回 false。
- 返回：按下时返回 true。
#### `Chip8::SetRandomSeed`（方法）

```cpp
void SetRandomSeed(UInt64 seed) noexcept
```

设置随机种子（影响 CXNN）。

- 参数 `seed`：任意 64 位种子。
## ASL/Emulation/Chip8Disassembler.h

#### `Chip8Instruction`（类型）

```cpp
struct Chip8Instruction final {
```

一条已解码的 CHIP-8 指令。

#### `Chip8Instruction::Address`（字段）

```cpp
UInt16 Address
```

指令所在内存地址。

#### `Chip8Instruction::Opcode`（字段）

```cpp
UInt16 Opcode
```

16 位原始操作码。

#### `Chip8Instruction::Mnemonic`（字段）

```cpp
String Mnemonic
```

助记符（未知时为 DW）。

#### `Chip8Instruction::Operands`（字段）

```cpp
String Operands
```

操作数文本（无操作数时为空）。

#### `Chip8Instruction::Known`（字段）

```cpp
bool Known = false
```

是否为已识别的标准指令。

#### `Chip8Disassembler`（类型）

```cpp
class Chip8Disassembler final {
```

CHIP-8 指令解码与反汇编器。

#### `Chip8Disassembler::Decode`（方法）

```cpp
static void Decode(UInt16 opcode, String& mnemonic, String& operands, bool* known = nullptr)
```

解码 16 位操作码为助记符与操作数。

- 参数 `opcode`：操作码。
- 参数 `mnemonic`：输出：助记符。
- 参数 `operands`：输出：操作数文本（无操作数为空）。
- 参数 `known`：可选输出：是否为标准指令。
#### `Chip8Disassembler::Format`（方法）

```cpp
static String Format(UInt16 address, UInt16 opcode)
```

把一条指令格式化为带地址与原始码的文本行（无末尾换行）。

- 参数 `address`：指令地址。
- 参数 `opcode`：操作码。
- 返回：形如 "0x0200: 6A05 LD V10, 0x05" 的文本。
#### `Chip8Disassembler::DecodeAt`（方法）

```cpp
static Chip8Instruction DecodeAt(const Chip8& chip, UInt16 address)
```

从 CHIP-8 内存读取并解码指定地址的指令。

- 参数 `chip`：模拟器实例（只读取内存）。
- 参数 `address`：指令地址。
- 返回：解码结果；越界时返回 DW 0x0000 且 Known=false。
#### `Chip8Disassembler::Disassemble`（方法）

```cpp
static String Disassemble(const Chip8& chip, UInt16 start, SizeType count)
```

反汇编内存区间（每行一条，末尾换行）。

- 参数 `chip`：模拟器实例。
- 参数 `start`：起始地址。
- 参数 `count`：最多解码的指令条数。
- 返回：多行文本；区间无效或 count 为 0 时为空的。
## ASL/Emulation/DecodePerfKernels.h

#### `DecodePerfKernels`（类型）

```cpp
class DecodePerfKernels final {
```

指令解码与状态哈希内核。

#### `DecodePerfKernels::DecodePerfKernels`（方法）

```cpp
DecodePerfKernels()
```

静态类，禁止实例化。

#### `DecodePerfKernels::DecodePerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType DecodePerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `DecodePerfKernels::DecodePerfKernelsHash64`（方法）

```cpp
static UInt64 DecodePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `DecodePerfKernels::DecodePerfKernelsTrailingZeros64`（方法）

```cpp
static int DecodePerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
## ASL/Emulation/ProcessScheduler.h

#### `ScheduledProcess`（类型）

```cpp
struct ScheduledProcess final {
```

待调度进程。

#### `ScheduledProcess::Id`（字段）

```cpp
UInt32 Id
```

进程标识（建议唯一）。

#### `ScheduledProcess::Arrival`（字段）

```cpp
SizeType Arrival
```

到达时间（≥0）。

#### `ScheduledProcess::Burst`（字段）

```cpp
SizeType Burst = 1
```

需要运行的总时长（≥1）。

#### `ScheduleSlice`（类型）

```cpp
struct ScheduleSlice final {
```

时间轴上的一段连续执行。

#### `ScheduleSlice::Id`（字段）

```cpp
UInt32 Id
```

进程 Id。

#### `ScheduleSlice::Start`（字段）

```cpp
SizeType Start
```

开始时间（包含）。

#### `ScheduleSlice::End`（字段）

```cpp
SizeType End
```

结束时间（不包含）。

#### `ScheduleMetrics`（类型）

```cpp
struct ScheduleMetrics final {
```

调度结果与指标。

#### `ScheduleMetrics::Timeline`（字段）

```cpp
std::vector<ScheduleSlice> Timeline
```

按时间排序的执行分段。

#### `ScheduleMetrics::AverageWaiting`（字段）

```cpp
Float64 AverageWaiting = 0.0
```

平均等待时间（周转 − 运行）。

#### `ScheduleMetrics::AverageTurnaround`（字段）

```cpp
Float64 AverageTurnaround = 0.0
```

平均周转时间（完成 − 到达）。

#### `ScheduleMetrics::AverageResponse`（字段）

```cpp
Float64 AverageResponse = 0.0
```

平均响应时间（首次开始 − 到达）。

#### `ScheduleMetrics::ContextSwitches`（字段）

```cpp
SizeType ContextSwitches
```

上下文切换次数。

#### `ScheduleMetrics::TotalTime`（字段）

```cpp
SizeType TotalTime
```

最后一个进程的完成时间。

#### `ScheduleMetrics::IdleTime`（字段）

```cpp
SizeType IdleTime
```

空闲时间总和。

#### `ScheduleMetrics::Completed`（字段）

```cpp
SizeType Completed
```

完成的进程数。

#### `SchedulingPolicy`（类型）

```cpp
enum class SchedulingPolicy : UInt8 {
```

调度策略。

#### `FirstComeFirstServed`（枚举值）

```cpp
FirstComeFirstServed = 0
```

枚举值 `FirstComeFirstServed`。

#### `ShortestJobFirst`（枚举值）

```cpp
ShortestJobFirst = 1
```

枚举值 `ShortestJobFirst`。

#### `RoundRobin`（枚举值）

```cpp
RoundRobin = 2
```

枚举值 `RoundRobin`。

#### `MultiLevelFeedbackQueue`（枚举值）

```cpp
MultiLevelFeedbackQueue = 3
```

枚举值 `MultiLevelFeedbackQueue`。

#### `SchedulerOptions`（类型）

```cpp
struct SchedulerOptions final {
```

调度参数。

#### `SchedulerOptions::Quantum`（字段）

```cpp
SizeType Quantum = 2
```

基础时间片（≥1）。

#### `SchedulerOptions::Levels`（字段）

```cpp
SizeType Levels = 3
```

MLFQ 级数（1..8）。

#### `SchedulerOptions::BoostInterval`（字段）

```cpp
SizeType BoostInterval
```

提升周期；0 表示不提升。

#### `ProcessScheduler`（类型）

```cpp
class ProcessScheduler final {
```

进程调度模拟器。

#### `ProcessScheduler::ProcessScheduler`（方法）

```cpp
ProcessScheduler()
```

构造 `ProcessScheduler`：按参数初始化实例。

#### `ProcessScheduler::Run`（方法）

```cpp
static ScheduleMetrics Run( const std::vector<ScheduledProcess>& processes, SchedulingPolicy policy, const SchedulerOptions& options = SchedulerOptions{})
```

运行模拟并返回指标。

## ASL/Emulation/Cisc/Eflags.h

#### `Eflags`（类型）

```cpp
struct Eflags {
```

EFLAGS 六个算术标志。

#### `Eflags::ZF`（字段）

```cpp
bool ZF = false
```

零标志。

#### `Eflags::SF`（字段）

```cpp
bool SF = false
```

符号标志。

#### `Eflags::CF`（字段）

```cpp
bool CF = false
```

进位/借位标志。

#### `Eflags::OF`（字段）

```cpp
bool OF = false
```

有符号溢出标志。

#### `Eflags::AF`（字段）

```cpp
bool AF = false
```

辅助进位标志。

#### `Eflags::PF`（字段）

```cpp
bool PF = false
```

奇偶标志（低字节偶校验）。

#### `EflagsCalculator`（类型）

```cpp
class EflagsCalculator final {
```

EFLAGS 计算器。

#### `EflagsCalculator::EflagsCalculator`（方法）

```cpp
EflagsCalculator()
```

构造 `EflagsCalculator`：按参数初始化实例。

#### `EflagsCalculator::Add`（方法）

```cpp
static Eflags Add(UInt32 a, UInt32 b, UInt32& result) noexcept
```

加法标志。

- 参数 `a`：操作数 a。
- 参数 `b`：操作数 b。
- 参数 `result`：输出结果。
- 返回：标志位。
#### `EflagsCalculator::Sub`（方法）

```cpp
static Eflags Sub(UInt32 a, UInt32 b, UInt32& result) noexcept
```

减法标志。

- 参数 `a`：被减数。
- 参数 `b`：减数。
- 参数 `result`：输出结果。
- 返回：标志位。
## ASL/Emulation/Cisc/MicrocodeRom.h

#### `MicroOp`（类型）

```cpp
enum class MicroOp : UInt8 {
```

微操作类型。

#### `Fetch`（枚举值）

```cpp
Fetch = 1
```

取指。

#### `Decode`（枚举值）

```cpp
Decode = 2
```

译码。

#### `Execute`（枚举值）

```cpp
Execute = 3
```

执行。

#### `WriteBack`（枚举值）

```cpp
WriteBack = 4
```

写回。

#### `ImmediateExtend`（枚举值）

```cpp
ImmediateExtend = 5
```

立即数扩展。

#### `Push`（枚举值）

```cpp
Push = 6
```

压栈。

#### `Pop`（枚举值）

```cpp
Pop = 7
```

出栈。

#### `Return`（枚举值）

```cpp
Return = 8
```

返回。

#### `MicrocodeRom`（类型）

```cpp
class MicrocodeRom final {
```

微码 ROM（只读）。

#### `MicrocodeRom::MicrocodeRom`（方法）

```cpp
MicrocodeRom()
```

构造 `MicrocodeRom`：按参数初始化实例。

#### `MicrocodeRom::Lookup`（方法）

```cpp
static SizeType Lookup(UInt8 opcode, const MicroOp*& output) noexcept
```

查询一条指令的微码。

- 参数 `opcode`：x86 opcode。
- 参数 `output`：输出序列起始。
- 返回：微操作数量；未知指令返回 0。
#### `MicrocodeRom::EntryCount`（方法）

```cpp
static constexpr SizeType EntryCount() noexcept
```

微码项数量。

## ASL/Emulation/Cisc/Scoreboard.h

#### `Scoreboard`（类型）

```cpp
class Scoreboard final {
```

乱序执行记分板。

#### `Scoreboard::Scoreboard`（方法）

```cpp
explicit Scoreboard(SizeType registerCount) : busy_(registerCount < 1 ? 1 : registerCount, false)
```

构造记分板。

- 参数 `registerCount`：寄存器数。
#### `Scoreboard::Issue`（方法）

```cpp
Int32 Issue(Int32 dest, Int32 source1, Int32 source2)
```

发射一条指令，返回冒险停顿数。

- 参数 `dest`：目的寄存器（-1 表示无）。
- 参数 `source1`：源寄存器 1（-1 表示无）。
- 参数 `source2`：源寄存器 2（-1 表示无）。
- 返回：停顿周期数。
#### `Scoreboard::Complete`（方法）

```cpp
void Complete(Int32 reg)
```

完成一个寄存器写。

- 参数 `reg`：寄存器下标。
#### `Scoreboard::IsBusy`（方法）

```cpp
bool IsBusy(Int32 reg) const
```

查询寄存器 busy。

- 参数 `reg`：寄存器下标。
- 返回：busy 返回 true。
#### `Scoreboard::Clear`（方法）

```cpp
void Clear()
```

清空记分板。

## ASL/Emulation/Cisc/X86Decoder.h

#### `X86Decoded`（类型）

```cpp
struct X86Decoded {
```

x86-64 指令解码结果（仅格式字段）。

#### `X86Decoded::Valid`（字段）

```cpp
bool Valid = false
```

是否成功。

#### `X86Decoded::Length`（字段）

```cpp
SizeType Length
```

指令总字节数。

#### `X86Decoded::Opcode`（字段）

```cpp
UInt32 Opcode
```

主操作码（二级 opcode 编码为 0x0F00|byte）。

#### `X86Decoded::HasModrm`（字段）

```cpp
bool HasModrm = false
```

是否有 ModRM 字节。

#### `X86Decoded::Mod`（字段）

```cpp
UInt8 Mod
```

ModRM.mod。

#### `X86Decoded::Reg`（字段）

```cpp
UInt8 Reg
```

ModRM.reg。

#### `X86Decoded::Rm`（字段）

```cpp
UInt8 Rm
```

ModRM.rm。

#### `X86Decoded::HasSib`（字段）

```cpp
bool HasSib = false
```

是否有 SIB 字节。

#### `X86Decoded::SibBase`（字段）

```cpp
UInt8 SibBase
```

SIB.base。

#### `X86Decoded::SibIndex`（字段）

```cpp
UInt8 SibIndex
```

SIB.index。

#### `X86Decoded::SibScale`（字段）

```cpp
UInt8 SibScale
```

SIB.scale（1/2/4/8）。

#### `X86Decoded::DispSize`（字段）

```cpp
UInt8 DispSize
```

位移字节数。

#### `X86Decoded::ImmSize`（字段）

```cpp
UInt8 ImmSize
```

立即数字节数。

#### `X86Decoder`（类型）

```cpp
class X86Decoder final {
```

x86-64 指令格式解码器（子集）。

#### `X86Decoder::X86Decoder`（方法）

```cpp
X86Decoder()
```

构造 `X86Decoder`：按参数初始化实例。

#### `X86Decoder::Decode`（方法）

```cpp
static X86Decoded Decode(const UInt8* bytes, SizeType size) noexcept
```

解码一段字节。

- 参数 `bytes`：字节起始。
- 参数 `size`：可用字节数。
- 返回：解码结果。
## ASL/Emulation/Risc/DependencyScheduler.h

#### `DependencyInstruction`（类型）

```cpp
struct DependencyInstruction {
```

一条待发射指令。

#### `DependencyInstruction::Dependency`（字段）

```cpp
Int32 Dependency = -1
```

依赖的指令下标（-1 无依赖）。

#### `DependencyInstruction::Latency`（字段）

```cpp
Int32 Latency = 1
```

该指令的结果延迟（周期）。

#### `DependencySchedule`（类型）

```cpp
struct DependencySchedule {
```

顺序发射调度结果。

#### `DependencySchedule::IssueCycles`（字段）

```cpp
std::vector<SizeType> IssueCycles
```

各指令发射周期（1 起）。

#### `DependencySchedule::TotalCycles`（字段）

```cpp
SizeType TotalCycles
```

总周期数。

#### `DependencyScheduler`（类型）

```cpp
class DependencyScheduler final {
```

依赖调度器。

#### `DependencyScheduler::DependencyScheduler`（方法）

```cpp
DependencyScheduler()
```

构造 `DependencyScheduler`：按参数初始化实例。

#### `DependencyScheduler::Schedule`（方法）

```cpp
static DependencySchedule Schedule( const std::vector<DependencyInstruction>& instructions)
```

计算最早发射调度。

- 参数 `instructions`：指令序列。
- 返回：发射周期与总周期。
## ASL/Emulation/Risc/MipsDecoder.h

#### `MipsFormat`（类型）

```cpp
enum class MipsFormat : Int32 {
```

MIPS 指令格式。

#### `Register`（枚举值）

```cpp
Register = 0
```

R 型。

#### `Immediate`（枚举值）

```cpp
Immediate = 1
```

I 型。

#### `Jump`（枚举值）

```cpp
Jump = 2
```

J 型。

#### `MipsDecoded`（类型）

```cpp
struct MipsDecoded {
```

MIPS32 解码结果。

#### `MipsDecoded::Format`（字段）

```cpp
MipsFormat Format = MipsFormat::Register
```

格式。

#### `MipsDecoded::Opcode`（字段）

```cpp
UInt32 Opcode
```

6 位操作码。

#### `MipsDecoded::Rs`（字段）

```cpp
UInt32 Rs
```

rs 字段。

#### `MipsDecoded::Rt`（字段）

```cpp
UInt32 Rt
```

rt 字段。

#### `MipsDecoded::Rd`（字段）

```cpp
UInt32 Rd
```

rd 字段。

#### `MipsDecoded::Shamt`（字段）

```cpp
UInt32 Shamt
```

移位量。

#### `MipsDecoded::Funct`（字段）

```cpp
UInt32 Funct
```

功能码。

#### `MipsDecoded::Immediate`（字段）

```cpp
Int32 Immediate
```

符号扩展立即数（I 型）。

#### `MipsDecoded::Target`（字段）

```cpp
UInt32 Target
```

跳转目标（J 型）。

#### `MipsDecoder`（类型）

```cpp
class MipsDecoder final {
```

MIPS32 指令解码器。

#### `MipsDecoder::MipsDecoder`（方法）

```cpp
MipsDecoder()
```

构造 `MipsDecoder`：按参数初始化实例。

#### `MipsDecoder::Decode`（方法）

```cpp
static MipsDecoded Decode(UInt32 word) noexcept
```

解码一条 MIPS 指令。

- 参数 `word`：32 位指令字。
- 返回：解码结果。
## ASL/Emulation/Risc/RvcDecoder.h

#### `RvcDecoded`（类型）

```cpp
struct RvcDecoded {
```

RVC 解码结果。

#### `RvcDecoded::Group`（字段）

```cpp
Int32 Group = 7
```

指令分组。

#### `RvcDecoded::Rd`（字段）

```cpp
UInt32 Rd
```

目的寄存器。

#### `RvcDecoded::Rs1`（字段）

```cpp
UInt32 Rs1
```

源寄存器 1。

#### `RvcDecoded::Rs2`（字段）

```cpp
UInt32 Rs2
```

源寄存器 2。

#### `RvcDecoded::Immediate`（字段）

```cpp
Int32 Immediate
```

立即数。

#### `RvcDecoder`（类型）

```cpp
class RvcDecoder final {
```

RVC 压缩指令解码器（教学子集）。

#### `RvcDecoder::RvcDecoder`（方法）

```cpp
RvcDecoder()
```

构造 `RvcDecoder`：按参数初始化实例。

#### `RvcDecoder::Decode`（方法）

```cpp
static RvcDecoded Decode(UInt16 word) noexcept
```

解码一条 16 位压缩指令。

- 参数 `word`：半字。
- 返回：解码结果。
## ASL/Emulation/Risc/ThumbDecoder.h

#### `ThumbGroup`（类型）

```cpp
enum class ThumbGroup : Int32 {
```

Thumb-16 指令分组。

#### `AddSubRegister`（枚举值）

```cpp
AddSubRegister = 0
```

寄存器加减。

#### `MoveImmediate`（枚举值）

```cpp
MoveImmediate = 1
```

立即数传送。

#### `Alu`（枚举值）

```cpp
Alu = 2
```

ALU 操作。

#### `AddSubImmediate`（枚举值）

```cpp
AddSubImmediate = 3
```

立即数加减。

#### `Branch`（枚举值）

```cpp
Branch = 4
```

无条件分支。

#### `LoadWord`（枚举值）

```cpp
LoadWord = 5
```

加载字。

#### `Other`（枚举值）

```cpp
Other = 6
```

其他/未识别。

#### `ThumbDecoded`（类型）

```cpp
struct ThumbDecoded {
```

Thumb-16 解码结果。

#### `ThumbDecoded::Group`（字段）

```cpp
ThumbGroup Group = ThumbGroup::Other
```

分组。

#### `ThumbDecoded::Rd`（字段）

```cpp
UInt32 Rd
```

目的寄存器。

#### `ThumbDecoded::Rn`（字段）

```cpp
UInt32 Rn
```

第一操作数寄存器。

#### `ThumbDecoded::Rm`（字段）

```cpp
UInt32 Rm
```

第二操作数寄存器。

#### `ThumbDecoded::Immediate`（字段）

```cpp
Int32 Immediate
```

立即数/操作码扩展。

#### `ThumbDecoder`（类型）

```cpp
class ThumbDecoder final {
```

Thumb-16 解码器。

#### `ThumbDecoder::ThumbDecoder`（方法）

```cpp
ThumbDecoder()
```

构造 `ThumbDecoder`：按参数初始化实例。

#### `ThumbDecoder::Decode`（方法）

```cpp
static ThumbDecoded Decode(UInt16 word) noexcept
```

解码一条 Thumb-16 指令。

- 参数 `word`：16 位半字。
- 返回：解码结果。
## ASL/Emulation/RiscV/Rv32Assembler.h

#### `Rv32AsmError`（类型）

```cpp
enum class Rv32AsmError : UInt8 {
```

汇编错误码。

#### `None`（枚举值）

```cpp
None = 0
```

汇编成功。

#### `UnknownMnemonic`（枚举值）

```cpp
UnknownMnemonic
```

无法识别的助记符（或行首不是合法标识符）。

#### `BadOperand`（枚举值）

```cpp
BadOperand
```

操作数形式错误（缺逗号、括号不匹配、尾随多余字符等）。

#### `InvalidRegister`（枚举值）

```cpp
InvalidRegister
```

需要寄存器的地方给了非法寄存器名或越界编号。

#### `ImmediateOutOfRange`（枚举值）

```cpp
ImmediateOutOfRange
```

立即数超出所处字段的表示范围（含移位量不在 0..31）。

#### `UnknownLabel`（枚举值）

```cpp
UnknownLabel
```

分支/跳转目标引用了未定义的标签。

#### `DuplicateLabel`（枚举值）

```cpp
DuplicateLabel
```

标签重复定义。

#### `TooManyLabels`（枚举值）

```cpp
TooManyLabels
```

标签数量超过 256 项上限。

#### `TooManyInstructions`（枚举值）

```cpp
TooManyInstructions
```

指令数量超过 16384 条上限。

#### `LabelTooLong`（枚举值）

```cpp
LabelTooLong
```

标签名超过 63 字节。

#### `OffsetOutOfRange`（枚举值）

```cpp
OffsetOutOfRange
```

分支/跳转相对偏移超出字段范围。

#### `UnalignedTarget`（枚举值）

```cpp
UnalignedTarget
```

分支/跳转目标不是 2 字节对齐。

#### `OutputTooSmall`（枚举值）

```cpp
OutputTooSmall
```

调用方输出缓冲区容不下汇编结果。

#### `MaxLabels`（字段）

```cpp
inline constexpr UInt32 MaxLabels = 256
```

标签表容量。

#### `MaxInstructions`（字段）

```cpp
inline constexpr UInt32 MaxInstructions = 16384
```

指令条数上限。

#### `MaxLabelLength`（字段）

```cpp
inline constexpr UInt32 MaxLabelLength = 63
```

标签名最大字节数。

#### `Cursor`（类型）

```cpp
struct Cursor final {
```

行内解析游标。

#### `Cursor::P`（字段）

```cpp
const char* P = nullptr
```

当前位置。

#### `Cursor::End`（字段）

```cpp
const char* End = nullptr
```

本行结束位置（不含换行符）。

#### `LabelEntry`（类型）

```cpp
struct LabelEntry final {
```

一个标签定义。

#### `LabelEntry::Name`（字段）

```cpp
const char* Name = nullptr
```

指向源文本内的名称起点。

#### `LabelEntry::Length`（字段）

```cpp
UInt32 Length
```

名称字节数。

#### `LabelEntry::Offset`（字段）

```cpp
UInt32 Offset
```

相对代码起点的字节偏移。

#### `State`（类型）

```cpp
struct State final {
```

两遍共用状态。

#### `State::Labels`（字段）

```cpp
LabelEntry Labels[MaxLabels] = {}
```

标签表（前 LabelCount 项有效）。

#### `State::LabelCount`（字段）

```cpp
UInt32 LabelCount
```

已登记标签数。

#### `State::Line`（字段）

```cpp
UInt32 Line
```

当前行号（1 基）。

#### `State::CodeBytes`（字段）

```cpp
UInt32 CodeBytes
```

第一遍统计出的代码字节数。

#### `IsSpace`（方法）

```cpp
inline bool IsSpace(char c) noexcept
```

是否为行内空白（换行由行切分处理）。

#### `IsDigit`（方法）

```cpp
inline bool IsDigit(char c) noexcept
```

是否为十进制数字。

#### `IsHex`（方法）

```cpp
inline bool IsHex(char c) noexcept
```

是否为十六进制数字。

#### `HexValue`（方法）

```cpp
inline int HexValue(char c) noexcept
```

十六进制字符值；非法返回 -1。

#### `ToLower`（方法）

```cpp
inline char ToLower(char c) noexcept
```

转小写。

#### `IsIdentStart`（方法）

```cpp
inline bool IsIdentStart(char c) noexcept
```

标识符起始字符。

#### `IsIdentChar`（方法）

```cpp
inline bool IsIdentChar(char c) noexcept
```

标识符后续字符。

#### `SkipSpaces`（方法）

```cpp
inline void SkipSpaces(Cursor& cursor) noexcept
```

跳过行内空白。

#### `IsCommentStart`（方法）

```cpp
inline bool IsCommentStart(const Cursor& cursor) noexcept
```

当前位置是否开始一段注释。

#### `ParseIdentifier`（方法）

```cpp
inline bool ParseIdentifier(Cursor& cursor, const char*& name, UInt32& length) noexcept
```

解析一个标识符（不移动游标到终止字符之后的部分）。

- 参数 `cursor`：游标。
- 参数 `name`：输出：名称起点。
- 参数 `length`：输出：名称字节数。
- 返回：成功返回 true。
#### `FindLabel`（方法）

```cpp
inline Rv32AsmError FindLabel(const State& state, const char* name, UInt32 length, UInt32& offset) noexcept
```

按名称查找标签。

- 参数 `state`：汇编状态。
- 参数 `name`：名称起点。
- 参数 `length`：名称字节数。
- 参数 `offset`：输出：标签的字节偏移。
- 返回：找到返回 None，否则 UnknownLabel。
#### `kAbiNames`（字段）

```cpp
inline constexpr const char* kAbiNames[32] = { "zero", "ra", "sp", "gp", "tp", "t0", "t1", "t2", "s0", "s1", "a0", "a1", "a2", "a3", "a4", "a5", "a6", "a7", "s2", "s3", "s4", "s5", "s6", "s7", "s8", "s9", "s10", "s11", "t3", "t4", "t5", "t6"}
```

ABI 寄存器名（下标即寄存器编号）。

#### `LookupRegister`（方法）

```cpp
inline bool LookupRegister(const char* text, UInt32 length, UInt32& reg) noexcept
```

寄存器名查表（x0..x31 或 ABI 别名，大小写不敏感）。

#### `ParseRegister`（方法）

```cpp
inline bool ParseRegister(Cursor& cursor, UInt32& reg) noexcept
```

解析寄存器操作数。

#### `ParseNumber`（方法）

```cpp
inline bool ParseNumber(Cursor& cursor, Int64& value) noexcept
```

解析一个整数（十进制/0x/0b，可带符号）。超出 32 位范围时饱和。

- 参数 `cursor`：游标；成功时前进到数字之后。
- 参数 `value`：输出：有符号值。
- 返回：是否成功解析出至少一位数字。
#### `ExpectComma`（方法）

```cpp
inline Rv32AsmError ExpectComma(Cursor& cursor) noexcept
```

要求一个逗号。

#### `ParseRegisterOperand`（方法）

```cpp
inline Rv32AsmError ParseRegisterOperand(Cursor& cursor, UInt32& reg) noexcept
```

解析寄存器操作数，失败报 InvalidRegister。

#### `ParseTwoRegisters`（方法）

```cpp
inline Rv32AsmError ParseTwoRegisters(Cursor& cursor, UInt32& first, UInt32& second) noexcept
```

解析两个寄存器操作数。

#### `ParseThreeRegisters`（方法）

```cpp
inline Rv32AsmError ParseThreeRegisters(Cursor& cursor, UInt32& first, UInt32& second, UInt32& third) noexcept
```

解析三个寄存器操作数。

#### `ParseMemoryOperand`（方法）

```cpp
inline Rv32AsmError ParseMemoryOperand(Cursor& cursor, UInt32& base, Int64& offset) noexcept
```

解析内存操作数：可省略的偏移 + `(基址寄存器)`。

#### `Fits12`（方法）

```cpp
inline bool Fits12(Int64 value) noexcept
```

12 位有符号立即数范围检查。

#### `ParseImmediate12`（方法）

```cpp
inline Rv32AsmError ParseImmediate12(Cursor& cursor, Int64& value) noexcept
```

解析并校验 I/S 型 12 位立即数。

#### `EncodeBranch`（方法）

```cpp
inline Rv32AsmError EncodeBranch(UInt32 rs1, UInt32 rs2, UInt32 funct3, Int64 delta, UInt32& word) noexcept
```

校验并编码一条分支指令。

#### `EncodeJump`（方法）

```cpp
inline Rv32AsmError EncodeJump(UInt32 rd, Int64 delta, UInt32& word) noexcept
```

校验并编码一条 JAL 指令。

#### `ParseTarget`（方法）

```cpp
inline Rv32AsmError ParseTarget(const State& state, Cursor& cursor, UInt32 currentOffset, Int64& delta) noexcept
```

解析分支/跳转目标：数字按相对字节偏移，否则按标签。

#### `AsmForm`（类型）

```cpp
enum class AsmForm : UInt8 {
```

编码形式分类。

#### `R`（枚举值）

```cpp
R
```

R 型：rd, rs1, rs2。

#### `I`（枚举值）

```cpp
I
```

I 型算术：rd, rs1, imm12。

#### `Shift`（枚举值）

```cpp
Shift
```

移位立即数：rd, rs1, 0..31。

#### `Load`（枚举值）

```cpp
Load
```

LOAD：rd, off(rs1)。

#### `Store`（枚举值）

```cpp
Store
```

STORE：rs2, off(rs1)。

#### `Branch`（枚举值）

```cpp
Branch
```

分支：rs1, rs2, 目标。

#### `Upper`（枚举值）

```cpp
Upper
```

U 型：rd, imm20。

#### `Jump`（枚举值）

```cpp
Jump
```

JAL：rd, 目标（或单操作数伪形式）。

#### `JumpReg`（枚举值）

```cpp
JumpReg
```

JALR：rd, off(rs1) / rd, rs1, imm / 单寄存器伪形式。

#### `Fence`（枚举值）

```cpp
Fence
```

FENCE / FENCE.I：无操作数。

#### `System`（枚举值）

```cpp
System
```

ECALL / EBREAK：无操作数。

#### `AsmSpec`（类型）

```cpp
struct AsmSpec final {
```

基础指令描述表项。

#### `AsmSpec::Name`（字段）

```cpp
const char* Name
```

小写助记符。

#### `AsmSpec::Form`（字段）

```cpp
AsmForm Form
```

编码形式。

#### `AsmSpec::Funct3`（字段）

```cpp
UInt8 Funct3
```

funct3（无意义的形式填 0）。

#### `AsmSpec::Funct7`（字段）

```cpp
UInt8 Funct7
```

funct7（仅 R/Shift 使用）。

#### `AsmSpec::Opcode`（字段）

```cpp
UInt8 Opcode
```

主操作码。

#### `kSpecs`（字段）

```cpp
inline constexpr AsmSpec kSpecs[] = { {"lui", AsmForm::Upper, 0, 0, 0x37}, {"auipc", AsmForm::Upper, 0, 0, 0x17}, {"jal", AsmForm::Jump, 0, 0, 0x6F}, {"jalr", AsmForm::JumpReg, 0, 0, 0x67}, {"beq", AsmForm::Branch, 0, 0, 0x63}, {"bne", AsmForm::Branch, 1, 0, 0x63}, {"blt", AsmForm::Branch, 4, 0, ...
```

基础指令表（不含伪指令）。

#### `MnemonicEquals`（方法）

```cpp
inline bool MnemonicEquals(const char* text, UInt32 length, const char* literal) noexcept
```

大小写不敏感地比较助记符与字面量。

#### `Rv32Assembler`（类型）

```cpp
class Rv32Assembler final {
```

RV32IM 两遍式文本汇编器。

#### `Rv32Assembler::MaxLabels`（字段）

```cpp
static constexpr UInt32 MaxLabels = AsmDetail::MaxLabels
```

标签表容量。

#### `Rv32Assembler::MaxInstructions`（字段）

```cpp
static constexpr UInt32 MaxInstructions = AsmDetail::MaxInstructions
```

指令条数上限。

#### `Rv32Assembler::MaxLabelLength`（字段）

```cpp
static constexpr UInt32 MaxLabelLength = AsmDetail::MaxLabelLength
```

标签名最大字节数。

#### `Rv32Assembler::Assemble`（方法）

```cpp
static Rv32AsmError Assemble(const char* source, SizeType length, UInt32* output, SizeType outputCapacity, SizeType& instructionCount, UInt32* errorLine = nullptr) noexcept
```

把文本源码汇编成 32 位指令字序列。

- 参数 `source`：源码起始地址；为空指针时报 BadOperand。
- 参数 `length`：源码字节数（可含任意换行符，`\r` 视为空白）。
- 参数 `output`：调用方提供的输出缓冲区，按指令顺序写 32 位小端无关的指令字。
- 参数 `outputCapacity`：输出缓冲区可容纳的指令**条数**。
- 参数 `instructionCount`：输出：成功时写入的指令条数；失败时为 0。
- 参数 `errorLine`：可选输出：出错行号（1 基）；成功时为 0。
- 返回：错误码；成功为 None。
#### `Rv32AsmErrorName`（方法）

```cpp
inline const char* Rv32AsmErrorName(Rv32AsmError error) noexcept
```

取汇编错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
## ASL/Emulation/RiscV/Rv32CodeBuilder.h

#### `Rv32CodeBuilderError`（类型）

```cpp
enum class Rv32CodeBuilderError : UInt8 {
```

代码构建器错误码（数值稳定，与向量表共用）。

#### `None`（枚举值）

```cpp
None = 0
```

尚无错误。

#### `InstructionOverflow`（枚举值）

```cpp
InstructionOverflow = 1
```

指令条数超过模板参数指定的容量。

#### `TooManyLabels`（枚举值）

```cpp
TooManyLabels = 2
```

已创建的标签数超过模板参数指定的容量。

#### `TooManyFixups`（枚举值）

```cpp
TooManyFixups = 3
```

未绑定标签的前向引用数超过 fixup 容量。

#### `UnknownLabel`（枚举值）

```cpp
UnknownLabel = 4
```

引用了从未创建的标签 id（大于已创建数量）。

#### `DuplicateBind`（枚举值）

```cpp
DuplicateBind = 5
```

同一个标签被绑定了两次。

#### `OffsetOutOfRange`（枚举值）

```cpp
OffsetOutOfRange = 6
```

绑定位置与引用位置的字节距离超出 B/J 型字段范围。

#### `UnboundLabel`（枚举值）

```cpp
UnboundLabel = 7
```

`Finalize` 时仍被引用但从未绑定的标签。

#### `InvalidLabel`（枚举值）

```cpp
InvalidLabel = 8
```

标签 id 为 `InvalidLabel`（0）。

#### `Rv32CodeBuilderErrorName`（方法）

```cpp
inline const char* Rv32CodeBuilderErrorName(Rv32CodeBuilderError error) noexcept
```

取代码构建器错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
#### `NoFixup`（字段）

```cpp
inline constexpr UInt32 NoFixup = 0xFFFFFFFFu
```

fixup 链的空标记（与任何合数组下标都不冲突）。

#### `FixupKind`（类型）

```cpp
enum class FixupKind : UInt8 {
```

前向引用的类型：决定回填时使用的立即数布局。

#### `Branch`（枚举值）

```cpp
Branch = 0
```

B 型分支，13 位立即数。

#### `Jump`（枚举值）

```cpp
Jump = 1
```

J 型跳转，21 位立即数。

#### `Fixup`（类型）

```cpp
struct Fixup final {
```

一条待回填记录（按标签分组，头插成单链表）。

#### `Fixup::WordIndex`（字段）

```cpp
SizeType WordIndex
```

被引用指令在字数组中的下标。

#### `Fixup::Label`（字段）

```cpp
UInt32 Label
```

被引用的标签 id。

#### `Fixup::Kind`（字段）

```cpp
FixupKind Kind = FixupKind::Branch
```

引用类型。

#### `Fixup::Next`（字段）

```cpp
UInt32 Next = NoFixup
```

同标签下一条 fixup 的下标；`NoFixup` 表示链尾。

#### `BranchOffsetFits`（方法）

```cpp
constexpr bool BranchOffsetFits(Int64 offset) noexcept
```

字节偏移是否落在 B 型字段可表示范围。

#### `JumpOffsetFits`（方法）

```cpp
constexpr bool JumpOffsetFits(Int64 offset) noexcept
```

字节偏移是否落在 J 型字段可表示范围。

#### `Rv32CodeBuilder`（类型）

```cpp
class Rv32CodeBuilder final {
```

RV32IM 程序化代码构建器。

- 类型参数 `InstructionCapacity`：可发射的指令条数上限。
- 类型参数 `LabelCapacity`：可创建的标签数量上限（含已绑定）。
- 类型参数 `FixupCapacity`：未绑定标签的引用数上限。
#### `Rv32CodeBuilder::Label`（别名）

```cpp
using Label = UInt32
```

标签句柄；1 基，0 为无效。

#### `Rv32CodeBuilder::InvalidLabel`（字段）

```cpp
static constexpr Label InvalidLabel
```

无效标签句柄。

#### `Rv32CodeBuilder::Capacity`（字段）

```cpp
static constexpr SizeType Capacity = InstructionCapacity
```

指令容量。

#### `Rv32CodeBuilder::MaxLabels`（字段）

```cpp
static constexpr UInt32 MaxLabels = LabelCapacity
```

标签容量。

#### `Rv32CodeBuilder::MaxFixups`（字段）

```cpp
static constexpr UInt32 MaxFixups = FixupCapacity
```

fixup 容量。

#### `Rv32CodeBuilder::Rv32CodeBuilder`（方法）

```cpp
Rv32CodeBuilder() noexcept
```

默认构造：空缓冲区、无错误。

#### `Rv32CodeBuilder::Failed`（方法）

```cpp
bool Failed() const noexcept
```

是否已进入粘滞错误状态。

#### `Rv32CodeBuilder::Error`（方法）

```cpp
Rv32CodeBuilderError Error() const noexcept
```

当前错误码（首次失败的错误码）。

#### `Rv32CodeBuilder::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已发射的指令条数。

#### `Rv32CodeBuilder::Here`（方法）

```cpp
SizeType Here() const noexcept
```

当前发射位置（指令下标），等价于 `Count()`。

#### `Rv32CodeBuilder::CreatedLabelCount`（方法）

```cpp
UInt32 CreatedLabelCount() const noexcept
```

已创建的标签数量。

#### `Rv32CodeBuilder::FixupCount`（方法）

```cpp
UInt32 FixupCount() const noexcept
```

当前占用的 fixup 槽位数。

#### `Rv32CodeBuilder::Data`（方法）

```cpp
const UInt32* Data() const noexcept
```

指令字数组（只读）。

- 返回：指向首个指令字的指针；`Count()` 为其有效长度。
#### `Rv32CodeBuilder::Emit`（方法）

```cpp
bool Emit(UInt32 word) noexcept
```

发射任意 32 位指令字（不做合法性检查）。

- 参数 `word`：指令字。
- 返回：成功为 true；容量不足或已失败为 false。
#### `Rv32CodeBuilder::CreateLabel`（方法）

```cpp
Label CreateLabel() noexcept
```

创建一个新标签（未绑定）。

- 返回：标签句柄；失败时返回 `InvalidLabel`。
#### `Rv32CodeBuilder::Bind`（方法）

```cpp
bool Bind(Label label) noexcept
```

把标签绑定到当前位置，并回填它名下所有前向引用。

- 参数 `label`：`CreateLabel` 返回的句柄。
- 返回：成功为 true；重复/未知标签、越界或已失败为 false。
#### `Rv32CodeBuilder::EmitJal`（方法）

```cpp
bool EmitJal(UInt32 rd, Label label) noexcept
```

发射 JAL 并链接到标签。

- 参数 `rd`：链接寄存器（通常为 x1 或 x0）。
- 参数 `label`：目标标签。
- 返回：成功为 true。
#### `Rv32CodeBuilder::EmitJ`（方法）

```cpp
bool EmitJ(Label label) noexcept
```

发射 `jal x0, 标签`（无链接无条件跳转）。

- 参数 `label`：目标标签。
- 返回：成功为 true。
#### `Rv32CodeBuilder::EmitBranch`（方法）

```cpp
bool EmitBranch(UInt32 funct3, UInt32 rs1, UInt32 rs2, Label label) noexcept
```

发射任意 B 型分支并链接到标签。

- 参数 `funct3`：3 位分支功能码（0/1/4/5/6/7）。
- 参数 `rs1`：第一源寄存器。
- 参数 `rs2`：第二源寄存器。
- 参数 `label`：目标标签。
- 返回：成功为 true。
#### `Rv32CodeBuilder::EmitBeq`（方法）

```cpp
bool EmitBeq(UInt32 rs1, UInt32 rs2, Label label) noexcept
```

发射 `beq rs1, rs2, 标签`。

#### `Rv32CodeBuilder::EmitBne`（方法）

```cpp
bool EmitBne(UInt32 rs1, UInt32 rs2, Label label) noexcept
```

发射 `bne rs1, rs2, 标签`。

#### `Rv32CodeBuilder::EmitBlt`（方法）

```cpp
bool EmitBlt(UInt32 rs1, UInt32 rs2, Label label) noexcept
```

发射 `blt rs1, rs2, 标签`。

#### `Rv32CodeBuilder::EmitBge`（方法）

```cpp
bool EmitBge(UInt32 rs1, UInt32 rs2, Label label) noexcept
```

发射 `bge rs1, rs2, 标签`。

#### `Rv32CodeBuilder::EmitBltu`（方法）

```cpp
bool EmitBltu(UInt32 rs1, UInt32 rs2, Label label) noexcept
```

发射 `bltu rs1, rs2, 标签`。

#### `Rv32CodeBuilder::EmitBgeu`（方法）

```cpp
bool EmitBgeu(UInt32 rs1, UInt32 rs2, Label label) noexcept
```

发射 `bgeu rs1, rs2, 标签`。

#### `Rv32CodeBuilder::Finalize`（方法）

```cpp
bool Finalize() noexcept
```

收尾检查：所有被引用过的标签都必须已经绑定。

- 返回：成功为 true；存在未绑定标签或已失败为 false。
## ASL/Emulation/RiscV/Rv32ControlFlow.h

#### `Rv32InvalidBlock`（字段）

```cpp
inline constexpr UInt32 Rv32InvalidBlock = 0xFFFFFFFFu
```

无效块下标（未解析/不存在）。

#### `Rv32CfgEdgeKind`（类型）

```cpp
enum class Rv32CfgEdgeKind : UInt8 {
```

块间边的种类。

#### `Fallthrough`（枚举值）

```cpp
Fallthrough = 0
```

顺序落到下一块。

#### `Branch`（枚举值）

```cpp
Branch = 1
```

条件分支命中的目标块。

#### `Jump`（枚举值）

```cpp
Jump = 2
```

无条件跳转的目标块。

#### `Indirect`（枚举值）

```cpp
Indirect = 3
```

寄存器间接跳转，目标静态不可知。

#### `External`（枚举值）

```cpp
External = 4
```

目标落在镜像之外（或未对齐），不创建块。

#### `Rv32CfgError`（类型）

```cpp
enum class Rv32CfgError : UInt8 {
```

控制流图构建错误码（数值稳定，与向量表共用）。

#### `None`（枚举值）

```cpp
None = 0
```

构建成功。

#### `InvalidArgument`（枚举值）

```cpp
InvalidArgument = 1
```

空指针或零长度镜像。

#### `TooManyWords`（枚举值）

```cpp
TooManyWords = 2
```

镜像字数超过模板参数指定的容量。

#### `TooManyBlocks`（枚举值）

```cpp
TooManyBlocks = 3
```

基本块数超过模板参数指定的容量。

#### `Rv32CfgErrorName`（方法）

```cpp
inline const char* Rv32CfgErrorName(Rv32CfgError error) noexcept
```

取控制流图错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
#### `Rv32CfgEdgeKindName`（方法）

```cpp
inline const char* Rv32CfgEdgeKindName(Rv32CfgEdgeKind kind) noexcept
```

取边种类的稳定名称（用于日志与测试断言）。

- 参数 `kind`：边种类。
- 返回：静态字符串。
#### `Rv32CfgEdge`（类型）

```cpp
struct Rv32CfgEdge final {
```

一条块间边。

#### `Rv32CfgEdge::Kind`（字段）

```cpp
Rv32CfgEdgeKind Kind = Rv32CfgEdgeKind::Fallthrough
```

边种类。

#### `Rv32CfgEdge::TargetBlock`（字段）

```cpp
UInt32 TargetBlock = Rv32InvalidBlock
```

目标块下标；外部/间接边为 `Rv32InvalidBlock`。

#### `Rv32CfgEdge::TargetAddress`（字段）

```cpp
UInt32 TargetAddress
```

目标字节地址（32 位回绕）；间接边为 0。

#### `Rv32CfgBlock`（类型）

```cpp
struct Rv32CfgBlock final {
```

一个基本块。

#### `Rv32CfgBlock::StartWord`（字段）

```cpp
UInt32 StartWord
```

块首字在镜像中的下标。

#### `Rv32CfgBlock::WordCount`（字段）

```cpp
UInt32 WordCount
```

块内字数（至少 1）。

#### `Rv32CfgBlock::EdgeCount`（字段）

```cpp
UInt32 EdgeCount
```

有效边数（0..2）。

#### `Rv32CfgBlock::Edges`（字段）

```cpp
Rv32CfgEdge Edges[2] = {}
```

边数组：条件分支先放目标边，再放顺序边。

#### `Rv32CfgBlock::Reachable`（字段）

```cpp
bool Reachable = false
```

是否从入口可达。

#### `Rv32CfgBlock::LoopHeader`（字段）

```cpp
bool LoopHeader = false
```

是否是某条回边的目标（循环头）。

#### `Rv32CfgBlock::RpoRank`（字段）

```cpp
UInt32 RpoRank = Rv32InvalidBlock
```

在可达块反向后序中的名次（0 起）；不可达为 `Rv32InvalidBlock`。

#### `Rv32ControlFlow`（类型）

```cpp
class Rv32ControlFlow final {
```

RV32IM 静态控制流图构建器。

- 类型参数 `WordCapacity`：镜像字数上限。
- 类型参数 `BlockCapacity`：基本块数上限（默认与字数相同）。
#### `Rv32ControlFlow::Rv32ControlFlow`（方法）

```cpp
Rv32ControlFlow() noexcept
```

默认构造：空图。

#### `Rv32ControlFlow::Build`（方法）

```cpp
Rv32CfgError Build(const UInt32* words, SizeType wordCount, UInt32 baseAddress) noexcept
```

构建控制流图；重复调用会完全重置上一次的结果。

- 参数 `words`：指令字数组。
- 参数 `wordCount`：指令字个数。
- 参数 `baseAddress`：第一个字的字节地址。
- 返回：`None` 表示成功。
#### `Rv32ControlFlow::Error`（方法）

```cpp
Rv32CfgError Error() const noexcept
```

最近一次构建的错误码。

#### `Rv32ControlFlow::WordCount`（方法）

```cpp
SizeType WordCount() const noexcept
```

镜像字数（失败时为 0）。

#### `Rv32ControlFlow::BlockCount`（方法）

```cpp
UInt32 BlockCount() const noexcept
```

基本块数（失败时为 0）。

#### `Rv32ControlFlow::ReachableCount`（方法）

```cpp
UInt32 ReachableCount() const noexcept
```

从入口可达的块数。

#### `Rv32ControlFlow::BackEdgeCount`（方法）

```cpp
UInt32 BackEdgeCount() const noexcept
```

DFS 中发现的回边数量（循环存在性的下界指标）。

#### `Rv32ControlFlow::Block`（方法）

```cpp
const Rv32CfgBlock& Block(UInt32 index) const noexcept
```

取一个基本块。

- 参数 `index`：块下标；调用方保证小于 `BlockCount()`。
- 返回：块引用；越界时为内部数组的尾部哨兵（不会崩溃，但内容无意义）。
#### `Rv32ControlFlow::Blocks`（方法）

```cpp
const Rv32CfgBlock* Blocks() const noexcept
```

块数组基址（只读）。

- 返回：内部数组指针；有效范围是 `[0, BlockCount())`。
#### `Rv32ControlFlow::FindBlock`（方法）

```cpp
UInt32 FindBlock(UInt32 wordIndex) const noexcept
```

把字下标映射到所属块下标。

- 参数 `wordIndex`：镜像内的字下标。
- 返回：块下标；越界为 `Rv32InvalidBlock`。
## ASL/Emulation/RiscV/Rv32Cpu.h

#### `Rv32TrapReason`（类型）

```cpp
enum class Rv32TrapReason : UInt8 {
```

RV32 停机/陷阱原因。

#### `None`（枚举值）

```cpp
None = 0
```

没有陷阱（尚未运行或仍在运行）。

#### `Ecall`（枚举值）

```cpp
Ecall = 1
```

执行了 ECALL。

#### `Breakpoint`（枚举值）

```cpp
Breakpoint = 2
```

执行了 EBREAK。

#### `StepLimit`（枚举值）

```cpp
StepLimit = 3
```

达到单次 Run 的步数上限。

#### `IllegalInstruction`（枚举值）

```cpp
IllegalInstruction = 4
```

遇到未定义指令编码。

#### `InstructionAddressMisaligned`（枚举值）

```cpp
InstructionAddressMisaligned = 5
```

取指地址不是 4 的倍数。

#### `Rv32Trap`（类型）

```cpp
struct Rv32Trap final {
```

一次停机/陷阱的现场信息。

#### `Rv32Trap::Reason`（字段）

```cpp
Rv32TrapReason Reason = Rv32TrapReason::None
```

陷阱原因；None 表示未停机。

#### `Rv32Trap::Pc`（字段）

```cpp
UInt32 Pc
```

触发陷阱的指令地址（StepLimit 时为下一条待执行指令）。

#### `Rv32Trap::Instruction`（字段）

```cpp
UInt32 Instruction
```

触发陷阱的指令字（仅非法指令有意义）。

#### `Rv32Trap::EcallNumber`（字段）

```cpp
UInt32 EcallNumber
```

ECALL 时 a7（x17）的值，供宿主分派系统调用。

#### `Rv32Trap::Steps`（字段）

```cpp
UInt64 Steps
```

本次 Run 实际执行的指令条数。

#### `Rv32Cpu`（类型）

```cpp
class Rv32Cpu final {
```

RV32IM 解释器。

#### `Rv32Cpu::RegisterCount`（字段）

```cpp
static constexpr UInt32 RegisterCount = 32
```

整数寄存器个数（x0..x31）。

#### `Rv32Cpu::ZeroRegister`（字段）

```cpp
static constexpr UInt32 ZeroRegister
```

零寄存器编号。

#### `Rv32Cpu::ReturnAddressRegister`（字段）

```cpp
static constexpr UInt32 ReturnAddressRegister = 1
```

返回地址寄存器（ra）编号。

#### `Rv32Cpu::StackPointerRegister`（字段）

```cpp
static constexpr UInt32 StackPointerRegister = 2
```

栈指针寄存器（sp）编号。

#### `Rv32Cpu::SyscallNumberRegister`（字段）

```cpp
static constexpr UInt32 SyscallNumberRegister = 17
```

系统调用号寄存器（a7）编号。

#### `Rv32Cpu::UnlimitedSteps`（字段）

```cpp
static constexpr UInt64 UnlimitedSteps
```

无步数上限。

#### `Rv32Cpu::Rv32Cpu`（方法）

```cpp
explicit Rv32Cpu(Rv32Memory& memory) noexcept : memory_(&memory)
```

绑定内存并构造 CPU（寄存器初值为 0，Pc 为 0）。

- 参数 `memory`：外部持有的内存模型，生命周期必须覆盖 CPU。
#### `Rv32Cpu::Reset`（方法）

```cpp
void Reset(UInt32 pc) noexcept
```

复位：清空全部寄存器、设置 Pc、步数归零。

- 参数 `pc`：新的程序计数器。
#### `Rv32Cpu::SetPc`（方法）

```cpp
void SetPc(UInt32 pc) noexcept
```

只复位 Pc（保留寄存器与步数），用于从陷阱处续跑。

- 参数 `pc`：新的程序计数器。
#### `Rv32Cpu::Pc`（方法）

```cpp
UInt32 Pc() const noexcept
```

当前程序计数器。

#### `Rv32Cpu::Steps`（方法）

```cpp
UInt64 Steps() const noexcept
```

自 Reset 以来执行的指令总数。

#### `Rv32Cpu::Reg`（方法）

```cpp
UInt32 Reg(UInt32 index) const noexcept
```

读寄存器；x0 恒为 0，越界编号按 5 位截断。

- 参数 `index`：寄存器编号。
- 返回：寄存器值。
#### `Rv32Cpu::SetReg`（方法）

```cpp
void SetReg(UInt32 index, UInt32 value) noexcept
```

写寄存器；对 x0 的写入被忽略。

- 参数 `index`：寄存器编号。
- 参数 `value`：要写入的值。
#### `Rv32Cpu::Memory`（方法）

```cpp
Rv32Memory& Memory() noexcept
```

绑定内存的引用。

#### `Rv32Cpu::Memory`（方法）

```cpp
const Rv32Memory& Memory() const noexcept
```

绑定内存的只读引用。

#### `Rv32Cpu::Step`（方法）

```cpp
bool Step(Rv32Trap& trap) noexcept
```

执行一条指令。

- 参数 `trap`：输出：遇到陷阱时填写现场。
- 返回：成功执行返回 true；遇到陷阱返回 false。
#### `Rv32Cpu::Run`（方法）

```cpp
Rv32Trap Run(UInt64 maxSteps = UnlimitedSteps) noexcept
```

连续执行直到陷阱或步数耗尽。

- 参数 `maxSteps`：本次最多执行多少条指令；0 表示不设上限。
- 返回：停机现场。
## ASL/Emulation/RiscV/Rv32Debugger.h

#### `Rv32DebugStopReason`（类型）

```cpp
enum class Rv32DebugStopReason : UInt8 {
```

调试停止原因。

#### `None`（枚举值）

```cpp
None = 0
```

未停止（单步成功）。

#### `Trap`（枚举值）

```cpp
Trap
```

CPU 遇到陷阱（ECALL/EBREAK/非法指令/取指未对齐）。

#### `Breakpoint`（枚举值）

```cpp
Breakpoint
```

命中断点。

#### `StepLimit`（枚举值）

```cpp
StepLimit
```

达到本次调用的步数上限。

#### `Rv32DebugStop`（类型）

```cpp
struct Rv32DebugStop final {
```

一次调试运行的结果。

#### `Rv32DebugStop::Reason`（字段）

```cpp
Rv32DebugStopReason Reason = Rv32DebugStopReason::None
```

停止原因。

#### `Rv32DebugStop::Trap`（字段）

```cpp
Rv32Trap Trap = {}
```

陷阱现场（Reason 为 Trap 时有效；其它原因时 Pc 为当前地址）。

#### `Rv32DebugStop::Steps`（字段）

```cpp
UInt64 Steps
```

本次调用实际执行的指令条数（陷阱指令不计入）。

#### `Rv32Debugger`（类型）

```cpp
class Rv32Debugger final {
```

RV32 断点调试器。

#### `Rv32Debugger::MaxBreakpoints`（字段）

```cpp
static constexpr UInt32 MaxBreakpoints = 32
```

断点表容量。

#### `Rv32Debugger::Rv32Debugger`（方法）

```cpp
explicit Rv32Debugger(Rv32Cpu& cpu) noexcept : cpu_(&cpu)
```

绑定 CPU。

- 参数 `cpu`：外部持有的解释器，生命周期必须覆盖调试器。
#### `Rv32Debugger::AddBreakpoint`（方法）

```cpp
bool AddBreakpoint(UInt32 address) noexcept
```

添加断点。

- 参数 `address`：指令地址。
- 返回：添加成功返回 true；重复或表满返回 false。
#### `Rv32Debugger::RemoveBreakpoint`（方法）

```cpp
bool RemoveBreakpoint(UInt32 address) noexcept
```

删除断点。

- 参数 `address`：指令地址。
- 返回：删除成功返回 true；不存在返回 false。
#### `Rv32Debugger::ClearBreakpoints`（方法）

```cpp
void ClearBreakpoints() noexcept
```

清空全部断点。

#### `Rv32Debugger::HasBreakpoint`（方法）

```cpp
bool HasBreakpoint(UInt32 address) const noexcept
```

查询某地址是否已登记断点。

- 参数 `address`：指令地址。
- 返回：已登记返回 true。
#### `Rv32Debugger::BreakpointCount`（方法）

```cpp
UInt32 BreakpointCount() const noexcept
```

当前断点数量。

#### `Rv32Debugger::BreakpointAt`（方法）

```cpp
UInt32 BreakpointAt(UInt32 index) const noexcept
```

取第 index 个断点地址（顺序不保证）。

- 参数 `index`：下标；越界返回 0。
- 返回：断点地址。
#### `Rv32Debugger::Step`（方法）

```cpp
Rv32DebugStop Step() noexcept
```

执行一条指令。

- 返回：单步结果：成功时 Reason 为 None、Steps 为 1。
#### `Rv32Debugger::Continue`（方法）

```cpp
Rv32DebugStop Continue(UInt64 maxSteps = 0) noexcept
```

连续执行直到陷阱、断点或步数上限。

- 参数 `maxSteps`：本次最多执行多少条指令；0 表示不设上限。
- 返回：停止现场。
#### `Rv32Debugger::RunTo`（方法）

```cpp
Rv32DebugStop RunTo(UInt32 address, UInt64 maxSteps = 0) noexcept
```

运行到指定地址（执行前检查），同时尊重已登记断点。

- 参数 `address`：目标指令地址。
- 参数 `maxSteps`：本次最多执行多少条指令；0 表示不设上限。
- 返回：停止现场。
#### `Rv32DebugStopReasonName`（方法）

```cpp
inline const char* Rv32DebugStopReasonName(Rv32DebugStopReason reason) noexcept
```

取调试停止原因的稳定名称。

- 参数 `reason`：停止原因。
- 返回：静态字符串。
## ASL/Emulation/RiscV/Rv32Disassembler.h

#### `Rv32Opcode`（类型）

```cpp
enum class Rv32Opcode : UInt8 {
```

RV32IM 指令种类；Illegal 表示该字不是合法指令。

#### `Illegal`（枚举值）

```cpp
Illegal = 0
```

未定义/非法编码。

#### `Lui`（枚举值）

```cpp
Lui
```

LUI：加载高 20 位立即数。

#### `Auipc`（枚举值）

```cpp
Auipc
```

AUIPC：当前 Pc 加高 20 位立即数。

#### `Jal`（枚举值）

```cpp
Jal
```

JAL：跳转并链接。

#### `Jalr`（枚举值）

```cpp
Jalr
```

JALR：寄存器间接跳转并链接。

#### `Beq`（枚举值）

```cpp
Beq
```

BEQ：相等分支。

#### `Bne`（枚举值）

```cpp
Bne
```

BNE：不等分支。

#### `Blt`（枚举值）

```cpp
Blt
```

BLT：有符号小于分支。

#### `Bge`（枚举值）

```cpp
Bge
```

BGE：有符号大于等于分支。

#### `Bltu`（枚举值）

```cpp
Bltu
```

BLTU：无符号小于分支。

#### `Bgeu`（枚举值）

```cpp
Bgeu
```

BGEU：无符号大于等于分支。

#### `Lb`（枚举值）

```cpp
Lb
```

LB：读字节并符号扩展。

#### `Lh`（枚举值）

```cpp
Lh
```

LH：读半字并符号扩展。

#### `Lw`（枚举值）

```cpp
Lw
```

LW：读字。

#### `Lbu`（枚举值）

```cpp
Lbu
```

LBU：读字节并零扩展。

#### `Lhu`（枚举值）

```cpp
Lhu
```

LHU：读半字并零扩展。

#### `Sb`（枚举值）

```cpp
Sb
```

SB：写字节。

#### `Sh`（枚举值）

```cpp
Sh
```

SH：写半字。

#### `Sw`（枚举值）

```cpp
Sw
```

SW：写字。

#### `Addi`（枚举值）

```cpp
Addi
```

ADDI：加立即数。

#### `Slti`（枚举值）

```cpp
Slti
```

SLTI：有符号小于立即数置 1。

#### `Sltiu`（枚举值）

```cpp
Sltiu
```

SLTIU：无符号小于立即数置 1。

#### `Xori`（枚举值）

```cpp
Xori
```

XORI：与立即数异或。

#### `Ori`（枚举值）

```cpp
Ori
```

ORI：与立即数按位或。

#### `Andi`（枚举值）

```cpp
Andi
```

ANDI：与立即数按位与。

#### `Slli`（枚举值）

```cpp
Slli
```

SLLI：立即数逻辑左移。

#### `Srli`（枚举值）

```cpp
Srli
```

SRLI：立即数逻辑右移。

#### `Srai`（枚举值）

```cpp
Srai
```

SRAI：立即数算术右移。

#### `Add`（枚举值）

```cpp
Add
```

ADD：寄存器相加。

#### `Sub`（枚举值）

```cpp
Sub
```

SUB：寄存器相减。

#### `Sll`（枚举值）

```cpp
Sll
```

SLL：寄存器逻辑左移。

#### `Slt`（枚举值）

```cpp
Slt
```

SLT：有符号比较置 1。

#### `Sltu`（枚举值）

```cpp
Sltu
```

SLTU：无符号比较置 1。

#### `Xor`（枚举值）

```cpp
Xor
```

XOR：按位异或。

#### `Srl`（枚举值）

```cpp
Srl
```

SRL：逻辑右移。

#### `Sra`（枚举值）

```cpp
Sra
```

SRA：算术右移。

#### `Or`（枚举值）

```cpp
Or
```

OR：按位或。

#### `And`（枚举值）

```cpp
And
```

AND：按位与。

#### `Mul`（枚举值）

```cpp
Mul
```

MUL：乘积低 32 位。

#### `Mulh`（枚举值）

```cpp
Mulh
```

MULH：有符号乘有符号的高 32 位。

#### `Mulhsu`（枚举值）

```cpp
Mulhsu
```

MULHSU：有符号乘无符号的高 32 位。

#### `Mulhu`（枚举值）

```cpp
Mulhu
```

MULHU：无符号乘无符号的高 32 位。

#### `Div`（枚举值）

```cpp
Div
```

DIV：有符号除法。

#### `Divu`（枚举值）

```cpp
Divu
```

DIVU：无符号除法。

#### `Rem`（枚举值）

```cpp
Rem
```

REM：有符号取余。

#### `Remu`（枚举值）

```cpp
Remu
```

REMU：无符号取余。

#### `Fence`（枚举值）

```cpp
Fence
```

FENCE：内存访问顺序。

#### `FenceI`（枚举值）

```cpp
FenceI
```

FENCE.I：指令流同步。

#### `Ecall`（枚举值）

```cpp
Ecall
```

ECALL：环境调用。

#### `Ebreak`（枚举值）

```cpp
Ebreak
```

EBREAK：断点。

#### `Rv32DecodedInstruction`（类型）

```cpp
struct Rv32DecodedInstruction final {
```

一次反汇编的结果字段。

#### `Rv32DecodedInstruction::Op`（字段）

```cpp
Rv32Opcode Op = Rv32Opcode::Illegal
```

指令种类；非法编码为 Illegal。

#### `Rv32DecodedInstruction::Rd`（字段）

```cpp
UInt32 Rd
```

目的寄存器编号（原始 5 位字段，未做 x0 特判）。

#### `Rv32DecodedInstruction::Rs1`（字段）

```cpp
UInt32 Rs1
```

第一源寄存器编号（原始 5 位字段）。

#### `Rv32DecodedInstruction::Rs2`（字段）

```cpp
UInt32 Rs2
```

第二源寄存器编号（原始 5 位字段；移位立即数指令里是移位量）。

#### `Rv32DecodedInstruction::Immediate`（字段）

```cpp
UInt32 Immediate
```

立即数：I/S 型为符号扩展后的 12 位值；B/J 型为符号扩展后的字节偏移； LUI/AUIPC 为已左移 12 位的 20 位值；移位立即数为 0..31 的移位量； 非法指令为 0。

#### `Rv32DecodedInstruction::Word`（字段）

```cpp
UInt32 Word
```

原始 32 位指令字。

#### `SignExtend`（方法）

```cpp
constexpr UInt32 SignExtend(UInt32 bits, UInt32 width) noexcept
```

把无符号位段按给定位宽做符号扩展。

- 参数 `bits`：原始位段（低 width 位有效）。
- 参数 `width`：位宽（1..32）。
- 返回：符号扩展后的 32 位值。
#### `ImmediateI`（方法）

```cpp
constexpr UInt32 ImmediateI(UInt32 word) noexcept
```

I 型立即数（符号扩展 12 位）。

#### `ImmediateS`（方法）

```cpp
constexpr UInt32 ImmediateS(UInt32 word) noexcept
```

S 型立即数（符号扩展 12 位）。

#### `ImmediateB`（方法）

```cpp
constexpr UInt32 ImmediateB(UInt32 word) noexcept
```

B 型立即数（符号扩展 13 位，最低位恒 0）。

#### `ImmediateJ`（方法）

```cpp
constexpr UInt32 ImmediateJ(UInt32 word) noexcept
```

J 型立即数（符号扩展 21 位，最低位恒 0）。

#### `Disassemble`（方法）

```cpp
inline bool Disassemble(UInt32 word, Rv32DecodedInstruction& decoded) noexcept
```

反汇编一个 32 位指令字。

- 参数 `word`：待解释的指令字。
- 参数 `decoded`：输出：Op 一定被填写；非法时 Op 为 Illegal。
- 返回：合法指令返回 true；未定义编码返回 false。
#### `Mnemonic`（方法）

```cpp
inline const char* Mnemonic(Rv32Opcode op) noexcept
```

取指令种类的助记符（静态字符串，不做分配）。

- 参数 `op`：指令种类。
- 返回：大写助记符；Illegal 返回 "ILLEGAL"。
## ASL/Emulation/RiscV/Rv32Dominance.h

#### `Rv32DominanceError`（类型）

```cpp
enum class Rv32DominanceError : UInt8 {
```

支配分析的错误码（数值稳定，与向量表共用）。

#### `None`（枚举值）

```cpp
None = 0
```

构建成功。

#### `InvalidArgument`（枚举值）

```cpp
InvalidArgument = 1
```

空指针、零块数，或入口下标越界。

#### `TooManyBlocks`（枚举值）

```cpp
TooManyBlocks = 2
```

块数超过模板参数指定的容量。

#### `TooManyPredecessors`（枚举值）

```cpp
TooManyPredecessors = 3
```

前驱总数超过模板参数指定的容量。

#### `Rv32DominanceErrorName`（方法）

```cpp
inline const char* Rv32DominanceErrorName(Rv32DominanceError error) noexcept
```

取支配分析错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
#### `Rv32Dominance`（类型）

```cpp
class Rv32Dominance final {
```

RV32IM 支配关系与自然循环分析器。

- 类型参数 `BlockCapacity`：块数上限。
- 类型参数 `PredecessorCapacity`：前驱表容量（每条可达边贡献一项）。
#### `Rv32Dominance::Rv32Dominance`（方法）

```cpp
Rv32Dominance() noexcept
```

默认构造：空分析。

#### `Rv32Dominance::Build`（方法）

```cpp
Rv32DominanceError Build(const Rv32CfgBlock* blocks, UInt32 blockCount, UInt32 entryBlock = 0) noexcept
```

构建支配关系；重复调用会完全重置上一次的结果。

- 参数 `blocks`：基本块数组（通常来自 `Rv32ControlFlow::Blocks()`）。
- 参数 `blockCount`：块数。
- 参数 `entryBlock`：入口块下标。
- 返回：`None` 表示成功。
#### `Rv32Dominance::Error`（方法）

```cpp
Rv32DominanceError Error() const noexcept
```

最近一次构建的错误码。

#### `Rv32Dominance::BlockCount`（方法）

```cpp
UInt32 BlockCount() const noexcept
```

块数（失败时为 0）。

#### `Rv32Dominance::ReachableCount`（方法）

```cpp
UInt32 ReachableCount() const noexcept
```

从入口可达的块数。

#### `Rv32Dominance::EntryBlock`（方法）

```cpp
UInt32 EntryBlock() const noexcept
```

入口块下标（失败时为 0）。

#### `Rv32Dominance::BackEdgeCount`（方法）

```cpp
UInt32 BackEdgeCount() const noexcept
```

自然循环回边数量（v 支配 u 的边 u -> v）。

#### `Rv32Dominance::LoopCount`（方法）

```cpp
UInt32 LoopCount() const noexcept
```

自然循环数量（按循环头去重）。

#### `Rv32Dominance::IsReachable`（方法）

```cpp
bool IsReachable(UInt32 block) const noexcept
```

块是否从入口可达。

- 参数 `block`：块下标。
- 返回：可达返回 true；越界返回 false。
#### `Rv32Dominance::ImmediateDominator`（方法）

```cpp
UInt32 ImmediateDominator(UInt32 block) const noexcept
```

取直接支配者。

- 参数 `block`：块下标。
- 返回：idom 下标；入口、不可达块或越界均返回 `Rv32InvalidBlock`。
#### `Rv32Dominance::IsDominator`（方法）

```cpp
bool IsDominator(UInt32 dominator, UInt32 block) const noexcept
```

判断一个块是否支配另一个块（含相等）。

- 参数 `dominator`：候选支配者。
- 参数 `block`：被判断的块。
- 返回：支配或相等返回 true；任一不可达返回 false。
#### `Rv32Dominance::DominatorDepth`（方法）

```cpp
UInt32 DominatorDepth(UInt32 block) const noexcept
```

严格支配者链长度（入口为 0）。

- 参数 `block`：块下标。
- 返回：不可达或越界返回 0。
#### `Rv32Dominance::DominatorTreeParent`（方法）

```cpp
UInt32 DominatorTreeParent(UInt32 block) const noexcept
```

支配树中一个块的父节点（即直接支配者）。

- 参数 `block`：块下标。
- 返回：入口、不可达块或越界均返回 `Rv32InvalidBlock`。
#### `Rv32Dominance::DominatorTreeChildCount`（方法）

```cpp
UInt32 DominatorTreeChildCount(UInt32 block) const noexcept
```

支配树中一个块的孩子数。

- 参数 `block`：块下标。
- 返回：不可达或越界返回 0。
#### `Rv32Dominance::DominatorTreeChild`（方法）

```cpp
UInt32 DominatorTreeChild(UInt32 block, UInt32 index) const noexcept
```

按序号取支配树中的一个孩子。

- 参数 `block`：父块下标。
- 参数 `index`：孩子序号，须小于 `DominatorTreeChildCount(block)`。
- 返回：孩子块下标；越界返回 `Rv32InvalidBlock`。
#### `Rv32Dominance::LoopHeader`（方法）

```cpp
UInt32 LoopHeader(UInt32 index) const noexcept
```

第 `index` 个自然循环的循环头。

- 参数 `index`：循环下标，须小于 `LoopCount()`。
- 返回：循环头块下标；越界返回 `Rv32InvalidBlock`。
#### `Rv32Dominance::LoopSize`（方法）

```cpp
UInt32 LoopSize(UInt32 index) const noexcept
```

第 `index` 个自然循环的块数。

- 参数 `index`：循环下标。
- 返回：成员个数；越界返回 0。
#### `Rv32Dominance::LoopDepth`（方法）

```cpp
UInt32 LoopDepth(UInt32 block) const noexcept
```

一个块被多少个自然循环包含（循环嵌套深度）。

- 参数 `block`：块下标。
- 返回：包含它的循环数；不可达或越界返回 0。
#### `Rv32Dominance::LoopContains`（方法）

```cpp
bool LoopContains(UInt32 loop, UInt32 block) const noexcept
```

判断某个循环是否包含某个块。

- 参数 `loop`：循环下标。
- 参数 `block`：块下标。
- 返回：包含返回 true；越界返回 false。
## ASL/Emulation/RiscV/Rv32ElfLoader.h

#### `Rv32ElfError`（类型）

```cpp
enum class Rv32ElfError : UInt8 {
```

ELF 装载错误码。

#### `None`（枚举值）

```cpp
None = 0
```

解析/装载成功。

#### `BufferTooSmall`（枚举值）

```cpp
BufferTooSmall
```

缓冲区小于 52 字节的 ELF 头。

#### `BadMagic`（枚举值）

```cpp
BadMagic
```

文件魔数不是 0x7F 'E' 'L' 'F'。

#### `NotElf32`（枚举值）

```cpp
NotElf32
```

不是 32 位 ELF（EI_CLASS 不等于 1）。

#### `NotLittleEndian`（枚举值）

```cpp
NotLittleEndian
```

不是小端 ELF（EI_DATA 不等于 1）。

#### `BadIdentVersion`（枚举值）

```cpp
BadIdentVersion
```

EI_VERSION 不等于 EV_CURRENT（1）。

#### `BadFileType`（枚举值）

```cpp
BadFileType
```

e_type 不是 ET_EXEC（2）或 ET_DYN（3）。

#### `BadMachine`（枚举值）

```cpp
BadMachine
```

e_machine 不是 EM_RISCV（243）。

#### `BadVersion`（枚举值）

```cpp
BadVersion
```

e_version 不等于 1。

#### `BadHeaderSize`（枚举值）

```cpp
BadHeaderSize
```

e_ehsize 不等于 52。

#### `BadProgramHeaderSize`（枚举值）

```cpp
BadProgramHeaderSize
```

存在程序头时 e_phentsize 不等于 32。

#### `TooManySegments`（枚举值）

```cpp
TooManySegments
```

PT_LOAD 段数超过 16 个上限。

#### `ProgramHeaderTableOutOfRange`（枚举值）

```cpp
ProgramHeaderTableOutOfRange
```

程序头表区间超出文件缓冲区。

#### `SegmentFileSizeExceedsMemory`（枚举值）

```cpp
SegmentFileSizeExceedsMemory
```

某个 PT_LOAD 的 p_filesz 大于 p_memsz。

#### `SegmentDataOutOfRange`（枚举值）

```cpp
SegmentDataOutOfRange
```

某个 PT_LOAD 的文件区间超出文件缓冲区。

#### `SegmentAddressOverflow`（枚举值）

```cpp
SegmentAddressOverflow
```

某个 PT_LOAD 的虚拟地址加内存长度超过 2^32。

#### `NotParsed`（枚举值）

```cpp
NotParsed
```

装载时提供的镜像未成功解析（Data 为空）。

#### `Rv32ElfSegment`（类型）

```cpp
struct Rv32ElfSegment final {
```

一个 PT_LOAD 程序段的几何信息（均为文件中的原始字段）。

#### `Rv32ElfSegment::VirtualAddress`（字段）

```cpp
UInt32 VirtualAddress
```

段在 32 位地址空间中的虚拟地址。

#### `Rv32ElfSegment::FileOffset`（字段）

```cpp
UInt32 FileOffset
```

段在文件中的起始偏移。

#### `Rv32ElfSegment::FileSize`（字段）

```cpp
UInt32 FileSize
```

段在文件中占用的字节数（p_filesz）。

#### `Rv32ElfSegment::MemorySize`（字段）

```cpp
UInt32 MemorySize
```

段在内存中占用的字节数（p_memsz，超出 FileSize 的部分为 BSS）。

#### `Rv32ElfSegment::Flags`（字段）

```cpp
UInt32 Flags
```

段标志（p_flags：1 可执行、2 可写、4 可读）。

#### `Rv32ElfImage`（类型）

```cpp
class Rv32ElfImage final {
```

解析后的 ELF 映像视图；Data 指向调用方持有的文件缓冲区。

#### `Rv32ElfImage::MaxSegments`（字段）

```cpp
static constexpr UInt32 MaxSegments = 16
```

最多支持的 PT_LOAD 段数。

#### `Rv32ElfImage::Elf32HeaderSize`（字段）

```cpp
static constexpr UInt32 Elf32HeaderSize = 52
```

ELF32 文件头长度。

#### `Rv32ElfImage::Elf32ProgramHeaderSize`（字段）

```cpp
static constexpr UInt32 Elf32ProgramHeaderSize = 32
```

ELF32 程序头长度。

#### `Rv32ElfImage::RiscVMachine`（字段）

```cpp
static constexpr UInt16 RiscVMachine = 243
```

RISC-V 的 e_machine 值。

#### `Rv32ElfImage::Data`（字段）

```cpp
const UInt8* Data = nullptr
```

文件缓冲区起始地址（不持有所有权，必须覆盖镜像生命周期）。

#### `Rv32ElfImage::DataSize`（字段）

```cpp
SizeType DataSize
```

文件缓冲区字节数。

#### `Rv32ElfImage::Entry`（字段）

```cpp
UInt32 Entry
```

程序入口虚拟地址（e_entry）。

#### `Rv32ElfImage::SegmentCount`（字段）

```cpp
UInt32 SegmentCount
```

已解析的 PT_LOAD 段数。

#### `Rv32ElfImage::Segments`（字段）

```cpp
Rv32ElfSegment Segments[MaxSegments] = {}
```

PT_LOAD 段数组（前 SegmentCount 项有效）。

#### `Rv32ElfImage::Clear`（方法）

```cpp
void Clear() noexcept
```

清空视图，回到"未解析"状态。

#### `Rv32ElfImage::IsParsed`（方法）

```cpp
bool IsParsed() const noexcept
```

是否已经成功解析过。

#### `Read16`（方法）

```cpp
inline UInt16 Read16(const UInt8* data, SizeType offset) noexcept
```

按小端读取 16 位值。

#### `Read32`（方法）

```cpp
inline UInt32 Read32(const UInt8* data, SizeType offset) noexcept
```

按小端读取 32 位值。

#### `Parse`（方法）

```cpp
inline Rv32ElfError Parse(const UInt8* data, SizeType size, Rv32ElfImage& image) noexcept
```

解析一个 32 位小端 RISC-V ELF 映像。

- 参数 `data`：文件缓冲区起始地址。
- 参数 `size`：文件字节数。
- 参数 `image`：输出：成功时填写入口与 PT_LOAD 段；失败时被清空。
- 返回：错误码；成功为 None。
#### `Load`（方法）

```cpp
inline Rv32ElfError Load(const Rv32ElfImage& image, Rv32Memory& memory) noexcept
```

把已解析的 ELF 映像装载进 RV32 内存（文件数据 + BSS 清零）。

- 参数 `image`：由 Parse 成功填写的映像；其 Data 必须仍然有效。
- 参数 `memory`：目标内存模型。
- 返回：错误码；成功为 None。
#### `Rv32ElfErrorName`（方法）

```cpp
inline const char* Rv32ElfErrorName(Rv32ElfError error) noexcept
```

取错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
## ASL/Emulation/RiscV/Rv32ElfWriter.h

#### `Rv32ElfWriteError`（类型）

```cpp
enum class Rv32ElfWriteError : UInt8 {
```

ELF 写出错误码。

#### `None`（枚举值）

```cpp
None = 0
```

写出成功。

#### `NullOutput`（枚举值）

```cpp
NullOutput
```

输出缓冲区为空指针。

#### `NoSegments`（枚举值）

```cpp
NoSegments
```

没有提供任何程序段。

#### `TooManySegments`（枚举值）

```cpp
TooManySegments
```

程序段数超过 16 个上限。

#### `SegmentFileSizeExceedsMemory`（枚举值）

```cpp
SegmentFileSizeExceedsMemory
```

某个段的 FileSize 大于 MemorySize。

#### `SegmentAddressOverflow`（枚举值）

```cpp
SegmentAddressOverflow
```

某个段的虚拟地址加内存长度超过 2^32。

#### `NullSegmentData`（枚举值）

```cpp
NullSegmentData
```

某个段带文件数据但 Data 为空指针。

#### `UnalignedEntry`（枚举值）

```cpp
UnalignedEntry
```

入口地址不是 4 字节对齐。

#### `UnalignedLoadAddress`（枚举值）

```cpp
UnalignedLoadAddress
```

代码段装载地址不是 4 字节对齐。

#### `OutputTooSmall`（枚举值）

```cpp
OutputTooSmall
```

输出缓冲区容量不足。

#### `Rv32ElfWriteSegment`（类型）

```cpp
struct Rv32ElfWriteSegment final {
```

一个待写出的 PT_LOAD 段的描述。

#### `Rv32ElfWriteSegment::VirtualAddress`（字段）

```cpp
UInt32 VirtualAddress
```

段虚拟地址。

#### `Rv32ElfWriteSegment::Flags`（字段）

```cpp
UInt32 Flags = 7
```

段标志（1 可执行、2 可写、4 可读）。

#### `Rv32ElfWriteSegment::Data`（字段）

```cpp
const UInt8* Data = nullptr
```

文件内数据起始地址；FileSize 为 0 时可为空。

#### `Rv32ElfWriteSegment::FileSize`（字段）

```cpp
UInt32 FileSize
```

文件内字节数（p_filesz）。

#### `Rv32ElfWriteSegment::MemorySize`（字段）

```cpp
UInt32 MemorySize
```

内存内字节数（p_memsz，须不小于 FileSize）。

#### `Elf32HeaderSize`（字段）

```cpp
inline constexpr UInt32 Elf32HeaderSize = 52
```

ELF32 文件头长度。

#### `Elf32ProgramHeaderSize`（字段）

```cpp
inline constexpr UInt32 Elf32ProgramHeaderSize = 32
```

ELF32 程序头长度。

#### `MaxSegments`（字段）

```cpp
inline constexpr UInt32 MaxSegments = 16
```

最多支持的程序段数（与装载器一致）。

#### `RiscVMachine`（字段）

```cpp
inline constexpr UInt16 RiscVMachine = 243
```

RISC-V 的 e_machine 值。

#### `SegmentAlignment`（字段）

```cpp
inline constexpr UInt32 SegmentAlignment = 4
```

4 字节对齐。

#### `AlignUp`（方法）

```cpp
inline UInt32 AlignUp(UInt32 value) noexcept
```

向上对齐到 4 字节。

#### `Put16`（方法）

```cpp
inline void Put16(UInt8* output, UInt32 offset, UInt16 value) noexcept
```

按小端写 16 位。

#### `Put32`（方法）

```cpp
inline void Put32(UInt8* output, UInt32 offset, UInt32 value) noexcept
```

按小端写 32 位。

#### `WriteScaffold`（方法）

```cpp
inline void WriteScaffold(UInt8* output, const Rv32ElfWriteSegment* segments, const UInt32* fileOffsets, UInt32 count, UInt32 entry) noexcept
```

写 ELF 头与程序头表（不含段数据）。

#### `WriteElf32`（方法）

```cpp
inline Rv32ElfWriteError WriteElf32(const Rv32ElfWriteSegment* segments, UInt32 count, UInt32 entry, UInt8* output, SizeType capacity, SizeType& written) noexcept
```

把若干内存段写成 32 位小端 RISC-V ELF（ET_EXEC）。

- 参数 `segments`：段描述数组（每段数据按调用方给定字节原样写入）。
- 参数 `count`：段数（1..16）。
- 参数 `entry`：入口虚拟地址（4 字节对齐）。
- 参数 `output`：调用方输出缓冲区。
- 参数 `capacity`：输出缓冲区字节数。
- 参数 `written`：输出：成功时写出的字节数；失败时为 0。
- 返回：错误码；成功为 None。
#### `WriteExecutable`（方法）

```cpp
inline Rv32ElfWriteError WriteExecutable(const UInt32* words, SizeType wordCount, UInt32 loadAddress, UInt32 entry, UInt8* output, SizeType capacity, SizeType& written) noexcept
```

把一段 32 位指令字序列写成单段可执行 ELF（R+X，FileSize = MemorySize）。

- 参数 `words`：指令字数组。
- 参数 `wordCount`：指令条数。
- 参数 `loadAddress`：代码段虚拟地址（4 字节对齐）。
- 参数 `entry`：入口虚拟地址（4 字节对齐，通常等于 loadAddress）。
- 参数 `output`：调用方输出缓冲区。
- 参数 `capacity`：输出缓冲区字节数。
- 参数 `written`：输出：成功时写出的字节数；失败时为 0。
- 返回：错误码；成功为 None。
#### `Rv32ElfWriteErrorName`（方法）

```cpp
inline const char* Rv32ElfWriteErrorName(Rv32ElfWriteError error) noexcept
```

取写出错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
## ASL/Emulation/RiscV/Rv32Encoder.h

#### `R`（方法）

```cpp
constexpr UInt32 R(UInt32 funct7, UInt32 rs2, UInt32 rs1, UInt32 funct3, UInt32 rd, UInt32 opcode) noexcept
```

R 型指令编码。

- 参数 `funct7`：高 7 位功能码。
- 参数 `rs2`：第二源寄存器。
- 参数 `rs1`：第一源寄存器。
- 参数 `funct3`：3 位功能码。
- 参数 `rd`：目的寄存器。
- 参数 `opcode`：7 位主操作码。
- 返回：32 位指令字。
#### `I`（方法）

```cpp
constexpr UInt32 I(UInt32 immediate, UInt32 rs1, UInt32 funct3, UInt32 rd, UInt32 opcode) noexcept
```

I 型指令编码（12 位有符号立即数）。

- 参数 `immediate`：12 位立即数（低 12 位有效）。
- 参数 `rs1`：源寄存器。
- 参数 `funct3`：3 位功能码。
- 参数 `rd`：目的寄存器。
- 参数 `opcode`：7 位主操作码。
- 返回：32 位指令字。
#### `S`（方法）

```cpp
constexpr UInt32 S(UInt32 immediate, UInt32 rs2, UInt32 rs1, UInt32 funct3, UInt32 opcode) noexcept
```

S 型指令编码（12 位有符号立即数）。

- 参数 `immediate`：12 位立即数。
- 参数 `rs2`：第二源寄存器。
- 参数 `rs1`：第一源寄存器。
- 参数 `funct3`：3 位功能码。
- 参数 `opcode`：7 位主操作码。
- 返回：32 位指令字。
#### `B`（方法）

```cpp
constexpr UInt32 B(UInt32 immediate, UInt32 rs2, UInt32 rs1, UInt32 funct3, UInt32 opcode) noexcept
```

B 型指令编码（13 位有符号、2 字节对齐的立即数）。

- 参数 `immediate`：字节偏移，必须是 2 的倍数。
- 参数 `rs2`：第二源寄存器。
- 参数 `rs1`：第一源寄存器。
- 参数 `funct3`：3 位功能码。
- 参数 `opcode`：7 位主操作码。
- 返回：32 位指令字。
#### `U`（方法）

```cpp
constexpr UInt32 U(UInt32 immediateBits, UInt32 rd, UInt32 opcode) noexcept
```

U 型指令编码（高 20 位立即数）。

- 参数 `immediateBits`：已经左移过 12 位的 20 位立即数（低 12 位忽略）。
- 参数 `rd`：目的寄存器。
- 参数 `opcode`：7 位主操作码。
- 返回：32 位指令字。
#### `J`（方法）

```cpp
constexpr UInt32 J(UInt32 immediate, UInt32 rd, UInt32 opcode) noexcept
```

J 型指令编码（21 位有符号、2 字节对齐的立即数）。

- 参数 `immediate`：字节偏移，必须是 2 的倍数。
- 参数 `rd`：目的寄存器。
- 参数 `opcode`：7 位主操作码。
- 返回：32 位指令字。
#### `Lui`（方法）

```cpp
constexpr UInt32 Lui(UInt32 rd, UInt32 immediate20) noexcept
```

LUI：rd = imm20 左移 12 位。

#### `Auipc`（方法）

```cpp
constexpr UInt32 Auipc(UInt32 rd, UInt32 immediate20) noexcept
```

AUIPC：rd = pc 加 imm20 左移 12 位。

#### `Jal`（方法）

```cpp
constexpr UInt32 Jal(UInt32 rd, UInt32 offset) noexcept
```

JAL：跳转并链接。

#### `Jalr`（方法）

```cpp
constexpr UInt32 Jalr(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept
```

JALR：寄存器间接跳转并链接。

#### `Beq`（方法）

```cpp
constexpr UInt32 Beq(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept
```

BEQ：相等时分支。

#### `Bne`（方法）

```cpp
constexpr UInt32 Bne(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept
```

BNE：不等时分支。

#### `Blt`（方法）

```cpp
constexpr UInt32 Blt(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept
```

BLT：有符号小于时分支。

#### `Bge`（方法）

```cpp
constexpr UInt32 Bge(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept
```

BGE：有符号大于等于时分支。

#### `Bltu`（方法）

```cpp
constexpr UInt32 Bltu(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept
```

BLTU：无符号小于时分支。

#### `Bgeu`（方法）

```cpp
constexpr UInt32 Bgeu(UInt32 rs1, UInt32 rs2, UInt32 offset) noexcept
```

BGEU：无符号大于等于时分支。

#### `Lb`（方法）

```cpp
constexpr UInt32 Lb(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept
```

LB：读字节并符号扩展。

#### `Lh`（方法）

```cpp
constexpr UInt32 Lh(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept
```

LH：读半字并符号扩展。

#### `Lw`（方法）

```cpp
constexpr UInt32 Lw(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept
```

LW：读字。

#### `Lbu`（方法）

```cpp
constexpr UInt32 Lbu(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept
```

LBU：读字节并零扩展。

#### `Lhu`（方法）

```cpp
constexpr UInt32 Lhu(UInt32 rd, UInt32 rs1, UInt32 offset) noexcept
```

LHU：读半字并零扩展。

#### `Sb`（方法）

```cpp
constexpr UInt32 Sb(UInt32 rs2, UInt32 rs1, UInt32 offset) noexcept
```

SB：写字节。

#### `Sh`（方法）

```cpp
constexpr UInt32 Sh(UInt32 rs2, UInt32 rs1, UInt32 offset) noexcept
```

SH：写半字。

#### `Sw`（方法）

```cpp
constexpr UInt32 Sw(UInt32 rs2, UInt32 rs1, UInt32 offset) noexcept
```

SW：写字。

#### `Addi`（方法）

```cpp
constexpr UInt32 Addi(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept
```

ADDI：rd = rs1 + imm。

#### `Slti`（方法）

```cpp
constexpr UInt32 Slti(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept
```

SLTI：有符号小于立即数时置 1。

#### `Sltiu`（方法）

```cpp
constexpr UInt32 Sltiu(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept
```

SLTIU：无符号小于立即数时置 1。

#### `Xori`（方法）

```cpp
constexpr UInt32 Xori(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept
```

XORI：rd = rs1 异或 imm。

#### `Ori`（方法）

```cpp
constexpr UInt32 Ori(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept
```

ORI：rd = rs1 或 imm。

#### `Andi`（方法）

```cpp
constexpr UInt32 Andi(UInt32 rd, UInt32 rs1, UInt32 immediate) noexcept
```

ANDI：rd = rs1 与 imm。

#### `Slli`（方法）

```cpp
constexpr UInt32 Slli(UInt32 rd, UInt32 rs1, UInt32 shift) noexcept
```

SLLI：逻辑左移（移位量 0..31）。

#### `Srli`（方法）

```cpp
constexpr UInt32 Srli(UInt32 rd, UInt32 rs1, UInt32 shift) noexcept
```

SRLI：逻辑右移（移位量 0..31）。

#### `Srai`（方法）

```cpp
constexpr UInt32 Srai(UInt32 rd, UInt32 rs1, UInt32 shift) noexcept
```

SRAI：算术右移（移位量 0..31）。

#### `Add`（方法）

```cpp
constexpr UInt32 Add(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

ADD：rd = rs1 + rs2。

#### `Sub`（方法）

```cpp
constexpr UInt32 Sub(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

SUB：rd = rs1 - rs2。

#### `Sll`（方法）

```cpp
constexpr UInt32 Sll(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

SLL：rd = rs1 逻辑左移 rs2 低 5 位。

#### `Slt`（方法）

```cpp
constexpr UInt32 Slt(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

SLT：有符号小于置 1。

#### `Sltu`（方法）

```cpp
constexpr UInt32 Sltu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

SLTU：无符号小于置 1。

#### `Xor`（方法）

```cpp
constexpr UInt32 Xor(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

XOR：按位异或。

#### `Srl`（方法）

```cpp
constexpr UInt32 Srl(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

SRL：逻辑右移。

#### `Sra`（方法）

```cpp
constexpr UInt32 Sra(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

SRA：算术右移。

#### `Or`（方法）

```cpp
constexpr UInt32 Or(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

OR：按位或。

#### `And`（方法）

```cpp
constexpr UInt32 And(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

AND：按位与。

#### `Mul`（方法）

```cpp
constexpr UInt32 Mul(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

MUL：乘积低 32 位。

#### `Mulh`（方法）

```cpp
constexpr UInt32 Mulh(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

MULH：有符号乘有符号的高 32 位。

#### `Mulhsu`（方法）

```cpp
constexpr UInt32 Mulhsu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

MULHSU：有符号乘无符号的高 32 位。

#### `Mulhu`（方法）

```cpp
constexpr UInt32 Mulhu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

MULHU：无符号乘无符号的高 32 位。

#### `Div`（方法）

```cpp
constexpr UInt32 Div(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

DIV：有符号除法（除零得 -1，溢出得被除数）。

#### `Divu`（方法）

```cpp
constexpr UInt32 Divu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

DIVU：无符号除法（除零得 0xFFFFFFFF）。

#### `Rem`（方法）

```cpp
constexpr UInt32 Rem(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

REM：有符号取余（除零得被除数，溢出得 0）。

#### `Remu`（方法）

```cpp
constexpr UInt32 Remu(UInt32 rd, UInt32 rs1, UInt32 rs2) noexcept
```

REMU：无符号取余（除零得被除数）。

#### `Fence`（方法）

```cpp
constexpr UInt32 Fence() noexcept
```

FENCE：内存访问顺序（本模拟器视为空操作）。

#### `FenceI`（方法）

```cpp
constexpr UInt32 FenceI() noexcept
```

FENCE.I：指令流同步（本模拟器视为空操作）。

#### `Ecall`（方法）

```cpp
constexpr UInt32 Ecall() noexcept
```

ECALL：环境调用，模拟器停机并返回 Ecall 陷阱。

#### `Ebreak`（方法）

```cpp
constexpr UInt32 Ebreak() noexcept
```

EBREAK：断点，模拟器停机并返回 Breakpoint 陷阱。

## ASL/Emulation/RiscV/Rv32ExprCompiler.h

#### `Rv32ExprError`（类型）

```cpp
enum class Rv32ExprError : UInt8 {
```

表达式编译错误码（数值稳定，供向量表与名称函数使用）。

#### `None`（枚举值）

```cpp
None = 0
```

编译成功。

#### `EmptyExpression`（枚举值）

```cpp
EmptyExpression
```

输入为空或只有空白。

#### `BadCharacter`（枚举值）

```cpp
BadCharacter
```

出现了不属于本语法的字符（如 `@`、`.`、`!`）。

#### `UnexpectedToken`（枚举值）

```cpp
UnexpectedToken
```

在需要操作数或运算符的位置遇到了不合适的 token。

#### `UnbalancedParenthesis`（枚举值）

```cpp
UnbalancedParenthesis
```

括号不配对：多了右括号，或到文本末尾仍缺右括号。

#### `UnknownVariable`（枚举值）

```cpp
UnknownVariable
```

表达式引用了 `names` 中不存在的变量名。

#### `TooManyVariables`（枚举值）

```cpp
TooManyVariables
```

变量个数超过 8 个（对应寄存器 x18..x25）。

#### `TooComplex`（枚举值）

```cpp
TooComplex
```

嵌套过深或临时寄存器池（x5..x9）耗尽。

#### `OutputTooSmall`（枚举值）

```cpp
OutputTooSmall
```

调用方输出缓冲区容不下生成的机器码。

#### `MaxVariables`（字段）

```cpp
inline constexpr UInt32 MaxVariables = 8
```

变量个数上限（x18..x25）。

#### `MaxDepth`（字段）

```cpp
inline constexpr UInt32 MaxDepth = 32
```

递归嵌套层数上限，防止畸形输入打爆宿主栈。

#### `ResultRegister`（字段）

```cpp
inline constexpr UInt32 ResultRegister = 10
```

结果寄存器编号（a0 / x10）。

#### `FirstVariableRegister`（字段）

```cpp
inline constexpr UInt32 FirstVariableRegister = 18
```

第一个变量寄存器编号（s2 / x18）。

#### `FirstTemporaryRegister`（字段）

```cpp
inline constexpr UInt32 FirstTemporaryRegister = 5
```

第一个临时寄存器编号（t0 / x5）。

#### `TemporaryCount`（字段）

```cpp
inline constexpr UInt32 TemporaryCount = 5
```

临时寄存器个数（t0..t4）。

#### `IsSpace`（方法）

```cpp
inline bool IsSpace(char ch) noexcept
```

是否为空白字符。

- 参数 `ch`：待判定字符。
- 返回：是空白时为真。
#### `IsDigit`（方法）

```cpp
inline bool IsDigit(char ch) noexcept
```

是否为十进制数字。

- 参数 `ch`：待判定字符。
- 返回：是数字时为真。
#### `IsIdentifierStart`（方法）

```cpp
inline bool IsIdentifierStart(char ch) noexcept
```

是否为标识符首字符（字母或下划线）。

- 参数 `ch`：待判定字符。
- 返回：可作为标识符首字符时为真。
#### `IsIdentifierChar`（方法）

```cpp
inline bool IsIdentifierChar(char ch) noexcept
```

是否为标识符后续字符（字母、数字或下划线）。

- 参数 `ch`：待判定字符。
- 返回：可作为标识符后续字符时为真。
#### `HexDigit`（方法）

```cpp
inline int HexDigit(char ch) noexcept
```

十六进制数字字符的数值。

- 参数 `ch`：待判定字符。
- 返回：0..15；不是十六进制数字时返回 -1。
#### `IsOperatorChar`（方法）

```cpp
inline bool IsOperatorChar(char ch) noexcept
```

是否为本语法中的运算符字符。

- 参数 `ch`：待判定字符。
- 返回：属运算符字符集时为真。
#### `IsRecognizedChar`（方法）

```cpp
inline bool IsRecognizedChar(char ch) noexcept
```

本语法中可能出现的所有字符（用于区分"错位 token"与"非法字符"）。

- 参数 `ch`：待判定字符。
- 返回：属于本语法字符集时为真。
#### `BinaryOp`（类型）

```cpp
enum class BinaryOp : UInt8 {
```

二元运算符种类。

#### `Add`（枚举值）

```cpp
Add
```

加法。

#### `Subtract`（枚举值）

```cpp
Subtract
```

减法。

#### `Multiply`（枚举值）

```cpp
Multiply
```

乘法。

#### `Divide`（枚举值）

```cpp
Divide
```

有符号除法。

#### `Remainder`（枚举值）

```cpp
Remainder
```

有符号取余。

#### `And`（枚举值）

```cpp
And
```

按位与。

#### `Or`（枚举值）

```cpp
Or
```

按位或。

#### `Xor`（枚举值）

```cpp
Xor
```

按位异或。

#### `ShiftLeft`（枚举值）

```cpp
ShiftLeft
```

逻辑左移。

#### `ShiftRight`（枚举值）

```cpp
ShiftRight
```

逻辑右移。

#### `Compiler`（类型）

```cpp
struct Compiler final {
```

一次编译的完整状态（递归下降 + 直接编码）。

#### `Compiler::Text`（字段）

```cpp
const char* Text = nullptr
```

输入文本（不要求以 0 结尾）。

#### `Compiler::Length`（字段）

```cpp
SizeType Length
```

输入字节数。

#### `Compiler::Position`（字段）

```cpp
SizeType Position
```

当前解析位置（0 基）。

#### `Compiler::Names`（字段）

```cpp
const char* const* Names = nullptr
```

变量名数组。

#### `Compiler::NameCount`（字段）

```cpp
UInt32 NameCount
```

变量名个数。

#### `Compiler::Output`（字段）

```cpp
UInt32* Output = nullptr
```

输出字缓冲区。

#### `Compiler::Capacity`（字段）

```cpp
SizeType Capacity
```

输出容量（字）。

#### `Compiler::Count`（字段）

```cpp
SizeType Count
```

已写出的字数。

#### `Compiler::Depth`（字段）

```cpp
UInt32 Depth
```

当前递归深度。

#### `Compiler::ParenDepth`（字段）

```cpp
UInt32 ParenDepth
```

当前圆括号嵌套层数。

#### `Compiler::TemporaryMask`（字段）

```cpp
UInt32 TemporaryMask
```

临时寄存器占用位图（第 i 位对应 t(i)）。

#### `Compiler::Error`（字段）

```cpp
Rv32ExprError Error = Rv32ExprError::None
```

首个错误码。

#### `Compiler::ErrorColumn`（字段）

```cpp
UInt32 ErrorColumn
```

首个错误对应的 1 基列号（0 表示无位置信息）。

#### `Compiler::Failed`（方法）

```cpp
bool Failed() const noexcept
```

是否已经出错。

- 返回：出错时为真。
#### `Compiler::Peek`（方法）

```cpp
char Peek() const noexcept
```

当前字符；到达末尾返回 `'\0'`。

- 返回：当前字符。
#### `Compiler::Column`（方法）

```cpp
UInt32 Column() const noexcept
```

当前解析位置的 1 基列号。

- 返回：列号。
#### `Compiler::Fail`（方法）

```cpp
void Fail(Rv32ExprError error, UInt32 column) noexcept
```

记录首个错误（后续错误被忽略）。

- 参数 `error`：错误码。
- 参数 `column`：1 基列号。
#### `Compiler::FailHere`（方法）

```cpp
void FailHere(Rv32ExprError error) noexcept
```

在当前解析位置记录错误。

- 参数 `error`：错误码。
#### `Compiler::SkipWhitespace`（方法）

```cpp
void SkipWhitespace() noexcept
```

跳过空白字符。

#### `Compiler::Emit`（方法）

```cpp
void Emit(UInt32 word) noexcept
```

写出一条指令；缓冲区满时报 `OutputTooSmall`。

- 参数 `word`：指令字。
#### `Compiler::AcquireTemporary`（方法）

```cpp
UInt32 AcquireTemporary(UInt32 failureColumn) noexcept
```

申请一个临时寄存器；池耗尽时记录 `TooComplex`。

- 参数 `failureColumn`：耗尽时报告的错误列号。
- 返回：临时寄存器编号；失败时返回值无意义（调用方须检查 `Failed()`）。
#### `Compiler::ReleaseTemporary`（方法）

```cpp
void ReleaseTemporary(UInt32 reg) noexcept
```

归还临时寄存器；对非临时寄存器无效果。

- 参数 `reg`：寄存器编号。
#### `Compiler::LoadConstant`（方法）

```cpp
void LoadConstant(UInt32 reg, UInt32 value) noexcept
```

把 32 位立即数装入寄存器（单条 addi 或 lui+addi）。

- 参数 `reg`：目的寄存器。
- 参数 `value`：立即数（按 32 位位模式解释）。
#### `Compiler::ParseNumber`（方法）

```cpp
UInt32 ParseNumber() noexcept
```

解析一个数字常量并装入临时寄存器。

- 返回：持有该常量的寄存器；失败时返回值无意义。
#### `Compiler::ParseVariable`（方法）

```cpp
UInt32 ParseVariable() noexcept
```

解析一个变量名并复制到临时寄存器。

- 返回：持有该变量值的寄存器；失败时返回值无意义。
#### `Compiler::PeekBinary`（方法）

```cpp
bool PeekBinary(UInt32& length, UInt32& precedence, BinaryOp& op) const noexcept
```

识别当前二元运算符（不移动游标）。

- 参数 `length`：输出：运算符字节数（1 或 2）。
- 参数 `precedence`：输出：优先级（1..6）。
- 参数 `op`：输出：运算符种类。
- 返回：当前是二元运算符时为真。
#### `Compiler::EmitBinary`（方法）

```cpp
void EmitBinary(BinaryOp op, UInt32 target, UInt32 source) noexcept
```

把二元运算编码为一条 R 型指令并写入左操作数寄存器。

- 参数 `op`：运算符。
- 参数 `target`：左操作数寄存器（同时作为目的寄存器）。
- 参数 `source`：右操作数寄存器。
#### `Compiler::ParsePrimary`（方法）

```cpp
UInt32 ParsePrimary() noexcept
```

解析基本表达式：常量、变量或括号子式。

- 返回：持有该子式结果的寄存器；失败时返回值无意义。
#### `Compiler::ParseUnary`（方法）

```cpp
UInt32 ParseUnary() noexcept
```

解析一元表达式（可重复负号）。

- 返回：持有该子式结果的寄存器；失败时返回值无意义。
#### `Compiler::ParseBinary`（方法）

```cpp
UInt32 ParseBinary(UInt32 minimumPrecedence) noexcept
```

优先级爬升的二元表达式解析。

- 参数 `minimumPrecedence`：当前允许的最低优先级（1 起）。
- 返回：持有该子式结果的寄存器；失败时返回值无意义。
#### `CompileExpression`（方法）

```cpp
inline Rv32ExprError CompileExpression(const char* text, SizeType length, const char* const* names, UInt32 nameCount, UInt32* outWords, SizeType capacity, SizeType& outCount, UInt32* errorColumn = nullptr) noexcept
```

把整数表达式编译成 RV32IM 机器码（结果写入 a0）。

- 参数 `text`：表达式文本，不要求以 0 结尾。
- 参数 `length`：表达式字节数。
- 参数 `names`：变量名数组，按顺序映射到 x18..x25；可为空（当 nameCount 为 0）。
- 参数 `nameCount`：变量名个数，最多 8 个。
- 参数 `outWords`：输出缓冲区（调用方持有）。
- 参数 `capacity`：输出缓冲区容量（以 32 位字计）。
- 参数 `outCount`：输出：成功时写入的指令条数；失败时为 0。
- 参数 `errorColumn`：可选输出：失败时的 1 基字节列号（无位置信息时为 0）。
- 返回：错误码；成功为 `Rv32ExprError::None`。
#### `Rv32ExprErrorName`（方法）

```cpp
inline const char* Rv32ExprErrorName(Rv32ExprError error) noexcept
```

取表达式编译错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
## ASL/Emulation/RiscV/Rv32Host.h

#### `Rv32HostError`（类型）

```cpp
enum class Rv32HostError : UInt8 {
```

宿主运行时错误码。

#### `None`（枚举值）

```cpp
None = 0
```

调用处理成功。

#### `NotAtEcall`（枚举值）

```cpp
NotAtEcall
```

当前 Pc 处不是 ECALL 指令。

#### `UnknownSyscall`（枚举值）

```cpp
UnknownSyscall
```

未知的系统调用号。

#### `BadFileDescriptor`（枚举值）

```cpp
BadFileDescriptor
```

write 的文件描述符既不是 1 也不是 2。

#### `BadPointer`（枚举值）

```cpp
BadPointer
```

write 的地址加长度越过 2^32。

#### `Rv32HostResult`（类型）

```cpp
struct Rv32HostResult final {
```

一次 ECALL 的处理结果。

#### `Rv32HostResult::Error`（字段）

```cpp
Rv32HostError Error = Rv32HostError::None
```

错误码；成功为 None。

#### `Rv32HostResult::ReturnValue`（字段）

```cpp
UInt32 ReturnValue
```

写回 a0 的返回值（exit 时为退出码）。

#### `Rv32HostResult::Exited`（字段）

```cpp
bool Exited = false
```

本调用是否请求结束程序。

#### `Rv32HostResult::ExitCode`（字段）

```cpp
UInt32 ExitCode
```

exit 的退出码（仅在 Exited 为真时有意义）。

#### `Rv32Host`（类型）

```cpp
class Rv32Host final {
```

RV32 宿主运行时：ECALL 系统调用与输出缓冲。

#### `Rv32Host::SyscallWrite`（字段）

```cpp
static constexpr UInt32 SyscallWrite = 1
```

write 的调用号。

#### `Rv32Host::SyscallExit`（字段）

```cpp
static constexpr UInt32 SyscallExit = 2
```

exit 的调用号。

#### `Rv32Host::SyscallBrk`（字段）

```cpp
static constexpr UInt32 SyscallBrk = 3
```

brk 的调用号。

#### `Rv32Host::MaxOutputBytes`（字段）

```cpp
static constexpr UInt32 MaxOutputBytes = 4096
```

输出缓冲容量（字节）。

#### `Rv32Host::MaxHeapBytes`（字段）

```cpp
static constexpr UInt32 MaxHeapBytes = 1u << 20
```

堆区容量上限（字节）。

#### `Rv32Host::Rv32Host`（方法）

```cpp
explicit Rv32Host(UInt32 heapBase = 0x00010000u) noexcept : heapBase_(heapBase), heapLimit_(heapBase <= 0xFFFFFFFFu - MaxHeapBytes ? heapBase + MaxHeapBytes : 0xFFFFFFFFu), programBreak_(heapBase)
```

构造宿主运行时。

- 参数 `heapBase`：堆区起始地址；堆区间为 [heapBase, heapBase + 1 MiB]（到 2^32 封顶）。
#### `Rv32Host::Handle`（方法）

```cpp
Rv32HostError Handle(Rv32Cpu& cpu, Rv32HostResult& result) noexcept
```

处理 Pc 处的一条 ECALL。

- 参数 `cpu`：执行该 ECALL 的 CPU；其 Pc 必须指向 ECALL。
- 参数 `result`：输出：调用结果。
- 返回：错误码；成功（含 exit）为 None。
#### `Rv32Host::Output`（方法）

```cpp
const UInt8* Output() const noexcept
```

输出缓冲起始地址。

- 返回：输出字节指针（有效期为 OutputLength() 字节）。
#### `Rv32Host::OutputLength`（方法）

```cpp
SizeType OutputLength() const noexcept
```

已写入的输出字节数。

- 返回：字节数。
#### `Rv32Host::ClearOutput`（方法）

```cpp
void ClearOutput() noexcept
```

清空输出缓冲。

#### `Rv32Host::ProgramBreak`（方法）

```cpp
UInt32 ProgramBreak() const noexcept
```

当前堆顶。

- 返回：程序断点地址。
#### `Rv32Host::HeapBase`（方法）

```cpp
UInt32 HeapBase() const noexcept
```

堆区起始地址。

#### `Rv32Host::HeapLimit`（方法）

```cpp
UInt32 HeapLimit() const noexcept
```

堆区上限地址（含）。

#### `Rv32HostErrorName`（方法）

```cpp
inline const char* Rv32HostErrorName(Rv32HostError error) noexcept
```

取宿主错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
## ASL/Emulation/RiscV/Rv32Linker.h

#### `Rv32LinkError`（类型）

```cpp
enum class Rv32LinkError : UInt8 {
```

链接器错误码（数值稳定，与向量表共用）。

#### `None`（枚举值）

```cpp
None = 0
```

链接成功。

#### `InvalidArgument`（枚举值）

```cpp
InvalidArgument = 1
```

参数非法：基址未 4 字节对齐、非空计数配了空指针等。

#### `SymbolOutOfObject`（枚举值）

```cpp
SymbolOutOfObject = 2
```

符号的 `(对象, 字下标)` 指向不存在的对象或越界字。

#### `RelocationOutOfObject`（枚举值）

```cpp
RelocationOutOfObject = 3
```

重定位的 `(对象, 字下标)` 指向不存在的对象或越界字。

#### `UnknownSymbol`（枚举值）

```cpp
UnknownSymbol = 4
```

重定位引用了不存在的符号下标。

#### `UnknownRelocationKind`（枚举值）

```cpp
UnknownRelocationKind = 5
```

重定位类型不是已知的四种之一。

#### `MismatchedInstruction`（枚举值）

```cpp
MismatchedInstruction = 6
```

目标字的主操作码与重定位类型不匹配（Jal/Branch 专用）。

#### `OffsetOutOfRange`（枚举值）

```cpp
OffsetOutOfRange = 7
```

B/J 型偏移超出字段范围，或不是 2 字节对齐。

#### `ValueOutOfRange`（枚举值）

```cpp
ValueOutOfRange = 8
```

绝对地址或 PC 相对差值超出目标宽度，或镜像越过 4 GiB。

#### `OutputTooSmall`（枚举值）

```cpp
OutputTooSmall = 9
```

调用方提供的输出缓冲区装不下全部对象。

#### `TooManyObjects`（枚举值）

```cpp
TooManyObjects = 10
```

对象数量超过固定容量 `Rv32Linker::MaxObjects`。

#### `Rv32LinkErrorName`（方法）

```cpp
inline const char* Rv32LinkErrorName(Rv32LinkError error) noexcept
```

取链接器错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
#### `Rv32RelocKind`（类型）

```cpp
enum class Rv32RelocKind : UInt8 {
```

重定位类型（数值稳定，与向量表共用）。

#### `Jal`（枚举值）

```cpp
Jal = 0
```

J 型跳转：保留 rd，写入 `S + A - P`。

#### `Branch`（枚举值）

```cpp
Branch = 1
```

B 型分支：保留 rs1/rs2/funct3，写入 `S + A - P`。

#### `Absolute`（枚举值）

```cpp
Absolute = 2
```

绝对地址：整字写入 `S + A`。

#### `PcRelative`（枚举值）

```cpp
PcRelative = 3
```

PC 相对：整字写入 `S + A - P`。

#### `Rv32RelocKindName`（方法）

```cpp
inline const char* Rv32RelocKindName(Rv32RelocKind kind) noexcept
```

取重定位类型的稳定名称（用于日志与测试断言）。

- 参数 `kind`：重定位类型。
- 返回：静态字符串。
#### `Rv32LinkObject`（类型）

```cpp
struct Rv32LinkObject final {
```

一个目标对象：一段只读指令字数组。

#### `Rv32LinkObject::Words`（字段）

```cpp
const UInt32* Words = nullptr
```

指令字数组首地址；`Count` 非零时必须非空。

#### `Rv32LinkObject::Count`（字段）

```cpp
SizeType Count
```

指令字个数。

#### `Rv32LinkSymbol`（类型）

```cpp
struct Rv32LinkSymbol final {
```

一个导出符号：指向某对象内的某个字。

#### `Rv32LinkSymbol::Object`（字段）

```cpp
UInt32 Object
```

对象下标。

#### `Rv32LinkSymbol::WordIndex`（字段）

```cpp
UInt32 WordIndex
```

对象内的字下标。

#### `Rv32LinkReloc`（类型）

```cpp
struct Rv32LinkReloc final {
```

一条重定位记录。

#### `Rv32LinkReloc::Object`（字段）

```cpp
UInt32 Object
```

被改写字所属的对象下标。

#### `Rv32LinkReloc::WordIndex`（字段）

```cpp
UInt32 WordIndex
```

被改写字在对象内的下标。

#### `Rv32LinkReloc::Kind`（字段）

```cpp
Rv32RelocKind Kind = Rv32RelocKind::Jal
```

重定位类型。

#### `Rv32LinkReloc::Symbol`（字段）

```cpp
UInt32 Symbol
```

目标符号下标。

#### `Rv32LinkReloc::Addend`（字段）

```cpp
Int32 Addend
```

加到符号地址上的有符号加数。

#### `Rv32LinkStats`（类型）

```cpp
struct Rv32LinkStats final {
```

链接统计（可选输出，便于测试与诊断）。

#### `Rv32LinkStats::ObjectCount`（字段）

```cpp
UInt32 ObjectCount
```

参与链接的对象数。

#### `Rv32LinkStats::SymbolCount`（字段）

```cpp
UInt32 SymbolCount
```

符号总数。

#### `Rv32LinkStats::RelocationCount`（字段）

```cpp
UInt32 RelocationCount
```

重定位总数。

#### `Rv32LinkStats::AppliedCount`（字段）

```cpp
UInt32 AppliedCount
```

成功应用的重定位数（失败时可能小于总数）。

#### `Rv32LinkStats::WordCount`（字段）

```cpp
SizeType WordCount
```

镜像总字数。

#### `Rv32Linker`（类型）

```cpp
class Rv32Linker final {
```

RV32IM 多目标文件链接器。

#### `Rv32Linker::MaxObjects`（字段）

```cpp
static constexpr UInt32 MaxObjects = 64
```

一次链接允许的最大对象数（基址表在栈上固定分配）。

#### `Rv32Linker::Link`（方法）

```cpp
static Rv32LinkError Link(const Rv32LinkObject* objects, UInt32 objectCount, const Rv32LinkSymbol* symbols, UInt32 symbolCount, const Rv32LinkReloc* relocs, UInt32 relocCount, UInt32 baseAddress, UInt32* output, SizeType outputCapacity, SizeType& wordCount, Rv32LinkStats* stats = nullptr) noexcept
```

把多个目标对象链接成一段连续镜像，并应用全部重定位。

- 参数 `objects`：对象数组；`objectCount` 为 0 时可为空。
- 参数 `objectCount`：对象个数，不得超过 `MaxObjects`。
- 参数 `symbols`：符号数组；`symbolCount` 为 0 时可为空。
- 参数 `symbolCount`：符号个数。
- 参数 `relocs`：重定位数组；`relocCount` 为 0 时可为空。
- 参数 `relocCount`：重定位个数。
- 参数 `baseAddress`：第一个字的地址，必须 4 字节对齐。
- 参数 `output`：输出缓冲区；总字数为 0 时可为空。
- 参数 `outputCapacity`：输出缓冲区可容纳的字数。
- 参数 `wordCount`：成功时写入输出镜像的字数；入口先被清零。
- 参数 `stats`：可选的统计输出。
- 返回：`None` 表示成功，否则为首个失败原因。
## ASL/Emulation/RiscV/Rv32Memory.h

#### `Rv32Memory`（类型）

```cpp
class Rv32Memory final {
```

RV32 稀疏物理内存（4 GiB 平坦地址空间，4 KiB 分页按需分配）。

#### `Rv32Memory::PageShift`（字段）

```cpp
static constexpr UInt32 PageShift = 12
```

页内偏移位数。

#### `Rv32Memory::PageSize`（字段）

```cpp
static constexpr UInt32 PageSize = 1u << PageShift
```

页大小（字节）。

#### `Rv32Memory::PageMask`（字段）

```cpp
static constexpr UInt32 PageMask = PageSize - 1u
```

页内偏移掩码。

#### `Rv32Memory::Level1Shift`（字段）

```cpp
static constexpr UInt32 Level1Shift = 22
```

第一级下标位数（地址位 31..22）。

#### `Rv32Memory::TableCount`（字段）

```cpp
static constexpr UInt32 TableCount = 1024
```

每级表项数。

#### `Rv32Memory::Rv32Memory`（方法）

```cpp
Rv32Memory() noexcept
```

构造一块全零的稀疏内存。

#### `Rv32Memory::~Rv32Memory`（方法）

```cpp
~Rv32Memory() noexcept
```

释放所有已分配的页。

#### `Rv32Memory::Rv32Memory`（方法）

```cpp
Rv32Memory(const Rv32Memory&)
```

构造 `Rv32Memory`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Rv32Memory&`。
#### `Rv32Memory::operator`（方法）

```cpp
Rv32Memory& operator=(const Rv32Memory&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Rv32Memory&`。
- 返回：操作结果。
#### `Rv32Memory::Rv32Memory`（方法）

```cpp
Rv32Memory(Rv32Memory&&)
```

构造 `Rv32Memory`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Rv32Memory&&`。
#### `Rv32Memory::operator`（方法）

```cpp
Rv32Memory& operator=(Rv32Memory&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Rv32Memory&&`。
- 返回：操作结果。
#### `Rv32Memory::Read8`（方法）

```cpp
UInt8 Read8(UInt32 address) const noexcept
```

读一个字节；未映射地址返回 0。

- 参数 `address`：32 位物理地址。
- 返回：该地址的字节。
#### `Rv32Memory::Read16`（方法）

```cpp
UInt16 Read16(UInt32 address) const noexcept
```

读一个 16 位小端半字；跨未映射页时缺失部分按 0 处理。

- 参数 `address`：32 位物理地址（允许非对齐）。
- 返回：半字值。
#### `Rv32Memory::Read32`（方法）

```cpp
UInt32 Read32(UInt32 address) const noexcept
```

读一个 32 位小端字；跨未映射页时缺失部分按 0 处理。

- 参数 `address`：32 位物理地址（允许非对齐）。
- 返回：字值。
#### `Rv32Memory::Write8`（方法）

```cpp
void Write8(UInt32 address, UInt8 value)
```

写一个字节（页不存在时自动分配）。

- 参数 `address`：32 位物理地址。
- 参数 `value`：要写入的字节。
#### `Rv32Memory::Write16`（方法）

```cpp
void Write16(UInt32 address, UInt16 value)
```

写一个 16 位小端半字（允许非对齐）。

- 参数 `address`：32 位物理地址。
- 参数 `value`：要写入的半字。
#### `Rv32Memory::Write32`（方法）

```cpp
void Write32(UInt32 address, UInt32 value)
```

写一个 32 位小端字（允许非对齐）。

- 参数 `address`：32 位物理地址。
- 参数 `value`：要写入的字。
#### `Rv32Memory::LoadImage`（方法）

```cpp
void LoadImage(UInt32 address, const void* data, SizeType size)
```

把一段字节复制进内存（用于装载程序镜像）。

- 参数 `address`：目标起始地址。
- 参数 `data`：源数据。
- 参数 `size`：字节数。
#### `Rv32Memory::LoadWords`（方法）

```cpp
void LoadWords(UInt32 address, const UInt32* words, SizeType count)
```

把一段 32 位字按小端写入内存（用于装载指令序列）。

- 参数 `address`：目标起始地址。
- 参数 `words`：字数组。
- 参数 `count`：字数。
#### `Rv32Memory::Fill`（方法）

```cpp
void Fill(UInt32 address, UInt8 value, SizeType count)
```

把一段区间填成同一个字节（用于初始化栈区等）。

- 参数 `address`：起始地址。
- 参数 `value`：填充字节。
- 参数 `count`：字节数。
#### `Rv32Memory::IsMapped`（方法）

```cpp
bool IsMapped(UInt32 address) const noexcept
```

该地址所在页是否已被分配。

- 参数 `address`：32 位物理地址。
- 返回：已分配返回 true。
## ASL/Emulation/RiscV/Rv32MiniCompiler.h

#### `Rv32MiniError`（类型）

```cpp
enum class Rv32MiniError : UInt8 {
```

迷你语言编译错误码（数值稳定，供向量表与名称函数使用）。

#### `None`（枚举值）

```cpp
None = 0
```

编译成功。

#### `InvalidArgument`（枚举值）

```cpp
InvalidArgument
```

输入文本为空指针。

#### `BadCharacter`（枚举值）

```cpp
BadCharacter
```

出现了不属于本语言的字符（如 `@`、`.`）。

#### `UnexpectedToken`（枚举值）

```cpp
UnexpectedToken
```

在语句或 token 位置遇到了不合法的内容（含游离的 `}` 与 `else`）。

#### `ExpectedIdentifier`（枚举值）

```cpp
ExpectedIdentifier
```

应在声明或赋值处出现标识符，但没有（或使用了关键字）。

#### `ExpectedAssign`（枚举值）

```cpp
ExpectedAssign
```

缺少赋值号 `=`。

#### `ExpectedSemicolon`（枚举值）

```cpp
ExpectedSemicolon
```

缺少语句结束的 `;`。

#### `ExpectedOpenParen`（枚举值）

```cpp
ExpectedOpenParen
```

缺少左圆括号 `(`。

#### `ExpectedCloseParen`（枚举值）

```cpp
ExpectedCloseParen
```

缺少右圆括号 `)`。

#### `ExpectedBlock`（枚举值）

```cpp
ExpectedBlock
```

if/while/else 后缺少花括号块。

#### `ExpectedCloseBrace`（枚举值）

```cpp
ExpectedCloseBrace
```

花括号块到文本末尾仍未闭合。

#### `UnknownVariable`（枚举值）

```cpp
UnknownVariable
```

引用了尚未声明的变量。

#### `RedeclaredVariable`（枚举值）

```cpp
RedeclaredVariable
```

同一变量名重复声明。

#### `TooManyVariables`（枚举值）

```cpp
TooManyVariables
```

变量个数超过 8 个（对应寄存器 x18..x25）。

#### `NameTooLong`（枚举值）

```cpp
NameTooLong
```

标识符超过 31 字节。

#### `TooDeep`（枚举值）

```cpp
TooDeep
```

花括号嵌套超过 64 层。

#### `JumpTooFar`（枚举值）

```cpp
JumpTooFar
```

分支或跳转偏移超出 RV32 立即数范围。

#### `TooComplex`（枚举值）

```cpp
TooComplex
```

表达式嵌套过深或临时寄存器池耗尽（由表达式编译器上报）。

#### `OutputTooSmall`（枚举值）

```cpp
OutputTooSmall
```

调用方输出缓冲区容不下生成的机器码。

#### `MaxVariables`（字段）

```cpp
inline constexpr UInt32 MaxVariables = 8
```

变量个数上限（x18..x25）。

#### `MaxNameLength`（字段）

```cpp
inline constexpr UInt32 MaxNameLength = 31
```

标识符字节数上限。

#### `MaxBlockDepth`（字段）

```cpp
inline constexpr UInt32 MaxBlockDepth = 64
```

花括号嵌套层数上限。

#### `OutputBase`（字段）

```cpp
inline constexpr UInt32 OutputBase = 0x00020000u
```

输出区起始地址（128 KiB，4 KiB 对齐）。

#### `ResultRegister`（字段）

```cpp
inline constexpr UInt32 ResultRegister = 10
```

表达式结果 / 退出码寄存器（a0）。

#### `SyscallNumberRegister`（字段）

```cpp
inline constexpr UInt32 SyscallNumberRegister = 17
```

系统调用号寄存器（a7）。

#### `ExitSyscall`（字段）

```cpp
inline constexpr UInt32 ExitSyscall = 2
```

exit 的系统调用号。

#### `OutputCursorRegister`（字段）

```cpp
inline constexpr UInt32 OutputCursorRegister = 26
```

输出游标寄存器（s10）。

#### `FirstVariableRegister`（字段）

```cpp
inline constexpr UInt32 FirstVariableRegister = 18
```

第一个变量寄存器（s2）。

#### `MaxBranchOffset`（字段）

```cpp
inline constexpr Int64 MaxBranchOffset = 4094
```

B 型偏移上限（字节）。

#### `MinBranchOffset`（字段）

```cpp
inline constexpr Int64 MinBranchOffset = -4096
```

B 型偏移下限（字节）。

#### `InvalidVariable`（字段）

```cpp
inline constexpr UInt32 InvalidVariable = 0xFFFFFFFFu
```

无效变量下标。

#### `Builder`（类型）

```cpp
struct Builder final {
```

一次编译的完整状态（递归下降 + 直接编码 + 就地回填）。

#### `Builder::Text`（字段）

```cpp
const char* Text = nullptr
```

输入文本（不要求以 0 结尾）。

#### `Builder::Length`（字段）

```cpp
SizeType Length
```

输入字节数。

#### `Builder::Position`（字段）

```cpp
SizeType Position
```

当前解析位置（0 基）。

#### `Builder::Output`（字段）

```cpp
UInt32* Output = nullptr
```

输出字缓冲区。

#### `Builder::Capacity`（字段）

```cpp
SizeType Capacity
```

输出容量（以 32 位字计）。

#### `Builder::Count`（字段）

```cpp
SizeType Count
```

已写出的字数。

#### `Builder::VariableCount`（字段）

```cpp
UInt32 VariableCount
```

已声明的变量个数。

#### `Builder::BlockDepth`（字段）

```cpp
UInt32 BlockDepth
```

当前花括号嵌套层数。

#### `Builder::Error`（字段）

```cpp
Rv32MiniError Error = Rv32MiniError::None
```

首个错误码。

#### `Builder::ErrorOffset`（字段）

```cpp
SizeType ErrorOffset
```

首个错误对应的 0 基字节偏移。

#### `Builder::NameLengths`（字段）

```cpp
UInt32 NameLengths[MaxVariables] = {}
```

变量名长度。

#### `Builder::NamePointers`（字段）

```cpp
const char* NamePointers[MaxVariables] = {}
```

变量名指针（供 `CompileExpression` 逐字节匹配）。

#### `Builder::Failed`（方法）

```cpp
bool Failed() const noexcept
```

是否已经出错。

- 返回：出错时为真。
#### `Builder::Peek`（方法）

```cpp
char Peek() const noexcept
```

当前字符；到达末尾返回 `'\0'`。

- 返回：当前字符。
#### `Builder::Fail`（方法）

```cpp
void Fail(Rv32MiniError error, SizeType offset) noexcept
```

记录首个错误（后续错误被忽略）。

- 参数 `error`：错误码。
- 参数 `offset`：0 基字节偏移。
#### `Builder::FailHere`（方法）

```cpp
void FailHere(Rv32MiniError error) noexcept
```

记录当前解析位置上的错误。

- 参数 `error`：错误码。
#### `Builder::SkipSpace`（方法）

```cpp
void SkipSpace() noexcept
```

跳过空白与 `//` 行注释。

#### `Builder::Emit`（方法）

```cpp
void Emit(UInt32 word) noexcept
```

写出一条指令；缓冲区满时报 `OutputTooSmall`。

- 参数 `word`：指令字。
#### `Builder::ExpectChar`（方法）

```cpp
bool ExpectChar(char expected, Rv32MiniError error) noexcept
```

跳过空白后消费一个字符；不匹配时报指定错误。

- 参数 `expected`：期望字符。
- 参数 `error`：不匹配时的错误码。
- 返回：消费成功时为真。
#### `Builder::PeekKeyword`（方法）

```cpp
bool PeekKeyword(const char* word, SizeType wordLength) const noexcept
```

判断当前位置是否以关键字开头（要求词边界）。

- 参数 `word`：关键字文本。
- 参数 `wordLength`：关键字字节数。
- 返回：匹配时为真（不移动游标）。
#### `Builder::ReadIdentifier`（方法）

```cpp
bool ReadIdentifier(SizeType& start, SizeType& length) noexcept
```

读取一个标识符（语法层，不查表）。

- 参数 `start`：输出：标识符起始偏移。
- 参数 `length`：输出：标识符字节数。
- 返回：读取成功时为真。
#### `Builder::EqualsText`（方法）

```cpp
bool EqualsText(SizeType start, SizeType length, const char* word, SizeType wordLength) const noexcept
```

判断一段文本是否恰为某个关键字。

- 参数 `start`：起始偏移。
- 参数 `length`：字节数。
- 参数 `word`：关键字文本。
- 参数 `wordLength`：关键字字节数。
- 返回：相等时为真。
#### `Builder::IsKeyword`（方法）

```cpp
bool IsKeyword(SizeType start, SizeType length) const noexcept
```

判断一段标识符文本是否为语言关键字。

- 参数 `start`：起始偏移。
- 参数 `length`：字节数。
- 返回：是关键字时为真。
#### `Builder::FindVariable`（方法）

```cpp
UInt32 FindVariable(SizeType start, SizeType length) const noexcept
```

在已声明变量里查找名字。

- 参数 `start`：起始偏移。
- 参数 `length`：字节数。
- 返回：变量下标；未找到返回 `InvalidVariable`。
#### `Builder::CopyIdentifier`（方法）

```cpp
void CopyIdentifier(SizeType start, SizeType length, UInt32 index) noexcept
```

把标识符复制到变量名存储区。

- 参数 `start`：起始偏移。
- 参数 `length`：字节数。
- 参数 `index`：变量下标。
#### `Builder::MapExpressionError`（方法）

```cpp
static Rv32MiniError MapExpressionError(Rv32ExprError error) noexcept
```

从表达式编译器错误码映射到本文件的错误码。

- 参数 `error`：表达式错误码。
- 返回：迷你语言错误码。
#### `Builder::CompileExpressionRange`（方法）

```cpp
bool CompileExpressionRange(SizeType expressionStart, SizeType expressionEnd) noexcept
```

编译一段表达式并直接追加到输出。

- 参数 `expressionStart`：表达式起始偏移。
- 参数 `expressionEnd`：表达式结束偏移（不含）。
- 返回：成功时为真。
#### `Builder::ScanExpressionToSemicolon`（方法）

```cpp
bool ScanExpressionToSemicolon(SizeType& endOffset) noexcept
```

从当前位置扫描到分号（括号深度 0），不消费分号。

- 参数 `endOffset`：输出：分号所在偏移。
- 返回：成功时为真。
#### `Builder::ScanConditionToCloseParen`（方法）

```cpp
bool ScanConditionToCloseParen(SizeType& endOffset) noexcept
```

扫描到与已消费的左括号匹配的右括号（不消费）。

- 参数 `endOffset`：输出：右括号所在偏移。
- 返回：成功时为真。
#### `Builder::PatchBranch`（方法）

```cpp
void PatchBranch(SizeType index, SizeType target, SizeType errorOffset) noexcept
```

回填一条 B 型条件分支。

- 参数 `index`：分支指令下标。
- 参数 `target`：目标指令下标。
- 参数 `errorOffset`：越界时报告的偏移。
#### `Builder::PatchJump`（方法）

```cpp
void PatchJump(SizeType index, SizeType target, SizeType errorOffset) noexcept
```

回填一条 JAL 无条件跳转。

- 参数 `index`：JAL 指令下标。
- 参数 `target`：目标指令下标。
- 参数 `errorOffset`：越界时报告的偏移。
#### `Builder::ParseStatement`（方法）

```cpp
void ParseStatement() noexcept
```

解析一条语句（关键字已由调用方确认在当前位置）。

#### `Builder::ParseStatements`（方法）

```cpp
void ParseStatements(bool insideBlock) noexcept
```

解析零条或多条语句，直到右花括号或文本末尾。

- 参数 `insideBlock`：是否位于花括号块内。
#### `Builder::ParseBlock`（方法）

```cpp
bool ParseBlock() noexcept
```

解析一个花括号块（消费两侧花括号）。

- 返回：成功时为真。
#### `Builder::ParseLet`（方法）

```cpp
void ParseLet() noexcept
```

解析 `let` 声明。

#### `Builder::ParseAssignment`（方法）

```cpp
void ParseAssignment() noexcept
```

解析赋值语句。

#### `Builder::ParseCall`（方法）

```cpp
void ParseCall(bool isExit) noexcept
```

解析 `exit(expr);` 或 `print(expr);`。

- 参数 `isExit`：为真编译 exit，否则编译 print。
#### `Builder::ParseIf`（方法）

```cpp
void ParseIf() noexcept
```

解析 `if` 语句（含可选的 `else`）。

#### `Builder::ParseWhile`（方法）

```cpp
void ParseWhile() noexcept
```

解析 `while` 语句。

#### `Builder::Run`（方法）

```cpp
Rv32MiniError Run() noexcept
```

执行完整编译（序言 + 语句 + 尾声）。

- 返回：错误码。
#### `Builder::LineOf`（方法）

```cpp
UInt32 LineOf(SizeType offset) const noexcept
```

把字节偏移换算成 1 基行号。

- 参数 `offset`：字节偏移。
- 返回：行号。
#### `Builder::ColumnOf`（方法）

```cpp
UInt32 ColumnOf(SizeType offset) const noexcept
```

把字节偏移换算成行内 1 基字节列号。

- 参数 `offset`：字节偏移。
- 返回：列号。
#### `Rv32MiniCompiler`（类型）

```cpp
class Rv32MiniCompiler final {
```

把语句级迷你语言编译成 RV32IM 机器码（含程序序言与尾声）。

#### `Rv32MiniCompiler::MaxVariables`（字段）

```cpp
static constexpr UInt32 MaxVariables = MiniDetail::MaxVariables
```

变量个数上限（x18..x25）。

#### `Rv32MiniCompiler::MaxIdentifierLength`（字段）

```cpp
static constexpr UInt32 MaxIdentifierLength = MiniDetail::MaxNameLength
```

标识符字节数上限。

#### `Rv32MiniCompiler::MaxBlockDepth`（字段）

```cpp
static constexpr UInt32 MaxBlockDepth = MiniDetail::MaxBlockDepth
```

花括号嵌套层数上限。

#### `Rv32MiniCompiler::OutputBase`（字段）

```cpp
static constexpr UInt32 OutputBase = MiniDetail::OutputBase
```

输出区起始地址（`print` 追加写入）。

#### `Rv32MiniCompiler::ResultRegister`（字段）

```cpp
static constexpr UInt32 ResultRegister = MiniDetail::ResultRegister
```

表达式结果 / 退出码寄存器（a0）。

#### `Rv32MiniCompiler::SyscallNumberRegister`（字段）

```cpp
static constexpr UInt32 SyscallNumberRegister = MiniDetail::SyscallNumberRegister
```

系统调用号寄存器（a7）。

#### `Rv32MiniCompiler::ExitSyscall`（字段）

```cpp
static constexpr UInt32 ExitSyscall = MiniDetail::ExitSyscall
```

exit 的系统调用号。

#### `Rv32MiniCompiler::OutputCursorRegister`（字段）

```cpp
static constexpr UInt32 OutputCursorRegister = MiniDetail::OutputCursorRegister
```

输出游标寄存器（s10）。

#### `Rv32MiniCompiler::FirstVariableRegister`（字段）

```cpp
static constexpr UInt32 FirstVariableRegister = MiniDetail::FirstVariableRegister
```

第一个变量寄存器（s2）。

#### `Rv32MiniCompiler::Compile`（方法）

```cpp
static Rv32MiniError Compile(const char* text, SizeType length, UInt32* outWords, SizeType capacity, SizeType& outCount, UInt32& variableCount, UInt32* errorLine = nullptr, UInt32* errorColumn = nullptr) noexcept
```

编译一段迷你语言程序。

- 参数 `text`：程序文本，不要求以 0 结尾。
- 参数 `length`：程序字节数。
- 参数 `outWords`：输出缓冲区（调用方持有）。
- 参数 `capacity`：输出缓冲区容量（以 32 位字计）。
- 参数 `outCount`：输出：成功时写入的指令条数；失败时为 0。
- 参数 `variableCount`：输出：成功时声明的变量个数；失败时为 0。
- 参数 `errorLine`：可选输出：失败时的 1 基行号（无位置信息时为 0）。
- 参数 `errorColumn`：可选输出：失败时的行内 1 基字节列号（无位置信息时为 0）。
- 返回：错误码；成功为 `Rv32MiniError::None`。
#### `Rv32MiniErrorName`（方法）

```cpp
inline const char* Rv32MiniErrorName(Rv32MiniError error) noexcept
```

取迷你语言编译错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
## ASL/Emulation/RiscV/Rv32PeepholeOptimizer.h

#### `Rv32PeepholeError`（类型）

```cpp
enum class Rv32PeepholeError : UInt8 {
```

窥孔优化错误码（数值稳定，供向量表与名称函数使用）。

#### `None`（枚举值）

```cpp
None = 0
```

优化成功。

#### `InvalidArgument`（枚举值）

```cpp
InvalidArgument
```

输入或输出指针为空（`count > 0` 时）。

#### `TooManyInstructions`（枚举值）

```cpp
TooManyInstructions
```

指令条数超过 16384 的内部分析上限。

#### `OutputTooSmall`（枚举值）

```cpp
OutputTooSmall
```

调用方输出缓冲区容不下输入指令（本优化器只减不增）。

#### `TargetOutOfRange`（枚举值）

```cpp
TargetOutOfRange
```

分支/跳转的静态目标落在程序之外。

#### `UnalignedTarget`（枚举值）

```cpp
UnalignedTarget
```

分支/跳转目标不是 4 字节对齐（落在字中间）。

#### `RelocationOverflow`（枚举值）

```cpp
RelocationOverflow
```

重定位后的偏移超出 B/J 型字段范围（防御性检查，正常输入不会触发）。

#### `Rv32PeepholeStats`（类型）

```cpp
struct Rv32PeepholeStats final {
```

一次优化的统计信息。

#### `Rv32PeepholeStats::InputInstructions`（字段）

```cpp
UInt32 InputInstructions
```

输入指令条数。

#### `Rv32PeepholeStats::OutputInstructions`（字段）

```cpp
UInt32 OutputInstructions
```

输出指令条数；`InputInstructions - OutputInstructions` 即删除条数。

#### `Rv32PeepholeStats::MergeCount`（字段）

```cpp
UInt32 MergeCount
```

成功执行的合并次数（每条合并删除一条指令）。

#### `Rv32PeepholeStats::PassCount`（字段）

```cpp
UInt32 PassCount
```

规则扫描轮数（含最后没有变化的收尾轮）。

#### `MaxInstructions`（字段）

```cpp
inline constexpr UInt32 MaxInstructions = 16384u
```

指令条数分析上限（与汇编器一致）。

#### `BitmapWordCount`（字段）

```cpp
inline constexpr UInt32 BitmapWordCount = MaxInstructions / 64u
```

位图的 64 位字数（16384 / 64）。

#### `PrefixEntryCount`（字段）

```cpp
inline constexpr UInt32 PrefixEntryCount = BitmapWordCount + 1u
```

rank 前缀表项数（多一项用于 position == 16384）。

#### `MaxPasses`（字段）

```cpp
inline constexpr UInt32 MaxPasses = 64u
```

规则扫描轮数上限（每轮至少删除一条，正常代码远小于此）。

#### `PopCount64`（方法）

```cpp
inline UInt32 PopCount64(UInt64 value) noexcept
```

64 位 popcount（可移植的 SWAR 实现，避免依赖编译器内建）。

- 参数 `value`：待统计的值。
- 返回：置位个数。
#### `Bitmap`（类型）

```cpp
struct Bitmap final {
```

定长位图 + rank 前缀表。

#### `Bitmap::Words`（字段）

```cpp
UInt64 Words[BitmapWordCount] = {}
```

置位表。

#### `Bitmap::Prefix`（字段）

```cpp
UInt32 Prefix[PrefixEntryCount] = {}
```

每 64 位一块的前缀置位计数。

#### `Bitmap::SetAll`（方法）

```cpp
void SetAll() noexcept
```

全部置 1（同时把 count 之外的位也置 1，调用方只查询有效下标）。

#### `Bitmap::ClearAll`（方法）

```cpp
void ClearAll() noexcept
```

全部清 0。

#### `Bitmap::Set`（方法）

```cpp
void Set(UInt32 index) noexcept
```

置位一个下标。

- 参数 `index`：下标，必须小于 16384。
#### `Bitmap::Clear`（方法）

```cpp
void Clear(UInt32 index) noexcept
```

清除一个下标。

- 参数 `index`：下标，必须小于 16384。
#### `Bitmap::Test`（方法）

```cpp
bool Test(UInt32 index) const noexcept
```

查询一个下标。

- 参数 `index`：下标，必须小于 16384。
- 返回：置位返回 true。
#### `Bitmap::BuildPrefix`（方法）

```cpp
void BuildPrefix(UInt32 count) noexcept
```

按有效条数重建 rank 前缀表。

- 参数 `count`：有效指令条数（<= 16384）。
#### `Bitmap::Rank`（方法）

```cpp
UInt32 Rank(UInt32 position) const noexcept
```

查询 [0, position) 内的置位数；需先调用 `BuildPrefix`。

- 参数 `position`：0 基位置，允许等于有效条数。
- 返回：置位个数。
#### `Opcode`（方法）

```cpp
inline UInt32 Opcode(UInt32 word) noexcept
```

主操作码。

#### `Rd`（方法）

```cpp
inline UInt32 Rd(UInt32 word) noexcept
```

目的寄存器。

#### `Rs1`（方法）

```cpp
inline UInt32 Rs1(UInt32 word) noexcept
```

第一源寄存器。

#### `Rs2`（方法）

```cpp
inline UInt32 Rs2(UInt32 word) noexcept
```

第二源寄存器。

#### `Funct3`（方法）

```cpp
inline UInt32 Funct3(UInt32 word) noexcept
```

3 位功能码。

#### `Sext12`（方法）

```cpp
inline Int32 Sext12(UInt32 bits) noexcept
```

把低 12 位按有符号解释。

- 参数 `bits`：含 12 位立即数的位段。
- 返回：符号扩展后的值。
#### `ImmediateI`（方法）

```cpp
inline Int32 ImmediateI(UInt32 word) noexcept
```

I 型立即数。

#### `ImmediateB`（方法）

```cpp
inline Int32 ImmediateB(UInt32 word) noexcept
```

B 型立即数（字节偏移，符号扩展）。

#### `ImmediateJ`（方法）

```cpp
inline Int32 ImmediateJ(UInt32 word) noexcept
```

J 型立即数（字节偏移，符号扩展）。

#### `FitsSigned12`（方法）

```cpp
inline bool FitsSigned12(UInt32 value) noexcept
```

32 位位模式是否能由 12 位有符号立即数符号扩展得到。

- 参数 `value`：32 位位模式。
- 返回：可表示返回 true。
#### `IsNoOp`（方法）

```cpp
inline bool IsNoOp(UInt32 word) noexcept
```

是否为无副作用的空操作（规则 4）。

- 参数 `word`：指令字。
- 返回：可安全删除返回 true（前提是它不是跳转目标）。
#### `WritesRegister`（方法）

```cpp
inline bool WritesRegister(UInt32 word, UInt32& rd) noexcept
```

是否为纯寄存器写入（LUI / AUIPC / ADDI）。

#### `ReadsRegister`（方法）

```cpp
inline bool ReadsRegister(UInt32 word, UInt32 reg) noexcept
```

该纯写入指令是否读取指定寄存器。

#### `IsTerminator`（方法）

```cpp
inline bool IsTerminator(const UInt32* words, UInt32 index, const Bitmap& targets) noexcept
```

是否为会终止当前直线段的指令（规则 5）。

- 参数 `words`：当前指令数组。
- 参数 `index`：待判定指令下标。
- 参数 `targets`：当前程序的目标位图。
- 返回：后续直线指令不可达返回 true。
#### `Rv32PeepholeOptimizer`（类型）

```cpp
class Rv32PeepholeOptimizer final {
```

RV32IM 机器码窥孔优化器。

#### `Rv32PeepholeOptimizer::MaxInstructions`（字段）

```cpp
static constexpr UInt32 MaxInstructions = PeepholeDetail::MaxInstructions
```

指令条数分析上限。

#### `Rv32PeepholeOptimizer::Optimize`（方法）

```cpp
static Rv32PeepholeError Optimize(const UInt32* input, SizeType count, UInt32* output, SizeType capacity, SizeType& outputCount, Rv32PeepholeStats* stats = nullptr) noexcept
```

优化一段 RV32IM 指令序列。

- 参数 `input`：输入指令数组；`count == 0` 时可为空。
- 参数 `count`：输入指令条数（<= 16384）。
- 参数 `output`：输出缓冲区；允许与 相同（原地优化）， 不同时要求不重叠。
- 参数 `capacity`：输出缓冲区可容纳的指令条数，必须 >= 。
- 参数 `outputCount`：输出：优化后的指令条数；失败时为 0。
- 参数 `stats`：可选输出：本次优化的统计信息。
- 返回：错误码；成功为 `None`。
#### `Rv32PeepholeErrorName`（方法）

```cpp
inline const char* Rv32PeepholeErrorName(Rv32PeepholeError error) noexcept
```

取窥孔优化错误码的稳定名称（用于日志与测试断言）。

- 参数 `error`：错误码。
- 返回：静态字符串。
## ASL/Emulation/Wasm/Leb128.h

#### `Leb128`（类型）

```cpp
class Leb128 final {
```

LEB128 编解码器。

#### `Leb128::Leb128`（方法）

```cpp
Leb128()
```

构造 `Leb128`：按参数初始化实例。

#### `Leb128::EncodeUInt32`（方法）

```cpp
static SizeType EncodeUInt32(UInt32 value, UInt8* output, SizeType capacity)
```

编码无符号整数。

- 参数 `value`：值。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `Leb128::DecodeUInt32`（方法）

```cpp
static bool DecodeUInt32(const UInt8* bytes, SizeType size, SizeType& consumed, UInt32& output) noexcept
```

解码无符号整数。

- 参数 `bytes`：字节起始。
- 参数 `size`：可用字节数。
- 参数 `consumed`：实际消费字节数。
- 参数 `output`：输出值。
- 返回：成功返回 true。
## ASL/Emulation/Wasm/WasmInterpreter.h

#### `WasmExecutionResult`（类型）

```cpp
struct WasmExecutionResult {
```

WASM 迷你执行结果。

#### `WasmExecutionResult::Success`（字段）

```cpp
bool Success = false
```

是否成功。

#### `WasmExecutionResult::Value`（字段）

```cpp
UInt32 Value
```

栈顶结果。

#### `WasmInterpreter`（类型）

```cpp
class WasmInterpreter final {
```

WASM 迷你解释器。

#### `WasmInterpreter::WasmInterpreter`（方法）

```cpp
WasmInterpreter()
```

构造 `WasmInterpreter`：按参数初始化实例。

#### `WasmInterpreter::Run`（方法）

```cpp
static WasmExecutionResult Run(const UInt8* bytes, SizeType size) noexcept
```

执行一段函数体字节码。

- 参数 `bytes`：字节起始（含 locals 声明）。
- 参数 `size`：字节数。
- 返回：执行结果。
## ASL/Emulation/Wasm/WasmModule.h

#### `WasmModuleInfo`（类型）

```cpp
struct WasmModuleInfo {
```

WASM 模块头解码结果。

#### `WasmModuleInfo::Valid`（字段）

```cpp
bool Valid = false
```

是否合法。

#### `WasmModuleInfo::TypeCount`（字段）

```cpp
UInt32 TypeCount
```

函数类型数。

#### `WasmModuleInfo::FunctionCount`（字段）

```cpp
UInt32 FunctionCount
```

函数数。

#### `WasmModuleInfo::SectionCount`（字段）

```cpp
UInt32 SectionCount
```

段数量。

#### `WasmModuleInfo::Consumed`（字段）

```cpp
SizeType Consumed
```

消费字节数。

#### `WasmModule`（类型）

```cpp
class WasmModule final {
```

WASM 模块头解码器。

#### `WasmModule::WasmModule`（方法）

```cpp
WasmModule()
```

构造 `WasmModule`：按参数初始化实例。

#### `WasmModule::Decode`（方法）

```cpp
static WasmModuleInfo Decode(const UInt8* bytes, SizeType size) noexcept
```

解析模块字节。

- 参数 `bytes`：字节起始。
- 参数 `size`：字节数。
- 返回：模块信息。
## ASL/Emulation/Wasm/WasmMvpInterpreter.h

#### `WasmValueType`（类型）

```cpp
enum class WasmValueType : UInt8 {
```

Wasm 值类型（字节值与二进制编码一致）。

#### `I32`（枚举值）

```cpp
I32 = 0x7F
```

32 位整数。

#### `I64`（枚举值）

```cpp
I64 = 0x7E
```

64 位整数。

#### `F32`（枚举值）

```cpp
F32 = 0x7D
```

32 位浮点。

#### `F64`（枚举值）

```cpp
F64 = 0x7C
```

64 位浮点。

#### `WasmValue`（类型）

```cpp
struct WasmValue final {
```

一个运行期值：类型 + 原始位模式。

#### `WasmValue::Type`（字段）

```cpp
WasmValueType Type = WasmValueType::I32
```

值类型。

#### `WasmValue::Bits`（字段）

```cpp
UInt64 Bits
```

原始位模式（i32/f32 只用低 32 位）。

#### `WasmValue::FromI32`（方法）

```cpp
static WasmValue FromI32(UInt32 value) noexcept
```

构造 i32 值。

- 参数 `value`：无符号 32 位值。
- 返回：类型为 I32 的值。
#### `WasmValue::FromI64`（方法）

```cpp
static WasmValue FromI64(UInt64 value) noexcept
```

构造 i64 值。

- 参数 `value`：无符号 64 位值。
- 返回：类型为 I64 的值。
#### `WasmValue::FromF32`（方法）

```cpp
static WasmValue FromF32(Float32 value) noexcept
```

构造 f32 值。

- 参数 `value`：浮点值。
- 返回：类型为 F32 的值。
#### `WasmValue::FromF64`（方法）

```cpp
static WasmValue FromF64(Float64 value) noexcept
```

构造 f64 值。

- 参数 `value`：浮点值。
- 返回：类型为 F64 的值。
#### `WasmValue::I32`（方法）

```cpp
UInt32 I32() const noexcept
```

按 i32 读取（调用方保证类型正确）。

- 返回：低 32 位。
#### `WasmValue::I32Signed`（方法）

```cpp
Int32 I32Signed() const noexcept
```

按有符号 i32 读取。

- 返回：符号扩展后的值。
#### `WasmValue::I64`（方法）

```cpp
UInt64 I64() const noexcept
```

按 i64 读取。

- 返回：64 位原值。
#### `WasmValue::I64Signed`（方法）

```cpp
Int64 I64Signed() const noexcept
```

按有符号 i64 读取。

- 返回：符号解释后的值。
#### `WasmValue::F32`（方法）

```cpp
Float32 F32() const noexcept
```

按 f32 读取。

- 返回：位模式还原的浮点。
#### `WasmValue::F64`（方法）

```cpp
Float64 F64() const noexcept
```

按 f64 读取。

- 返回：位模式还原的浮点。
#### `WasmValue::operator`（方法）

```cpp
bool operator==(const WasmValue& other) const noexcept
```

同类型相等（位模式比较）。

- 参数 `other`：另一个值。
- 返回：类型与位模式都相同返回 true。
#### `WasmFunctionSignature`（类型）

```cpp
struct WasmFunctionSignature final {
```

函数签名：参数与结果类型。

#### `WasmFunctionSignature::Parameters`（字段）

```cpp
std::vector<WasmValueType> Parameters
```

参数类型。

#### `WasmFunctionSignature::Results`（字段）

```cpp
std::vector<WasmValueType> Results
```

结果类型（MVP 最多一个）。

#### `WasmFunctionBody`（类型）

```cpp
struct WasmFunctionBody final {
```

函数体：签名索引、局部变量声明与字节码。

#### `WasmFunctionBody::TypeIndex`（字段）

```cpp
UInt32 TypeIndex
```

类型段索引。

#### `WasmFunctionBody::Locals`（字段）

```cpp
std::vector<WasmValueType> Locals
```

局部变量类型（不含参数）。

#### `WasmFunctionBody::Code`（字段）

```cpp
std::vector<UInt8> Code
```

函数体字节码（以 0x0B end 收尾）。

#### `WasmGlobal`（类型）

```cpp
struct WasmGlobal final {
```

全局变量：类型、初值与可变性。

#### `WasmGlobal::Type`（字段）

```cpp
WasmValueType Type = WasmValueType::I32
```

值类型。

#### `WasmGlobal::Value`（字段）

```cpp
WasmValue Value
```

当前值。

#### `WasmGlobal::Mutable`（字段）

```cpp
bool Mutable = false
```

是否可变（immutable 全局拒绝 global.set）。

#### `WasmExport`（类型）

```cpp
struct WasmExport final {
```

导出项：名字、种类（0=函数 1=表 2=内存 3=全局）与索引。

#### `WasmExport::Name`（字段）

```cpp
String Name
```

导出名。

#### `WasmExport::Kind`（字段）

```cpp
UInt32 Kind
```

导出种类。

#### `WasmExport::Index`（字段）

```cpp
UInt32 Index
```

种类内的索引。

#### `WasmModuleImage`（类型）

```cpp
struct WasmModuleImage final {
```

模块镜像：类型、函数、全局与一块线性内存。

#### `WasmModuleImage::Types`（字段）

```cpp
std::vector<WasmFunctionSignature> Types
```

类型段。

#### `WasmModuleImage::Functions`（字段）

```cpp
std::vector<WasmFunctionBody> Functions
```

函数段。

#### `WasmModuleImage::Table`（字段）

```cpp
std::vector<UInt32> Table
```

表（函数索引数组；`InvalidTableElement` 表示空槽）。

#### `WasmModuleImage::InvalidTableElement`（字段）

```cpp
static constexpr UInt32 InvalidTableElement = 0xFFFFFFFFu
```

表空槽标记。

#### `WasmModuleImage::Globals`（字段）

```cpp
std::vector<WasmGlobal> Globals
```

全局段。

#### `WasmModuleImage::Exports`（字段）

```cpp
std::vector<WasmExport> Exports
```

导出段。

#### `WasmModuleImage::StartFunction`（字段）

```cpp
UInt32 StartFunction = InvalidStart
```

启动函数索引；`InvalidStart` 表示没有。

#### `WasmModuleImage::InvalidStart`（字段）

```cpp
static constexpr UInt32 InvalidStart = 0xFFFFFFFFu
```

无启动函数的标记。

#### `WasmModuleImage::Memory`（字段）

```cpp
std::vector<UInt8> Memory
```

线性内存（初始内容即全部可寻址字节）。

#### `WasmCodeBuilder`（类型）

```cpp
class WasmCodeBuilder final {
```

Wasm 指令编码器：让测试与基准不必手写字节。

#### `WasmCodeBuilder::Op`（方法）

```cpp
WasmCodeBuilder& Op(UInt8 opcode)
```

追加一个原始操作码。

- 参数 `opcode`：操作码字节。
- 返回：自身引用，便于链式调用。
#### `WasmCodeBuilder::U32`（方法）

```cpp
WasmCodeBuilder& U32(UInt32 value)
```

追加无符号 LEB128 立即数。

- 参数 `value`：立即数。
- 返回：自身引用。
#### `WasmCodeBuilder::I32Const`（方法）

```cpp
WasmCodeBuilder& I32Const(Int32 value)
```

追加 i32.const。

- 参数 `value`：常量。
- 返回：自身引用。
#### `WasmCodeBuilder::I64Const`（方法）

```cpp
WasmCodeBuilder& I64Const(Int64 value)
```

追加 i64.const。

- 参数 `value`：常量。
- 返回：自身引用。
#### `WasmCodeBuilder::F32Const`（方法）

```cpp
WasmCodeBuilder& F32Const(Float32 value)
```

追加 f32.const。

- 参数 `value`：常量。
- 返回：自身引用。
#### `WasmCodeBuilder::F64Const`（方法）

```cpp
WasmCodeBuilder& F64Const(Float64 value)
```

追加 f64.const。

- 参数 `value`：常量。
- 返回：自身引用。
#### `WasmCodeBuilder::I32Extend8S`（方法）

```cpp
WasmCodeBuilder& I32Extend8S()
```

追加 i32.extend8_s。

- 返回：自身引用。
#### `WasmCodeBuilder::I32Extend16S`（方法）

```cpp
WasmCodeBuilder& I32Extend16S()
```

追加 i32.extend16_s。

- 返回：自身引用。
#### `WasmCodeBuilder::I64Extend8S`（方法）

```cpp
WasmCodeBuilder& I64Extend8S()
```

追加 i64.extend8_s。

- 返回：自身引用。
#### `WasmCodeBuilder::I64Extend16S`（方法）

```cpp
WasmCodeBuilder& I64Extend16S()
```

追加 i64.extend16_s。

- 返回：自身引用。
#### `WasmCodeBuilder::I64Extend32S`（方法）

```cpp
WasmCodeBuilder& I64Extend32S()
```

追加 i64.extend32_s。

- 返回：自身引用。
#### `WasmCodeBuilder::SaturatingTrunc`（方法）

```cpp
WasmCodeBuilder& SaturatingTrunc(UInt32 subOpcode)
```

追加 0xFC 前缀的饱和截断（0..7）。

- 参数 `subOpcode`：子操作码。
- 返回：自身引用。
#### `WasmCodeBuilder::MemoryCopy`（方法）

```cpp
WasmCodeBuilder& MemoryCopy()
```

追加 memory.copy（目标/源内存均为 0）。

- 返回：自身引用。
#### `WasmCodeBuilder::MemoryFill`（方法）

```cpp
WasmCodeBuilder& MemoryFill()
```

追加 memory.fill（内存 0）。

- 返回：自身引用。
#### `WasmCodeBuilder::Block`（方法）

```cpp
WasmCodeBuilder& Block(UInt8 blockType = 0x40)
```

追加 block。

- 参数 `blockType`：块类型字节，默认 0x40（无结果）。
- 返回：自身引用。
#### `WasmCodeBuilder::Loop`（方法）

```cpp
WasmCodeBuilder& Loop(UInt8 blockType = 0x40)
```

追加 loop。

- 参数 `blockType`：块类型字节。
- 返回：自身引用。
#### `WasmCodeBuilder::If`（方法）

```cpp
WasmCodeBuilder& If(UInt8 blockType = 0x40)
```

追加 if。

- 参数 `blockType`：块类型字节。
- 返回：自身引用。
#### `WasmCodeBuilder::Else`（方法）

```cpp
WasmCodeBuilder& Else()
```

追加 else。

- 返回：自身引用。
#### `WasmCodeBuilder::End`（方法）

```cpp
WasmCodeBuilder& End()
```

追加 end。

- 返回：自身引用。
#### `WasmCodeBuilder::Br`（方法）

```cpp
WasmCodeBuilder& Br(UInt32 depth)
```

追加 br。

- 参数 `depth`：相对控制深度。
- 返回：自身引用。
#### `WasmCodeBuilder::BrIf`（方法）

```cpp
WasmCodeBuilder& BrIf(UInt32 depth)
```

追加 br_if。

- 参数 `depth`：相对控制深度。
- 返回：自身引用。
#### `WasmCodeBuilder::BrTable`（方法）

```cpp
WasmCodeBuilder& BrTable(const std::vector<UInt32>& labels, UInt32 defaultLabel)
```

追加 br_table。

- 参数 `labels`：跳转表。
- 参数 `defaultLabel`：默认标签。
- 返回：自身引用。
#### `WasmCodeBuilder::Return`（方法）

```cpp
WasmCodeBuilder& Return()
```

追加 return。

- 返回：自身引用。
#### `WasmCodeBuilder::CallIndirect`（方法）

```cpp
WasmCodeBuilder& CallIndirect(UInt32 typeIndex, UInt32 tableIndex = 0)
```

追加 call_indirect。

- 参数 `typeIndex`：期望的函数类型索引。
- 参数 `tableIndex`：表索引（MVP 只支持 0）。
- 返回：自身引用。
#### `WasmCodeBuilder::Call`（方法）

```cpp
WasmCodeBuilder& Call(UInt32 functionIndex)
```

追加 call。

- 参数 `functionIndex`：函数索引。
- 返回：自身引用。
#### `WasmCodeBuilder::Drop`（方法）

```cpp
WasmCodeBuilder& Drop()
```

追加 drop。

- 返回：自身引用。
#### `WasmCodeBuilder::Select`（方法）

```cpp
WasmCodeBuilder& Select()
```

追加 select。

- 返回：自身引用。
#### `WasmCodeBuilder::LocalGet`（方法）

```cpp
WasmCodeBuilder& LocalGet(UInt32 index)
```

追加 local.get。

- 参数 `index`：局部变量索引。
- 返回：自身引用。
#### `WasmCodeBuilder::LocalSet`（方法）

```cpp
WasmCodeBuilder& LocalSet(UInt32 index)
```

追加 local.set。

- 参数 `index`：局部变量索引。
- 返回：自身引用。
#### `WasmCodeBuilder::LocalTee`（方法）

```cpp
WasmCodeBuilder& LocalTee(UInt32 index)
```

追加 local.tee。

- 参数 `index`：局部变量索引。
- 返回：自身引用。
#### `WasmCodeBuilder::GlobalGet`（方法）

```cpp
WasmCodeBuilder& GlobalGet(UInt32 index)
```

追加 global.get。

- 参数 `index`：全局索引。
- 返回：自身引用。
#### `WasmCodeBuilder::GlobalSet`（方法）

```cpp
WasmCodeBuilder& GlobalSet(UInt32 index)
```

追加 global.set。

- 参数 `index`：全局索引。
- 返回：自身引用。
#### `WasmCodeBuilder::MemorySize`（方法）

```cpp
WasmCodeBuilder& MemorySize()
```

追加 memory.size（页数）。

- 返回：自身引用。
#### `WasmCodeBuilder::MemoryGrow`（方法）

```cpp
WasmCodeBuilder& MemoryGrow()
```

追加 memory.grow（增量页数；失败压 -1）。

- 返回：自身引用。
#### `WasmCodeBuilder::Memory`（方法）

```cpp
WasmCodeBuilder& Memory(UInt8 opcode, UInt32 align, UInt32 offset)
```

追加一条带 memarg 的内存指令。

- 参数 `opcode`：内存操作码。
- 参数 `align`：对齐指数。
- 参数 `offset`：静态偏移。
- 返回：自身引用。
#### `WasmCodeBuilder::Code`（方法）

```cpp
const std::vector<UInt8>& Code() const noexcept
```

当前字节码。

- 返回：只读字节序列。
#### `WasmModuleBuilder`（类型）

```cpp
class WasmModuleBuilder final {
```

模块构造器：类型、函数与内存。

#### `WasmModuleBuilder::AddType`（方法）

```cpp
UInt32 AddType(std::vector<WasmValueType> parameters, std::vector<WasmValueType> results)
```

添加函数类型。

- 参数 `parameters`：参数类型。
- 参数 `results`：结果类型（最多一个）。
- 返回：类型索引。
#### `WasmModuleBuilder::AddFunction`（方法）

```cpp
UInt32 AddFunction(UInt32 typeIndex, std::vector<WasmValueType> locals, std::vector<UInt8> code)
```

添加函数。

- 参数 `typeIndex`：类型索引。
- 参数 `locals`：局部变量类型。
- 参数 `code`：函数体字节码。
- 返回：函数索引。
#### `WasmModuleBuilder::AddGlobal`（方法）

```cpp
UInt32 AddGlobal(WasmValueType type, WasmValue value, bool mutable_ = false)
```

添加全局变量。

- 参数 `type`：值类型。
- 参数 `value`：初值。
- 参数 `mutable_`：是否可变。
- 返回：全局索引。
#### `WasmModuleBuilder::SetMemory`（方法）

```cpp
void SetMemory(std::vector<UInt8> memory)
```

设置线性内存。

- 参数 `memory`：初始内存内容。
#### `WasmModuleBuilder::AddTableElement`（方法）

```cpp
UInt32 AddTableElement(UInt32 functionIndex)
```

追加一个表项（函数索引），返回表下标。

- 参数 `functionIndex`：函数索引。
- 返回：表下标。
#### `WasmModuleBuilder::AddNullTableElement`（方法）

```cpp
UInt32 AddNullTableElement()
```

追加一个空表项（调用时陷阱）。

- 返回：表下标。
#### `WasmModuleBuilder::SetTable`（方法）

```cpp
void SetTable(std::vector<UInt32> table)
```

整体设置表内容。

- 参数 `table`：函数索引数组。
#### `WasmModuleBuilder::AddExport`（方法）

```cpp
UInt32 AddExport(const String& name, UInt32 kind, UInt32 index)
```

追加导出项。

- 参数 `name`：导出名。
- 参数 `kind`：种类（0=函数 1=表 2=内存 3=全局）。
- 参数 `index`：种类内索引。
- 返回：导出项下标。
#### `WasmModuleBuilder::AddFunctionExport`（方法）

```cpp
UInt32 AddFunctionExport(const String& name, UInt32 functionIndex)
```

追加函数导出。

- 参数 `name`：导出名。
- 参数 `functionIndex`：函数索引。
- 返回：导出项下标。
#### `WasmModuleBuilder::SetStart`（方法）

```cpp
void SetStart(UInt32 functionIndex)
```

设置启动函数。

- 参数 `functionIndex`：函数索引。
#### `WasmModuleBuilder::Image`（方法）

```cpp
const WasmModuleImage& Image() const noexcept
```

取模块镜像。

- 返回：模块镜像引用。
#### `WasmModuleBuilder::TakeImage`（方法）

```cpp
WasmModuleImage TakeImage() noexcept
```

取可移动的模块镜像。

- 返回：模块镜像（移出构造器）。
#### `WasmRunOptions`（类型）

```cpp
struct WasmRunOptions final {
```

执行选项。

#### `WasmRunOptions::MaxSteps`（字段）

```cpp
SizeType MaxSteps = 10000000
```

指令步数上限。

#### `WasmRunOptions::MaxCallDepth`（字段）

```cpp
UInt32 MaxCallDepth = 256
```

调用深度上限。

#### `WasmRunOptions::MaxStack`（字段）

```cpp
SizeType MaxStack = 1u << 20
```

操作数栈元素上限。

#### `WasmExecutionEngine`（类型）

```cpp
class WasmExecutionEngine final {
```

Wasm MVP 执行引擎：一次建索引，可反复调用。

#### `WasmExecutionEngine::WasmExecutionEngine`（方法）

```cpp
explicit WasmExecutionEngine(WasmModuleImage module) : module_(std::move(module))
```

构造执行引擎并预扫描全部函数。

- 参数 `module`：模块镜像（移动进引擎，内存可被写指令修改）。
#### `WasmExecutionEngine::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

模块是否通过构造期检查。

- 返回：全部函数体可执行返回 true。
#### `WasmExecutionEngine::Error`（方法）

```cpp
const String& Error() const noexcept
```

构造期错误。

- 返回：错误文本；成功时为空。
#### `WasmExecutionEngine::Invoke`（方法）

```cpp
std::vector<WasmValue> Invoke( UInt32 functionIndex, const std::vector<WasmValue>& arguments, String& error, WasmRunOptions options = WasmRunOptions())
```

调用一个函数。

- 参数 `functionIndex`：函数索引。
- 参数 `arguments`：实参（顺序与签名一致）。
- 参数 `error`：失败原因。
- 参数 `options`：执行上限。
- 返回：返回值列表；失败时为空。
#### `WasmExecutionEngine::ReadMemory`（方法）

```cpp
std::vector<UInt8> ReadMemory(UInt32 offset, SizeType size) const
```

读取线性内存的一段字节（越界返回空，不做部分读取）。

- 参数 `offset`：起始字节偏移。
- 参数 `size`：字节数。
- 返回：拷贝出的字节；范围非法时为空。
#### `WasmExecutionEngine::WriteMemory`（方法）

```cpp
bool WriteMemory(UInt32 offset, const std::vector<UInt8>& bytes)
```

向线性内存写一段字节（越界时不写入任何字节）。

- 参数 `offset`：起始字节偏移。
- 参数 `bytes`：源字节。
- 返回：全部写入返回 true。
#### `WasmExecutionEngine::TryReadU32`（方法）

```cpp
bool TryReadU32(UInt32 offset, UInt32& value) const noexcept
```

按小端读 32 位整数。

- 参数 `offset`：字节偏移。
- 参数 `value`：输出值。
- 返回：范围合法返回 true。
#### `WasmExecutionEngine::TryReadU64`（方法）

```cpp
bool TryReadU64(UInt32 offset, UInt64& value) const noexcept
```

按小端读 64 位整数。

- 参数 `offset`：字节偏移。
- 参数 `value`：输出值。
- 返回：范围合法返回 true。
#### `WasmExecutionEngine::TryWriteU32`（方法）

```cpp
bool TryWriteU32(UInt32 offset, UInt32 value) noexcept
```

按小端写 32 位整数。

- 参数 `offset`：字节偏移。
- 参数 `value`：待写入值。
- 返回：范围合法返回 true。
#### `WasmExecutionEngine::TryWriteU64`（方法）

```cpp
bool TryWriteU64(UInt32 offset, UInt64 value) noexcept
```

按小端写 64 位整数。

- 参数 `offset`：字节偏移。
- 参数 `value`：待写入值。
- 返回：范围合法返回 true。
#### `WasmExecutionEngine::FindExport`（方法）

```cpp
const WasmExport* FindExport(const String& name) const noexcept
```

按导出名查找导出项。

- 参数 `name`：导出名。
- 返回：导出项指针；不存在为 nullptr。
#### `WasmExecutionEngine::FunctionCount`（方法）

```cpp
SizeType FunctionCount() const noexcept
```

函数数量。

- 返回：函数段条目数。
#### `WasmExecutionEngine::GlobalCount`（方法）

```cpp
SizeType GlobalCount() const noexcept
```

全局变量数量。

- 返回：全局段条目数。
#### `WasmExecutionEngine::ExportCount`（方法）

```cpp
SizeType ExportCount() const noexcept
```

导出项数量。

- 返回：导出段条目数。
#### `WasmExecutionEngine::TableSize`（方法）

```cpp
SizeType TableSize() const noexcept
```

函数表大小。

- 返回：表条目数。
#### `WasmExecutionEngine::MemoryPages`（方法）

```cpp
SizeType MemoryPages() const noexcept
```

线性内存页数（每页 64 KiB）。

- 返回：页数。
#### `WasmExecutionEngine::ExportNames`（方法）

```cpp
std::vector<String> ExportNames() const
```

按导出顺序返回全部导出名。

- 返回：名字列表。
#### `WasmExecutionEngine::HasExport`（方法）

```cpp
bool HasExport(const String& name) const noexcept
```

是否存在指定导出名。

- 参数 `name`：导出名。
- 返回：存在返回 true。
#### `WasmExecutionEngine::SignatureOf`（方法）

```cpp
const WasmFunctionSignature* SignatureOf( UInt32 functionIndex) const noexcept
```

取函数签名。

- 参数 `functionIndex`：函数索引。
- 返回：签名指针；越界为 nullptr。
#### `WasmExecutionEngine::TryGetGlobal`（方法）

```cpp
bool TryGetGlobal(UInt32 index, WasmValue& value) const noexcept
```

读取全局变量当前值。

- 参数 `index`：全局索引。
- 参数 `value`：输出值。
- 返回：索引有效返回 true。
#### `WasmExecutionEngine::IsGlobalMutable`（方法）

```cpp
bool IsGlobalMutable(UInt32 index) const noexcept
```

全局变量是否可变。

- 参数 `index`：全局索引。
- 返回：可变返回 true；越界为 false。
#### `WasmExecutionEngine::TrySetGlobal`（方法）

```cpp
bool TrySetGlobal(UInt32 index, const WasmValue& value) noexcept
```

写入可变全局变量（类型必须完全一致）。

- 参数 `index`：全局索引。
- 参数 `value`：新值。
- 返回：可写且类型匹配返回 true；不可变 / 越界 / 类型不符返回 false。
#### `WasmExecutionEngine::TryGetTableElement`（方法）

```cpp
bool TryGetTableElement(UInt32 index, UInt32& functionIndex) const noexcept
```

读取函数表条目。

- 参数 `index`：表下标。
- 参数 `functionIndex`：输出函数索引。
- 返回：表项有效返回 true；空槽或越界为 false。
#### `WasmExecutionEngine::InvokeCount`（方法）

```cpp
SizeType InvokeCount() const noexcept
```

成功返回的 host Invoke 调用次数。

- 返回：计数（构造期 start 函数不计入）。
#### `WasmExecutionEngine::TotalSteps`（方法）

```cpp
SizeType TotalSteps() const noexcept
```

成功调用累计执行的指令步数。

- 返回：步数；嵌套调用一并计入。
#### `WasmExecutionEngine::MaxStackDepth`（方法）

```cpp
SizeType MaxStackDepth() const noexcept
```

观测到的操作数栈峰值深度。

- 返回：深度（含构造期 start 函数的执行）。
#### `WasmExecutionEngine::ResetStatistics`（方法）

```cpp
void ResetStatistics() noexcept
```

清零执行统计。

#### `WasmExecutionEngine::Invoke`（方法）

```cpp
std::vector<WasmValue> Invoke( const String& name, const std::vector<WasmValue>& arguments, String& error, WasmRunOptions options = WasmRunOptions())
```

按导出名调用函数导出。

- 参数 `name`：导出名。
- 参数 `arguments`：实参。
- 参数 `error`：失败原因。
- 参数 `options`：执行上限。
- 返回：返回值列表；失败时为空。
#### `WasmExecutionEngine::Memory`（方法）

```cpp
std::vector<UInt8>& Memory() noexcept
```

线性内存（写指令会修改它）。

- 返回：可写内存字节。
#### `WasmExecutionEngine::Module`（方法）

```cpp
const WasmModuleImage& Module() const noexcept
```

只读模块镜像。

- 返回：模块引用。
## ASL/Emulation/Wasm/WasmSectionParser.h

#### `WasmSectionInfo`（类型）

```cpp
struct WasmSectionInfo final {
```

单个 WebAssembly 段的布局信息。

#### `WasmSectionInfo::Id`（字段）

```cpp
UInt8 Id
```

段 id（0 custom，1 type，2 import，3 function，4 table，5 memory，6 global，7 export，8 start，9 element，10 code，11 data，12 data-count）。

#### `WasmSectionInfo::Name`（字段）

```cpp
String Name
```

段名称。

#### `WasmSectionInfo::PayloadOffset`（字段）

```cpp
SizeType PayloadOffset
```

负载起始字节偏移。

#### `WasmSectionInfo::PayloadLength`（字段）

```cpp
SizeType PayloadLength
```

负载字节长度。

#### `WasmModuleLayout`（类型）

```cpp
struct WasmModuleLayout final {
```

WebAssembly 模块段布局。

#### `WasmModuleLayout::Valid`（字段）

```cpp
bool Valid = false
```

解析是否成功。

#### `WasmModuleLayout::Version`（字段）

```cpp
UInt32 Version
```

模块版本号（固定为 1）。

#### `WasmModuleLayout::TotalBytes`（字段）

```cpp
SizeType TotalBytes
```

模块总字节数。

#### `WasmModuleLayout::Sections`（字段）

```cpp
Collections::List<WasmSectionInfo> Sections
```

按出现顺序排列的段信息。

#### `WasmSectionParser`（类型）

```cpp
class WasmSectionParser final {
```

WebAssembly 段布局解析器。

#### `WasmSectionParser::SectionName`（方法）

```cpp
static String SectionName(UInt8 id)
```

取段 id 对应的标准名称。

- 参数 `id`：段 id。
- 返回：段名；未知 id 返回 "unknown"。
#### `WasmSectionParser::Parse`（方法）

```cpp
static bool Parse(const UInt8* bytes, SizeType size, WasmModuleLayout& output, String* error = nullptr)
```

解析字节缓冲区中的 WebAssembly 段布局。

- 参数 `bytes`：字节起始地址。
- 参数 `size`：字节数。
- 参数 `output`：输出：布局；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `WasmSectionParser::Parse`（方法）

```cpp
static bool Parse(const String& bytes, WasmModuleLayout& output, String* error = nullptr)
```

解析 String 缓冲区中的 WebAssembly 字节。

- 参数 `bytes`：原始字节文本。
- 参数 `output`：输出：布局；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `WasmSectionParser::Find`（方法）

```cpp
static const WasmSectionInfo* Find(const WasmModuleLayout& layout, UInt8 id) noexcept
```

按 id 查找首个匹配段。

- 参数 `layout`：模块布局。
- 参数 `id`：段 id。
- 返回：命中段指针；未找到返回 nullptr。
#### `WasmSectionParser::Count`（方法）

```cpp
static SizeType Count(const WasmModuleLayout& layout, UInt8 id) noexcept
```

统计指定 id 的段数量（custom 段可能多个）。

- 参数 `layout`：模块布局。
- 参数 `id`：段 id。
- 返回：段数量。
## ASL/Emulation/Wasm/WasmValidator.h

#### `WasmOpKind`（类型）

```cpp
enum class WasmOpKind : Int32 {
```

一条校验指令。

#### `Const`（枚举值）

```cpp
Const = 0
```

i32.const：压栈。

#### `Add`（枚举值）

```cpp
Add = 1
```

i32.add：弹 2 压 1。

#### `End`（枚举值）

```cpp
End = 2
```

end：不改栈。

#### `WasmValidator`（类型）

```cpp
class WasmValidator final {
```

WASM 栈校验器。

#### `WasmValidator::WasmValidator`（方法）

```cpp
WasmValidator()
```

构造校验器。

#### `WasmValidator::Step`（方法）

```cpp
Int32 Step(WasmOpKind op)
```

处理一条指令。

- 参数 `op`：操作类型。
- 返回：处理后栈深。
#### `WasmValidator::Depth`（方法）

```cpp
Int32 Depth() const noexcept
```

当前栈深。

#### `WasmValidator::Valid`（方法）

```cpp
bool Valid() const noexcept
```

是否仍有效。

#### `WasmValidator::Reset`（方法）

```cpp
void Reset()
```

重置。
