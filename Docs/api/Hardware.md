# ASL API 参考 · Hardware

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 31 |
| 方法 / 函数 | 115 |
| 字段 | 31 |
| 枚举值 | 21 |
| 符号总数 | 198 |
| 已文档化 | 198 |

## 头文件

- `ASL/Hardware/CpuBitsPerfKernels.h`
- `ASL/Hardware/CpuTopology.h`
- `ASL/Hardware/Hardware.h`
- `ASL/Hardware/HardwareInfo.h`
- `ASL/Hardware/HardwareSimulators.h`
- `ASL/Hardware/MemoryInterleave.h`
- `ASL/Hardware/MesiCoherence.h`
- `ASL/Hardware/RegisterFieldCodec.h`
- `ASL/Hardware/SmbiosParser.h`
- `ASL/Hardware/TscClock.h`
- `ASL/Hardware/VirtualDevices.h`

## ASL/Hardware/CpuBitsPerfKernels.h

#### `CpuBitsPerfKernels`（类型）

```cpp
class CpuBitsPerfKernels final {
```

硬件位图与特性统计内核。

#### `CpuBitsPerfKernels::CpuBitsPerfKernels`（方法）

```cpp
CpuBitsPerfKernels()
```

静态类，禁止实例化。

#### `CpuBitsPerfKernels::CpuBitsPerfKernelsPopCountWords`（方法）

```cpp
static SizeType CpuBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `CpuBitsPerfKernels::CpuBitsPerfKernelsTrailingZeros64`（方法）

```cpp
static int CpuBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `CpuBitsPerfKernels::CpuBitsPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType CpuBitsPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
## ASL/Hardware/CpuTopology.h

#### `CpuTopology`（类型）

```cpp
class CpuTopology final {
```

CPU 拓扑查询。

#### `CpuTopology::CpuTopology`（方法）

```cpp
CpuTopology()
```

构造 `CpuTopology`：按参数初始化实例。

#### `CpuTopology::ThreadsPerCore`（方法）

```cpp
static UInt32 ThreadsPerCore() noexcept
```

每个物理核心的逻辑线程数（SMT 层实例数）。

#### `CpuTopology::CoresPerPackage`（方法）

```cpp
static UInt32 CoresPerPackage() noexcept
```

每 package 的物理核心数（Core 层实例数）。

#### `CpuTopology::ThreadsSharingLastLevelCache`（方法）

```cpp
static UInt32 ThreadsSharingLastLevelCache() noexcept
```

共享 L3 缓存的逻辑处理器数；无 L3 返回 0。

#### `CpuTopology::NumaNodeCount`（方法）

```cpp
static UInt32 NumaNodeCount() noexcept
```

NUMA 节点数；不可用返回 1。

#### `CpuTopology::HasTopology`（方法）

```cpp
static bool HasTopology() noexcept
```

是否能拿到拓扑信息（x86 且 leaf 0xB 可用）。

## ASL/Hardware/HardwareInfo.h

#### `CpuArchitecture`（类型）

```cpp
enum class CpuArchitecture : Int32 {
```

处理器架构。

#### `Unknown`（枚举值）

```cpp
Unknown = 0
```

未知架构。

#### `X86`（枚举值）

```cpp
X86 = 1
```

32 位 x86。

#### `X64`（枚举值）

```cpp
X64 = 2
```

64 位 x86（x86-64）。

#### `Arm`（枚举值）

```cpp
Arm = 3
```

32 位 ARM。

#### `Arm64`（枚举值）

```cpp
Arm64 = 4
```

64 位 ARM。

#### `ByteOrder`（类型）

```cpp
enum class ByteOrder : Int32 {
```

字节序。

#### `Little`（枚举值）

```cpp
Little = 0
```

小端。

#### `Big`（枚举值）

```cpp
Big = 1
```

大端。

#### `CacheEntry`（类型）

```cpp
struct CacheEntry {
```

一级缓存条目。

#### `CacheEntry::Level`（字段）

```cpp
UInt32 Level
```

缓存级别（1=L1、2=L2、3=L3）。

#### `CacheEntry::Type`（字段）

```cpp
UInt32 Type
```

缓存类型：1=数据、2=指令、3=统一。

#### `CacheEntry::Size`（字段）

```cpp
UInt64 Size
```

缓存大小（字节）。

#### `CacheEntry::LineSize`（字段）

```cpp
UInt32 LineSize
```

缓存行大小（字节）。

#### `CacheEntry::Associativity`（字段）

```cpp
UInt32 Associativity
```

相联度（路数）。

#### `HardwareInfo`（类型）

```cpp
class HardwareInfo final {
```

真实硬件信息查询（无状态工具类）。

#### `HardwareInfo::HardwareInfo`（方法）

```cpp
HardwareInfo()
```

构造 `HardwareInfo`：按参数初始化实例。

#### `HardwareInfo::Architecture`（方法）

```cpp
static CpuArchitecture Architecture() noexcept
```

处理器架构。

#### `HardwareInfo::Endianness`（方法）

```cpp
static ByteOrder Endianness() noexcept
```

字节序（用联合体在运行期判定，不依赖编译期宏）。

#### `HardwareInfo::PhysicalCoreCount`（方法）

```cpp
static UInt32 PhysicalCoreCount() noexcept
```

物理核心数（不含超线程）；无能力返回 0。

#### `HardwareInfo::Caches`（方法）

```cpp
static const std::vector<CacheEntry>& Caches() noexcept
```

缓存层次列表；无能力返回空列表。

#### `HardwareInfo::FindCache`（方法）

```cpp
static const CacheEntry* FindCache(UInt32 level) noexcept
```

按级别取缓存（同名级别取第一个）；不存在返回 nullptr。

- 参数 `level`：缓存级别（1=L1、2=L2、3=L3）。
- 返回：缓存条目指针或 nullptr。
#### `HardwareInfo::CacheLineSize`（方法）

```cpp
static UInt32 CacheLineSize() noexcept
```

缓存行大小（取所有缓存中最小的非零行大小）；无信息返回 0。

#### `HardwareInfo::TotalPhysicalMemory`（方法）

```cpp
static UInt64 TotalPhysicalMemory() noexcept
```

物理内存总量（字节）；查询失败返回 0。

## ASL/Hardware/HardwareSimulators.h

#### `CacheSimulator`（类型）

```cpp
class CacheSimulator final {
```

CPU 高速缓存模拟器（组相联 + LRU）。

#### `CacheSimulator::CacheSimulator`（方法）

```cpp
CacheSimulator(SizeType wayCount, SizeType setCount) : sets_(setCount < 1 ? 1 : setCount) , wayCount_(wayCount < 1 ? 1 : wayCount)
```

构造缓存。

- 参数 `wayCount`：每组路数（相联度）。
- 参数 `setCount`：组数。
#### `CacheSimulator::Access`（方法）

```cpp
bool Access(UInt64 address)
```

访问一个地址（读或写，本模型不区分）。

- 参数 `address`：内存地址。
- 返回：命中返回 true。
#### `CacheSimulator::Peek`（方法）

```cpp
bool Peek(UInt64 address) const
```

查询某地址当前是否缓存命中（不更新 LRU，不计数）。

- 参数 `address`：内存地址。
- 返回：命中返回 true。
#### `CacheSimulator::Hits`（方法）

```cpp
UInt64 Hits() const noexcept
```

命中数。

#### `CacheSimulator::Misses`（方法）

```cpp
UInt64 Misses() const noexcept
```

缺失数。

#### `CacheSimulator::Evictions`（方法）

```cpp
UInt64 Evictions() const noexcept
```

驱逐数。

#### `CacheSimulator::Accesses`（方法）

```cpp
UInt64 Accesses() const noexcept
```

访问总数。

#### `CacheSimulator::Clear`（方法）

```cpp
void Clear()
```

清空缓存与统计。

#### `DramAccessKind`（类型）

```cpp
enum class DramAccessKind : Int32 {
```

一次 DRAM 访问的结果分类。

#### `RowHit`（枚举值）

```cpp
RowHit = 0
```

命中已打开行。

#### `RowMiss`（枚举值）

```cpp
RowMiss = 1
```

该 bank 未打开任何行（activate）。

#### `RowConflict`（枚举值）

```cpp
RowConflict = 2
```

换行（precharge + activate）。

#### `DramSimulator`（类型）

```cpp
class DramSimulator final {
```

DRAM 行缓冲模拟器。

#### `DramSimulator::DramSimulator`（方法）

```cpp
DramSimulator(SizeType bankCount, UInt64 rowSize) : bankCount_(bankCount < 1 ? 1 : bankCount) , rowSize_(rowSize < 1 ? 1 : rowSize) , openRow_(bankCount_ < 1 ? 1 : bankCount_, -1)
```

构造模拟器。

- 参数 `bankCount`：bank 数量。
- 参数 `rowSize`：每行字节数。
#### `DramSimulator::Access`（方法）

```cpp
DramAccessKind Access(UInt64 address)
```

访问一个地址。

- 参数 `address`：内存地址。
- 返回：访问分类。
#### `DramSimulator::RowHits`（方法）

```cpp
UInt64 RowHits() const noexcept
```

行命中次数。

#### `DramSimulator::RowMisses`（方法）

```cpp
UInt64 RowMisses() const noexcept
```

行缺失次数。

#### `DramSimulator::RowConflicts`（方法）

```cpp
UInt64 RowConflicts() const noexcept
```

行冲突次数。

#### `DramSimulator::Accesses`（方法）

```cpp
UInt64 Accesses() const noexcept
```

访问总次数。

#### `DramSimulator::Clear`（方法）

```cpp
void Clear()
```

清空状态与统计。

#### `PipeOpcode`（类型）

```cpp
enum class PipeOpcode : Int32 {
```

流水线指令操作类型。

#### `Alu`（枚举值）

```cpp
Alu = 0
```

算术逻辑运算，latency 2。

#### `Load`（枚举值）

```cpp
Load = 1
```

加载，latency 3。

#### `Store`（枚举值）

```cpp
Store = 2
```

存储，无输出。

#### `BranchTaken`（枚举值）

```cpp
BranchTaken = 3
```

taken 分支，触发 2 周期冲刷。

#### `PipelineInstruction`（类型）

```cpp
struct PipelineInstruction {
```

一条流水线指令。

#### `PipelineInstruction::Op`（字段）

```cpp
PipeOpcode Op = PipeOpcode::Alu
```

操作类型。

#### `PipelineInstruction::Dependency`（字段）

```cpp
Int32 Dependency = -1
```

依赖的指令下标，-1 表示无依赖。

#### `PipelineResult`（类型）

```cpp
struct PipelineResult {
```

流水线模拟结果。

#### `PipelineResult::TotalCycles`（字段）

```cpp
SizeType TotalCycles
```

总周期数。

#### `PipelineResult::StallCycles`（字段）

```cpp
SizeType StallCycles
```

数据冒险停顿周期。

#### `PipelineResult::FlushCycles`（字段）

```cpp
SizeType FlushCycles
```

控制冒险冲刷周期。

#### `PipelineSimulator`（类型）

```cpp
class PipelineSimulator final {
```

5 级顺序流水线模拟器。

#### `PipelineSimulator::PipelineSimulator`（方法）

```cpp
PipelineSimulator()
```

构造 `PipelineSimulator`：按参数初始化实例。

#### `PipelineSimulator::Simulate`（方法）

```cpp
static PipelineResult Simulate(const std::vector<PipelineInstruction>& instructions)
```

模拟一段指令序列。

- 参数 `instructions`：指令列表（顺序发射）。
- 返回：总周期与冒险统计。
#### `BranchPredictor`（类型）

```cpp
class BranchPredictor final {
```

分支预测器（bimodal 或 gshare）。

#### `BranchPredictor::BranchPredictor`（方法）

```cpp
BranchPredictor(bool gshare, SizeType tableSize, UInt32 historyBits = 4) : mode_(gshare ? Mode::Gshare : Mode::Bimodal) , historyBits_(historyBits == 0 ? 1 : (historyBits > 31 ? 31 : historyBits))
```

构造预测器。

- 参数 `gshare`：true 使用 gshare，false 使用 bimodal。
- 参数 `tableSize`：计数器表大小；gshare 下会向上取到 2 的幂。
- 参数 `historyBits`：全局历史位数（默认 4）。
#### `BranchPredictor::Predict`（方法）

```cpp
bool Predict(UInt64 address) const
```

预测某地址处分支是否 taken（不改变状态）。

- 参数 `address`：分支地址。
- 返回：预测 taken 返回 true。
#### `BranchPredictor::Update`（方法）

```cpp
void Update(UInt64 address, bool taken)
```

用实际方向更新预测器。

- 参数 `address`：分支地址。
- 参数 `taken`：实际是否 taken。
#### `BranchPredictor::PredictAndUpdate`（方法）

```cpp
bool PredictAndUpdate(UInt64 address, bool taken)
```

预测并更新（一步完成，便于逐指令模拟）。

- 参数 `address`：分支地址。
- 参数 `taken`：实际是否 taken。
- 返回：预测是否 taken。
#### `BranchPredictor::Mispredictions`（方法）

```cpp
UInt64 Mispredictions() const noexcept
```

误预测次数。

#### `BranchPredictor::Reset`（方法）

```cpp
void Reset()
```

清空表与历史（保留配置）。

#### `PageTableWalker`（类型）

```cpp
class PageTableWalker final {
```

二级页表遍历器 + TLB。

#### `PageTableWalker::PageTableWalker`（方法）

```cpp
PageTableWalker(SizeType l1Size = 8, SizeType l2Size = 16, SizeType tlbCapacity = 8) : l2Size_(l2Size < 1 ? 1 : l2Size) , l1_(l1Size < 1 ? 1 : l1Size, nullptr) , tlbCapacity_(tlbCapacity < 1 ? 1 : tlbCapacity)
```

构造页表。

- 参数 `l1Size`：一级表项数。
- 参数 `l2Size`：每个二级表大小。
- 参数 `tlbCapacity`：TLB 容量。
#### `PageTableWalker::~PageTableWalker`（方法）

```cpp
~PageTableWalker()
```

析构：释放二级表。

#### `PageTableWalker::PageTableWalker`（方法）

```cpp
PageTableWalker(const PageTableWalker&)
```

禁止拷贝（持有裸指针）。

#### `PageTableWalker::operator`（方法）

```cpp
PageTableWalker& operator=(const PageTableWalker&)
```

禁止拷贝赋值。

#### `PageTableWalker::Map`（方法）

```cpp
bool Map(UInt64 vpn, UInt64 frame)
```

建立映射。

- 参数 `vpn`：虚拟页号。
- 参数 `frame`：物理页框号。
- 返回：vpn 合法返回 true。
#### `PageTableWalker::Translate`（方法）

```cpp
bool Translate(UInt64 vpn, UInt64& frame)
```

地址转换。

- 参数 `vpn`：虚拟页号。
- 参数 `frame`：输出页框号。
- 返回：转换成功返回 true。
#### `PageTableWalker::IsMapped`（方法）

```cpp
bool IsMapped(UInt64 vpn) const
```

查询映射是否存在（不查 TLB、不计统计）。

- 参数 `vpn`：虚拟页号。
- 返回：存在返回 true。
#### `PageTableWalker::TlbHits`（方法）

```cpp
UInt64 TlbHits() const noexcept
```

TLB 命中数。

#### `PageTableWalker::PageFaults`（方法）

```cpp
UInt64 PageFaults() const noexcept
```

缺页次数。

#### `PageTableWalker::TlbSize`（方法）

```cpp
SizeType TlbSize() const noexcept
```

TLB 当前条目数。

#### `PageTableWalker::Clear`（方法）

```cpp
void Clear()
```

清空全部映射与统计。

#### `EccDecodeResult`（类型）

```cpp
struct EccDecodeResult {
```

解码结果。

#### `EccDecodeResult::Data`（字段）

```cpp
UInt32 Data
```

纠正后的数据（低 26 位有效）。

#### `EccDecodeResult::SingleBitError`（字段）

```cpp
bool SingleBitError = false
```

是否检测到单比特错误（已被纠正）。

#### `EccDecodeResult::DoubleBitError`（字段）

```cpp
bool DoubleBitError = false
```

是否检测到双比特错误（不可纠正）。

#### `EccSimulator`（类型）

```cpp
class EccSimulator final {
```

SECDED (32,26) 编解码器。

#### `EccSimulator::EccSimulator`（方法）

```cpp
EccSimulator()
```

构造 `EccSimulator`：按参数初始化实例。

#### `EccSimulator::Encode`（方法）

```cpp
static UInt32 Encode(UInt32 data) noexcept
```

编码 26 位数据为 32 位 SECDED 码字。

- 参数 `data`：数据（低 26 位有效）。
- 返回：32 位码字。
#### `EccSimulator::Decode`（方法）

```cpp
static EccDecodeResult Decode(UInt32 code) noexcept
```

解码 32 位码字。

- 参数 `code`：码字。
- 返回：解码结果（含错误标志）。
## ASL/Hardware/MemoryInterleave.h

#### `InterleaveSplit`（类型）

```cpp
struct InterleaveSplit {
```

地址拆分结果。

#### `InterleaveSplit::Channel`（字段）

```cpp
UInt32 Channel
```

通道号。

#### `InterleaveSplit::Rank`（字段）

```cpp
UInt32 Rank
```

rank 号。

#### `InterleaveSplit::Offset`（字段）

```cpp
UInt64 Offset
```

行内偏移（字节）。

#### `MemoryInterleave`（类型）

```cpp
class MemoryInterleave final {
```

可配置的地址交织拆分器。

#### `MemoryInterleave::MemoryInterleave`（方法）

```cpp
MemoryInterleave(UInt32 channelBits, UInt32 rankBits, UInt32 lineOffsetBits = 8) : channelBits_(channelBits > 16 ? 16 : channelBits) , rankBits_(rankBits > 16 ? 16 : rankBits) , lineOffsetBits_(lineOffsetBits > 32 ? 32 : lineOffsetBits)
```

构造拆分器。

- 参数 `channelBits`：通道位数，0 表示单通道。
- 参数 `rankBits`：rank 位数，0 表示单 rank。
- 参数 `lineOffsetBits`：缓存行偏移位数（默认 8）。
#### `MemoryInterleave::Decode`（方法）

```cpp
InterleaveSplit Decode(UInt64 address) const noexcept
```

拆分一个物理地址。

- 参数 `address`：物理地址。
- 返回：channel/rank/offset 三元组。
#### `MemoryInterleave::ChannelCount`（方法）

```cpp
UInt64 ChannelCount() const noexcept
```

通道数。

#### `MemoryInterleave::RankCount`（方法）

```cpp
UInt64 RankCount() const noexcept
```

rank 数。

## ASL/Hardware/MesiCoherence.h

#### `MesiState`（类型）

```cpp
enum class MesiState : UInt8 {
```

MESI 缓存行状态。

#### `Invalid`（枚举值）

```cpp
Invalid = 0
```

无效：本核没有这行。

#### `Shared`（枚举值）

```cpp
Shared = 1
```

共享：可能与其它核共有，数据干净。

#### `Exclusive`（枚举值）

```cpp
Exclusive = 2
```

独占：仅本核持有且数据干净（写可直接静默升级）。

#### `Modified`（枚举值）

```cpp
Modified = 3
```

已修改：本核持有且数据脏（写回后才能被他人共享）。

#### `MesiStatistics`（类型）

```cpp
struct MesiStatistics final {
```

MESI 协议运行统计。

#### `MesiStatistics::ReadHits`（字段）

```cpp
UInt64 ReadHits
```

读命中（S/E/M 状态下读）。

#### `MesiStatistics::ReadMisses`（字段）

```cpp
UInt64 ReadMisses
```

读缺失（触发 BusRd）。

#### `MesiStatistics::WriteHits`（字段）

```cpp
UInt64 WriteHits
```

写命中：M 直接写、E 静默升级、S 经 BusUpgr 升级。

#### `MesiStatistics::WriteMisses`（字段）

```cpp
UInt64 WriteMisses
```

写缺失（触发 BusRdX）。

#### `MesiStatistics::BusReads`（字段）

```cpp
UInt64 BusReads
```

BusRd 事务数（读缺失）。

#### `MesiStatistics::BusReadExclusive`（字段）

```cpp
UInt64 BusReadExclusive
```

BusRdX 事务数（写缺失）。

#### `MesiStatistics::BusUpgrades`（字段）

```cpp
UInt64 BusUpgrades
```

BusUpgr 事务数（S 态写命中升级）。

#### `MesiStatistics::Writebacks`（字段）

```cpp
UInt64 Writebacks
```

写回次数（M 行被侦听降级或被驱逐）。

#### `MesiStatistics::Invalidations`（字段）

```cpp
UInt64 Invalidations
```

远端失效次数（他人写时本核 S/E/M → I）。

#### `MesiStatistics::Evictions`（字段）

```cpp
UInt64 Evictions
```

行驱逐次数（直接映射冲突替换）。

#### `MesiStatistics::SharedTransfers`（字段）

```cpp
UInt64 SharedTransfers
```

共享迁移次数（M/E → S，数据经总线交给请求方）。

#### `MesiCoherence`（类型）

```cpp
class MesiCoherence final {
```

多核 MESI 缓存一致性模拟器：N 个直接映射缓存 + 共享总线。

- 说明：纯软件模型：不访问真实硬件、无时序；全部行为可由教科书状态表独立 复算（测试即按状态表手工推演每一步的统计值）。行映射：行号 = 地址 mod 行数，tag = 地址 / 行数；每个地址即一个完整缓存行。
#### `MesiCoherence::MesiCoherence`（方法）

```cpp
MesiCoherence(UInt32 coreCount, UInt32 linesPerCore = 64)
```

构造一致性域。

- 参数 `coreCount`：核数（≥1，不足按 1 处理）。
- 参数 `linesPerCore`：每核缓存行数（直接映射，≥1）。
#### `MesiCoherence::Reset`（方法）

```cpp
void Reset(UInt32 coreCount, UInt32 linesPerCore)
```

重建一致性域（核数/行数/统计/行状态全部清零）。

- 参数 `coreCount`：核数。
- 参数 `linesPerCore`：每核行数。
#### `MesiCoherence::Read`（方法）

```cpp
void Read(UInt32 core, UInt64 address)
```

核 读取一个地址。

- 参数 `core`：核编号（越界按模运算折回，与缓存数组的槽位处理一致）。
- 参数 `address`：地址（即缓存行标识）。
#### `MesiCoherence::Write`（方法）

```cpp
void Write(UInt32 core, UInt64 address)
```

核 写一个地址。

- 参数 `core`：核编号。
- 参数 `address`：地址。
#### `MesiCoherence::LineState`（方法）

```cpp
MesiState LineState(UInt32 core, UInt64 address) const
```

查询某核某地址的行状态（不产生访存副作用）。

- 参数 `core`：核编号。
- 参数 `address`：地址。
- 返回：当前 MESI 状态。
#### `MesiCoherence::CoreCount`（方法）

```cpp
SizeType CoreCount() const noexcept
```

核数。

#### `MesiCoherence::LinesPerCore`（方法）

```cpp
SizeType LinesPerCore() const noexcept
```

每核行数。

#### `MesiCoherence::Statistics`（方法）

```cpp
const MesiStatistics& Statistics() const noexcept
```

统计快照。

## ASL/Hardware/RegisterFieldCodec.h

#### `RegisterFieldCodec`（类型）

```cpp
class RegisterFieldCodec final {
```

寄存器位域编解码器。

#### `RegisterFieldCodec::RegisterFieldCodec`（方法）

```cpp
explicit RegisterFieldCodec(UInt32 wordBits = 32) : wordBits_(wordBits == 64 ? 64 : 32)
```

构造编解码器。

- 参数 `wordBits`：字宽，32 或 64。
#### `RegisterFieldCodec::AddField`（方法）

```cpp
bool AddField(UInt32 offset, UInt32 width)
```

添加一个位域。

- 参数 `offset`：最低位下标。
- 参数 `width`：位宽。
- 返回：合法返回 true。
#### `RegisterFieldCodec::Extract`（方法）

```cpp
bool Extract(UInt64 word, SizeType fieldIndex, UInt64& output) const
```

提取某字段。

- 参数 `word`：寄存器字。
- 参数 `fieldIndex`：字段下标。
- 参数 `output`：字段值。
- 返回：字段下标合法返回 true。
#### `RegisterFieldCodec::Pack`（方法）

```cpp
bool Pack(UInt64 word, SizeType fieldIndex, UInt64 value, UInt64& output) const
```

把值写入某字段（保留其他位）。

- 参数 `word`：原始字。
- 参数 `fieldIndex`：字段下标。
- 参数 `value`：字段值（超出位宽的部分被截断）。
- 参数 `output`：结果字。
- 返回：字段下标合法返回 true。
#### `RegisterFieldCodec::Mask`（方法）

```cpp
UInt64 Mask(SizeType fieldIndex) const
```

某字段的位掩码。

- 参数 `fieldIndex`：字段下标。
- 返回：掩码；下标非法返回 0。
#### `RegisterFieldCodec::FieldCount`（方法）

```cpp
SizeType FieldCount() const noexcept
```

字段数量。

## ASL/Hardware/SmbiosParser.h

#### `SmbiosStructure`（类型）

```cpp
struct SmbiosStructure {
```

一条 SMBIOS 结构。

#### `SmbiosStructure::Type`（字段）

```cpp
UInt8 Type
```

结构类型（0=BIOS、1=System、2=Baseboard、4=Processor、17=Memory Device）。

#### `SmbiosStructure::Handle`（字段）

```cpp
UInt16 Handle
```

句柄。

#### `SmbiosStructure::FormattedLength`（字段）

```cpp
UInt32 FormattedLength
```

格式化区长度（不含 type/length/handle 自身，即 length-4）。

#### `SmbiosStructure::Strings`（字段）

```cpp
std::vector<std::vector<char>> Strings
```

字符串列表（按 1 起编号顺序）。

#### `SmbiosParser`（类型）

```cpp
class SmbiosParser final {
```

SMBIOS 结构表解析器（无状态工具类）。

#### `SmbiosParser::SmbiosParser`（方法）

```cpp
SmbiosParser()
```

构造 `SmbiosParser`：按参数初始化实例。

#### `SmbiosParser::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, std::vector<SmbiosStructure>& output)
```

解析 structure table。

- 参数 `data`：字节起始。
- 参数 `size`：字节数。
- 参数 `output`：输出结构列表。
- 返回：至少解析出一条结构返回 true。
#### `SmbiosParser::StringAt`（方法）

```cpp
static const char* StringAt(const SmbiosStructure& structure, SizeType index)
```

取某条第 index 个字符串（空指针安全）。

- 参数 `structure`：结构。
- 参数 `index`：从 0 起的下标。
- 返回：字符串指针，不存在返回空串。
## ASL/Hardware/TscClock.h

#### `TscClock`（类型）

```cpp
class TscClock final {
```

TSC 时钟工具。

#### `TscClock::TscClock`（方法）

```cpp
TscClock()
```

构造 `TscClock`：按参数初始化实例。

#### `TscClock::Frequency`（方法）

```cpp
static UInt64 Frequency() noexcept
```

TSC 频率（Hz）；优先标定值，其次 CPUID。

#### `TscClock::FrequencyFromCpuidExposed`（方法）

```cpp
static UInt64 FrequencyFromCpuidExposed() noexcept
```

仅用 CPUID 0x15 推算的频率（Hz），供交叉验证。

#### `TscClock::Now`（方法）

```cpp
static UInt64 Now() noexcept
```

读当前 TSC 计数。

- 返回：TSC 计数；非 x86 返回 0。
#### `TscClock::TicksToNanoseconds`（方法）

```cpp
static UInt64 TicksToNanoseconds(UInt64 ticks) noexcept
```

把周期差换算为纳秒。

- 参数 `ticks`：周期数。
- 返回：纳秒；频率未知返回 0。
## ASL/Hardware/VirtualDevices.h

#### `VirtualUart`（类型）

```cpp
class VirtualUart final {
```

虚拟 UART（FIFO 模型）。

#### `VirtualUart::VirtualUart`（方法）

```cpp
explicit VirtualUart(SizeType depth = 8) : depth_(depth < 1 ? 1 : depth)
```

构造 UART。

- 参数 `depth`：FIFO 深度。
#### `VirtualUart::Write`（方法）

```cpp
bool Write(UInt8 value)
```

发送一字节。

- 参数 `value`：字节。
- 返回：入队成功返回 true；FIFO 满返回 false。
#### `VirtualUart::Read`（方法）

```cpp
bool Read(UInt8& value)
```

接收一字节。

- 参数 `value`：输出字节。
- 返回：成功返回 true；RX 空返回 false。
#### `VirtualUart::Inject`（方法）

```cpp
bool Inject(UInt8 value)
```

外部注入一个接收字节。

- 参数 `value`：字节。
- 返回：入队成功返回 true；RX 满返回 false。
#### `VirtualUart::TxOverflow`（方法）

```cpp
UInt64 TxOverflow() const noexcept
```

TX 溢出次数。

#### `VirtualUart::RxUnderflow`（方法）

```cpp
UInt64 RxUnderflow() const noexcept
```

RX 下溢次数。

#### `VirtualUart::TxCount`（方法）

```cpp
UInt64 TxCount() const noexcept
```

成功写入 TX 的字节数。

#### `VirtualUart::TxSize`（方法）

```cpp
SizeType TxSize() const noexcept
```

TX 当前深度。

#### `VirtualUart::RxSize`（方法）

```cpp
SizeType RxSize() const noexcept
```

RX 当前深度。

#### `VirtualI2cBus`（类型）

```cpp
class VirtualI2cBus final {
```

虚拟 I2C 总线。

#### `VirtualI2cBus::VirtualI2cBus`（方法）

```cpp
explicit VirtualI2cBus(SizeType regCount = 8) : slots_(128, nullptr) , regCount_(regCount < 1 ? 1 : regCount)
```

构造总线。

- 参数 `regCount`：每个从设备的寄存器数。
#### `VirtualI2cBus::~VirtualI2cBus`（方法）

```cpp
~VirtualI2cBus()
```

析构：释放从设备。

#### `VirtualI2cBus::VirtualI2cBus`（方法）

```cpp
VirtualI2cBus(const VirtualI2cBus&)
```

禁止拷贝（持有裸指针）。

#### `VirtualI2cBus::operator`（方法）

```cpp
VirtualI2cBus& operator=(const VirtualI2cBus&)
```

禁止拷贝赋值。

#### `VirtualI2cBus::Attach`（方法）

```cpp
bool Attach(UInt32 address)
```

挂载一个从设备。

- 参数 `address`：7 位地址。
- 返回：地址合法且未占用返回 true。
#### `VirtualI2cBus::Write`（方法）

```cpp
bool Write(UInt32 address, UInt8 value)
```

向设备写一字节。

- 参数 `address`：7 位地址。
- 参数 `value`：字节。
- 返回：成功返回 true；无设备返回 false（NAK）。
#### `VirtualI2cBus::Read`（方法）

```cpp
bool Read(UInt32 address, UInt8& value)
```

从设备读一字节（当前指针处）。

- 参数 `address`：7 位地址。
- 参数 `value`：输出字节。
- 返回：成功返回 true；无设备返回 false（NAK）。
#### `VirtualI2cBus::Seek`（方法）

```cpp
bool Seek(UInt32 address, SizeType pointer)
```

设置寄存器指针。

- 参数 `address`：7 位地址。
- 参数 `pointer`：寄存器下标（取模）。
- 返回：成功返回 true。
#### `VirtualI2cBus::WriteCount`（方法）

```cpp
UInt64 WriteCount() const noexcept
```

成功写入次数。

#### `VirtualI2cBus::NakCount`（方法）

```cpp
UInt64 NakCount() const noexcept
```

NAK 次数。

#### `VirtualI2cBus::HasDevice`（方法）

```cpp
bool HasDevice(UInt32 address) const
```

是否挂载了某地址的设备。

#### `VirtualTimer`（类型）

```cpp
class VirtualTimer final {
```

虚拟可编程定时器。

#### `VirtualTimer::VirtualTimer`（方法）

```cpp
VirtualTimer(UInt32 prescaler, UInt32 reload, bool autoReload) : prescaler_(prescaler < 1 ? 1 : prescaler) , reload_(reload) , autoReload_(autoReload) , counter_(reload)
```

构造定时器。

- 参数 `prescaler`：预分频系数（>=1）。
- 参数 `reload`：重载值。
- 参数 `autoReload`：是否自动重载。
#### `VirtualTimer::Tick`（方法）

```cpp
void Tick(UInt32 cycles)
```

推进 n 个总线周期。

- 参数 `cycles`：周期数。
#### `VirtualTimer::Interrupts`（方法）

```cpp
UInt64 Interrupts() const noexcept
```

中断次数。

#### `VirtualTimer::Counter`（方法）

```cpp
UInt32 Counter() const noexcept
```

当前计数值。

#### `VirtualTimer::Stopped`（方法）

```cpp
bool Stopped() const noexcept
```

是否已停止。

#### `VirtualTimer::Reload`（方法）

```cpp
void Reload()
```

重新装载计数值并清除停止标志。

#### `GpioPull`（类型）

```cpp
enum class GpioPull : Int32 {
```

引脚上下拉配置。

#### `None`（枚举值）

```cpp
None = 0
```

无上下拉。

#### `Up`（枚举值）

```cpp
Up = 1
```

上拉（默认高）。

#### `Down`（枚举值）

```cpp
Down = 2
```

下拉（默认低）。

#### `VirtualGpio`（类型）

```cpp
class VirtualGpio final {
```

虚拟 GPIO 控制器。

#### `VirtualGpio::VirtualGpio`（方法）

```cpp
explicit VirtualGpio(SizeType pinCount) : pinCount_(pinCount < 1 ? 1 : pinCount) , direction_(pinCount_ < 1 ? 1 : pinCount_, 0) , level_(pinCount_ < 1 ? 1 : pinCount_, 0) , pull_(pinCount_ < 1 ? 1 : pinCount_, GpioPull::None) , risingEdges_(pinCount_ < 1 ? 1 : pinCount_, 0) , fallingEdges_(pinCou...
```

构造控制器。

- 参数 `pinCount`：引脚数。
#### `VirtualGpio::SetDirection`（方法）

```cpp
bool SetDirection(SizeType pin, bool output)
```

设置引脚方向。

- 参数 `pin`：引脚号。
- 参数 `output`：true 为输出。
- 返回：合法返回 true。
#### `VirtualGpio::SetPull`（方法）

```cpp
bool SetPull(SizeType pin, GpioPull pull)
```

设置上拉/下拉。

- 参数 `pin`：引脚号。
- 参数 `pull`：上下拉配置。
- 返回：合法返回 true。
#### `VirtualGpio::Write`（方法）

```cpp
bool Write(SizeType pin, bool high)
```

写输出电平（仅输出引脚）。

- 参数 `pin`：引脚号。
- 参数 `high`：是否高电平。
- 返回：合法且为输出引脚返回 true。
#### `VirtualGpio::Read`（方法）

```cpp
bool Read(SizeType pin) const
```

读引脚电平。

- 参数 `pin`：引脚号。
- 返回：高电平返回 true；越界返回 false。
#### `VirtualGpio::RisingEdges`（方法）

```cpp
UInt32 RisingEdges(SizeType pin) const
```

上升沿计数。

#### `VirtualGpio::FallingEdges`（方法）

```cpp
UInt32 FallingEdges(SizeType pin) const
```

下降沿计数。

#### `VirtualGpio::PinCount`（方法）

```cpp
SizeType PinCount() const noexcept
```

引脚数。
