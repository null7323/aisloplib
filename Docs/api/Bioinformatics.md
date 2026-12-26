# ASL API 参考 · Bioinformatics

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 7 |
| 类型 / 别名 | 18 |
| 方法 / 函数 | 61 |
| 字段 | 30 |
| 枚举值 | 22 |
| 符号总数 | 131 |
| 已文档化 | 131 |

## 头文件

- `ASL/Bioinformatics/Alignment.h`
- `ASL/Bioinformatics/Bioinformatics.h`
- `ASL/Bioinformatics/GeneticCode.h`
- `ASL/Bioinformatics/GenomePerfKernels.h`
- `ASL/Bioinformatics/Phylogenetics.h`
- `ASL/Bioinformatics/Sequence.h`
- `ASL/Bioinformatics/SequenceAlgorithms.h`

## ASL/Bioinformatics/Alignment.h

#### `AlignmentResult`（类型）

```cpp
struct AlignmentResult final {
```

序列比对结果。

#### `AlignmentResult::Score`（字段）

```cpp
Int32 Score
```

比对得分。

#### `AlignmentResult::AlignedA`（字段）

```cpp
String AlignedA
```

带空位的序列 A。

#### `AlignmentResult::AlignedB`（字段）

```cpp
String AlignedB
```

带空位的序列 B。

#### `AlignmentResult::StartA`（字段）

```cpp
SizeType StartA
```

A 的比对起点（0 基）。

#### `AlignmentResult::StartB`（字段）

```cpp
SizeType StartB
```

B 的比对起点（0 基）。

#### `Alignment`（类型）

```cpp
class Alignment final {
```

动态规划序列比对。

#### `Alignment::Alignment`（方法）

```cpp
Alignment()
```

禁用实例化，全部是静态函数。

#### `Alignment::NeedlemanWunsch`（方法）

```cpp
static AlignmentResult NeedlemanWunsch( const StringView& first, const StringView& second, Int32 matchScore = 2, Int32 mismatchScore = -1, Int32 gapScore = -2)
```

Needleman-Wunsch 全局比对。

- 参数 `first`：序列 A。
- 参数 `second`：序列 B。
- 参数 `matchScore`：匹配得分。
- 参数 `mismatchScore`：错配得分。
- 参数 `gapScore`：空位得分（通常为负）。
- 返回：全局比对结果。
#### `Alignment::SmithWaterman`（方法）

```cpp
static AlignmentResult SmithWaterman( const StringView& first, const StringView& second, Int32 matchScore = 2, Int32 mismatchScore = -1, Int32 gapScore = -2)
```

Smith-Waterman 局部比对。

- 参数 `first`：序列 A。
- 参数 `second`：序列 B。
- 参数 `matchScore`：匹配得分。
- 参数 `mismatchScore`：错配得分。
- 参数 `gapScore`：空位得分（通常为负）。
- 返回：得分最高的局部比对；全为负分时返回空比对。
#### `Alignment::EditDistance`（方法）

```cpp
static Int32 EditDistance(const StringView& first, const StringView& second)
```

Levenshtein 编辑距离（插入 / 删除 / 替换代价均为 1）。

- 参数 `first`：序列 A。
- 参数 `second`：序列 B。
- 返回：编辑距离。
#### `Alignment::Identity`（方法）

```cpp
static Float64 Identity(const AlignmentResult& result) noexcept
```

比对一致率（不含空位列）。

- 参数 `result`：比对结果。
- 返回：相同字符占对齐长度的比例；空比对返回 0。
## ASL/Bioinformatics/GeneticCode.h

#### `AminoAcid`（类型）

```cpp
enum class AminoAcid : UInt8 {
```

标准氨基酸及终止/未知状态。底层固定为 UInt8，便于直接当作各静态表的索引； 枚举序与残基质量表、代号表严格一一对应，新增成员必须同步三张表。

#### `Alanine`（枚举值）

```cpp
Alanine = 0,   ///< 丙氨酸，A
```

枚举值 `Alanine`。

#### `Arginine`（枚举值）

```cpp
Arginine,      ///< 精氨酸，R
```

枚举值 `Arginine`。

#### `Asparagine`（枚举值）

```cpp
Asparagine,    ///< 天冬酰胺，N
```

枚举值 `Asparagine`。

#### `AsparticAcid`（枚举值）

```cpp
AsparticAcid,  ///< 天冬氨酸，D
```

枚举值 `AsparticAcid`。

#### `Cysteine`（枚举值）

```cpp
Cysteine,      ///< 半胱氨酸，C
```

枚举值 `Cysteine`。

#### `GlutamicAcid`（枚举值）

```cpp
GlutamicAcid,  ///< 谷氨酸，E
```

枚举值 `GlutamicAcid`。

#### `Glutamine`（枚举值）

```cpp
Glutamine,     ///< 谷氨酰胺，Q
```

枚举值 `Glutamine`。

#### `Glycine`（枚举值）

```cpp
Glycine,       ///< 甘氨酸，G
```

枚举值 `Glycine`。

#### `Histidine`（枚举值）

```cpp
Histidine,     ///< 组氨酸，H
```

枚举值 `Histidine`。

#### `Isoleucine`（枚举值）

```cpp
Isoleucine,    ///< 异亮氨酸，I
```

枚举值 `Isoleucine`。

#### `Leucine`（枚举值）

```cpp
Leucine,       ///< 亮氨酸，L
```

枚举值 `Leucine`。

#### `Lysine`（枚举值）

```cpp
Lysine,        ///< 赖氨酸，K
```

枚举值 `Lysine`。

#### `Methionine`（枚举值）

```cpp
Methionine,    ///< 甲硫氨酸，M（同时是起始密码子）
```

枚举值 `Methionine`。

#### `Phenylalanine`（枚举值）

```cpp
Phenylalanine, ///< 苯丙氨酸，F
```

枚举值 `Phenylalanine`。

#### `Proline`（枚举值）

```cpp
Proline,       ///< 脯氨酸，P
```

枚举值 `Proline`。

#### `Serine`（枚举值）

```cpp
Serine,        ///< 丝氨酸，S
```

枚举值 `Serine`。

#### `Threonine`（枚举值）

```cpp
Threonine,     ///< 苏氨酸，T
```

枚举值 `Threonine`。

#### `Tryptophan`（枚举值）

```cpp
Tryptophan,    ///< 色氨酸，W
```

枚举值 `Tryptophan`。

#### `Tyrosine`（枚举值）

```cpp
Tyrosine,      ///< 酪氨酸，Y
```

枚举值 `Tyrosine`。

#### `Valine`（枚举值）

```cpp
Valine,        ///< 缬氨酸，V
```

枚举值 `Valine`。

#### `Stop`（枚举值）

```cpp
Stop,          ///< 终止密码子，无残基质量
```

枚举值 `Stop`。

#### `Unknown`（枚举值）

```cpp
Unknown,       ///< 未知/非法输入，无残基质量
```

枚举值 `Unknown`。

#### `GeneticCode`（类型）

```cpp
class GeneticCode final {
```

遗传密码表门面。刻意做成无状态全静态类，使 64 项表与两张质量表只有一份定义， 调用方无需自行维护索引或把表实例传来传去。

#### `GeneticCode::GeneticCode`（方法）

```cpp
GeneticCode()
```

禁用实例化：本类只承载表与算法，不存在可配置的实例状态。

#### `GeneticCode::ToString`（方法）

```cpp
static String ToString(AminoAcid amino)
```

取三字母代号用于可读输出（如 FASTA 注释）；与单字母通道分开， 是为了让"显示"和"写回序列"两种用途不会互相污染。

- 参数 `amino`：目标氨基酸。
- 返回：三字母代号；Stop 为 "Stop"，Unknown 为 "Xaa"。
- 说明：越界枚举值按 Unknown 处理，避免非法强转导致表外读取。
#### `GeneticCode::ToThreeLetter`（方法）

```cpp
static String ToThreeLetter(AminoAcid amino)
```

与 ToString 等价的显式命名，供希望自解释调用点的代码使用。

- 参数 `amino`：目标氨基酸。
- 返回：三字母代号。
#### `GeneticCode::ToOneLetter`（方法）

```cpp
static String ToOneLetter(AminoAcid amino)
```

单字母代号的字符串形式，便于直接与 Translate 的结果拼接。

- 参数 `amino`：目标氨基酸。
- 返回：单字母代号；Stop 为 "*"，Unknown 为 "X"。
#### `GeneticCode::ToChar`（方法）

```cpp
static char ToChar(AminoAcid amino) noexcept
```

单字母代号的字符形式，翻译循环用它逐个 PushBack，避免临时 String。

- 参数 `amino`：目标氨基酸。
- 返回：单字母字符；Stop 为 '*'，Unknown 为 'X'。
#### `GeneticCode::FromOneLetter`（方法）

```cpp
static AminoAcid FromOneLetter(char code) noexcept
```

把序列里的单字母残基还原成枚举；大小写不敏感便于直接吃原始输入。

- 参数 `code`：单字母代号。
- 返回：对应氨基酸；'*' 与 '-' 归为 Stop，其余无法识别的字符归为 Unknown。
#### `GeneticCode::FromThreeLetter`（方法）

```cpp
static AminoAcid FromThreeLetter(StringView code)
```

把三字母代号还原成枚举；逐一比对表项而非手写映射，保证与 ToString 对称。

- 参数 `code`：三字母代号（大小写不敏感）。
- 返回：对应氨基酸；"Stop"/"Xaa"/"Unknown" 及其他未知串归为相应状态。
#### `GeneticCode::FromString`（方法）

```cpp
static AminoAcid FromString(StringView code)
```

长度自适应地分派到单字母或三字母解析，省去调用方先判断长度。

- 参数 `code`：1 或 3 字符的代号。
- 返回：对应氨基酸。
#### `GeneticCode::LookupCodon`（方法）

```cpp
static AminoAcid LookupCodon(StringView codon)
```

按 64 项标准表把三联体映射为氨基酸；入口就完成大小写与 U->T 归一， 这样后续 Translate 不必再关心输入来自 DNA 还是 RNA。

- 参数 `codon`：长度为 3 的 DNA/RNA 密码子。
- 返回：对应氨基酸；长度非 3 或含非法字符时为 Unknown。
- 说明：索引采用 A/C/G/T(U)=0/1/2/3，与 Sequence.h 的密码子字符串同构。
#### `GeneticCode::Translate`（方法）

```cpp
static String Translate(StringView rnaOrDna, bool toStop = true)
```

逐密码子翻译。toStop 控制遇终止子时截断还是显式写 '*'， 这是"取完整 ORF 肽链"与"保留终止标记"两种常见需求的直接分叉点。

- 参数 `rnaOrDna`：DNA 或 RNA 序列，大小写均可。
- 参数 `toStop`：true 时在首个终止密码子处截断；false 时把终止子写成 '*'。
- 返回：单字母肽链；非法密码子为 'X'；不足 3 的尾部被忽略。
#### `GeneticCode::TranscribeDnaToRna`（方法）

```cpp
static String TranscribeDnaToRna(StringView dna)
```

DNA -> RNA 转录；把 T 换成 U，其余碱基原样大写输出。

- 参数 `dna`：DNA 序列。
- 返回：RNA 序列（大写）；非 ACGT 字符保持其大写形式。
#### `GeneticCode::TranscribeRnaToDna`（方法）

```cpp
static String TranscribeRnaToDna(StringView rna)
```

RNA -> DNA 反转录；把 U 换回 T，保证结果可再喂给 DNA 方向的算法。

- 参数 `rna`：RNA 序列。
- 返回：DNA 序列（大写）。
#### `GeneticCode::GcContent`（方法）

```cpp
static Float64 GcContent(StringView sequence) noexcept
```

GC 含量。分母只数 A/C/G/T(U)，使 N 等歧义码不稀释比例。

- 参数 `sequence`：核酸序列。
- 返回：G+C 占有效碱基的比例，范围 [0,1]；无有效碱基时为 0。
#### `GeneticCode::ReverseComplement`（方法）

```cpp
static String ReverseComplement(StringView dna)
```

反向互补。作为静态成员提供，是为让只 include 本头的代码也能独立调用。

- 参数 `dna`：DNA 序列。
- 返回：反向互补串（大写）；无法互补的字符写为 'N'。
#### `GeneticCode::MolecularWeight`（方法）

```cpp
static Float64 MolecularWeight(const StringView& protein, bool monoisotopic = false) noexcept
```

按残基质量求蛋白分子量。表内存放的已是脱水残基质量， 故只求和；monoisotopic 让质谱场景可切到单同位素刻度。

- 参数 `protein`：单字母蛋白序列。
- 参数 `monoisotopic`：true 用单同位素质量，false 用平均质量。
- 返回：总分子量（Da）；未知/终止字符贡献 0。
- 说明：质量取自 ExPASy ProtParam；允许与参考值有约 0.01 的舍入误差。
## ASL/Bioinformatics/GenomePerfKernels.h

#### `GenomePerfKernels`（类型）

```cpp
class GenomePerfKernels final {
```

基因序列字节与哈希内核。

#### `GenomePerfKernels::GenomePerfKernels`（方法）

```cpp
GenomePerfKernels()
```

静态类，禁止实例化。

#### `GenomePerfKernels::GenomePerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType GenomePerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `GenomePerfKernels::GenomePerfKernelsHash64`（方法）

```cpp
static UInt64 GenomePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `GenomePerfKernels::GenomePerfKernelsCountByte`（方法）

```cpp
static SizeType GenomePerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/Bioinformatics/Phylogenetics.h

#### `PhyloNode`（类型）

```cpp
struct PhyloNode final {
```

系统树节点。

#### `PhyloNode::Children`（字段）

```cpp
std::vector<SizeType> Children
```

子节点编号（叶节点为空）。

#### `PhyloNode::BranchLength`（字段）

```cpp
Float64 BranchLength = 0.0
```

到父节点的枝长（根为 0）。

#### `PhyloNode::Label`（字段）

```cpp
std::string Label
```

叶节点标签（内部节点为空）。

#### `PhyloTree`（类型）

```cpp
struct PhyloTree final {
```

系统树。

#### `PhyloTree::Nodes`（字段）

```cpp
std::vector<PhyloNode> Nodes
```

节点表；叶节点在前。

#### `PhyloTree::Root`（字段）

```cpp
SizeType Root
```

根节点编号。

#### `PhyloTree::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空树。

#### `PhyloTree::LeafCount`（方法）

```cpp
SizeType LeafCount() const noexcept
```

叶节点数。

#### `PhyloTree::TotalBranchLength`（方法）

```cpp
Float64 TotalBranchLength() const noexcept
```

全部枝长之和。

#### `PhyloTree::ToNewick`（方法）

```cpp
std::string ToNewick() const
```

导出 Newick（含末尾分号）。

#### `PhyloTree::CopheneticMatrix`（方法）

```cpp
std::vector<std::vector<Float64>> CopheneticMatrix() const
```

叶间共表型距离矩阵（按叶编号 0..n−1 排列，行主序）。 空树返回空表。

#### `Phylogenetics`（类型）

```cpp
class Phylogenetics final {
```

距离矩阵建树工具。

#### `Phylogenetics::Phylogenetics`（方法）

```cpp
Phylogenetics()
```

构造 `Phylogenetics`：按参数初始化实例。

#### `Phylogenetics::ValidateMatrix`（方法）

```cpp
static bool ValidateMatrix( SizeType count, const std::vector<Float64>& distances)
```

校验 n×n 距离矩阵。

#### `Phylogenetics::UPGMA`（方法）

```cpp
static PhyloTree UPGMA( const std::vector<std::string>& labels, const std::vector<Float64>& distances)
```

UPGMA：平均连接层次聚类。

#### `Phylogenetics::NeighborJoining`（方法）

```cpp
static PhyloTree NeighborJoining( const std::vector<std::string>& labels, const std::vector<Float64>& distances)
```

Neighbor-Joining：无根加性树。

## ASL/Bioinformatics/Sequence.h

#### `FastaRecord`（类型）

```cpp
struct FastaRecord final {
```

一条 FASTA 记录。

#### `FastaRecord::Name`（字段）

```cpp
String Name
```

标识符（'>' 之后、首个空白之前的文本）。

#### `FastaRecord::Description`（字段）

```cpp
String Description
```

描述（标识符之后的剩余文本，可为空）。

#### `FastaRecord::Sequence`（字段）

```cpp
String Sequence
```

序列（大写）。

#### `FastqRecord`（类型）

```cpp
struct FastqRecord final {
```

一条 FASTQ 记录。

#### `FastqRecord::Name`（字段）

```cpp
String Name
```

标识符（'@' 之后、首个空白之前的文本）。

#### `FastqRecord::Sequence`（字段）

```cpp
String Sequence
```

序列（大写）。

#### `FastqRecord::Quality`（字段）

```cpp
String Quality
```

质量字符串（与序列等长）。

#### `Sequences`（类型）

```cpp
class Sequences final {
```

序列解析与变换。

#### `Sequences::Sequences`（方法）

```cpp
Sequences()
```

禁用实例化，全部是静态函数。

#### `Sequences::TryParseFasta`（方法）

```cpp
static bool TryParseFasta(const StringView& text, Collections::List<FastaRecord>& output, String* errorMessage = nullptr)
```

解析 FASTA 文本。

- 参数 `text`：FASTA 文本。
- 参数 `output`：输出记录列表；失败时不修改。
- 参数 `errorMessage`：可选错误信息。
- 返回：至少含一条合法记录时 true。
#### `Sequences::TryParseFastq`（方法）

```cpp
static bool TryParseFastq(const StringView& text, Collections::List<FastqRecord>& output, String* errorMessage = nullptr)
```

解析 FASTQ 文本（严格四行一组）。

- 参数 `text`：FASTQ 文本。
- 参数 `output`：输出记录列表；失败时不修改。
- 参数 `errorMessage`：可选错误信息。
- 返回：至少含一条合法记录时 true。
#### `Sequences::IsValidDna`（方法）

```cpp
static bool IsValidDna(const StringView& sequence) noexcept
```

是否为合法 DNA 串（只允许 A/C/G/T/N）。

- 参数 `sequence`：序列。
- 返回：合法时 true。
#### `Sequences::ReverseComplement`（方法）

```cpp
static String ReverseComplement(const StringView& sequence)
```

反向互补。

- 参数 `sequence`：输入序列。
- 返回：反向互补串；未知字符保持 'N'。
#### `Sequences::Transcribe`（方法）

```cpp
static String Transcribe(const StringView& sequence)
```

转录（DNA → RNA，T 替换为 U）。

- 参数 `sequence`：输入序列。
- 返回：RNA 串（大写）。
#### `Sequences::Translate`（方法）

```cpp
static String Translate(const StringView& sequence, SizeType frame = 0)
```

按标准遗传密码表翻译。

- 参数 `sequence`：输入序列。
- 参数 `frame`：读码框偏移（0、1 或 2）。
- 返回：氨基酸单字母串；终止密码子为 '*'，含 N 的密码子为 'X'。
#### `Sequences::GcContent`（方法）

```cpp
static Float64 GcContent(const StringView& sequence) noexcept
```

GC 含量（0..1）。

- 参数 `sequence`：输入序列。
- 返回：G+C 占 A/C/G/T 的比例；无有效碱基时返回 0。
## ASL/Bioinformatics/SequenceAlgorithms.h

#### `ToUpper`（方法）

```cpp
inline char ToUpper(char character) noexcept
```

纯 ASCII 大写化；不依赖 locale，任何字节都安全。

- 参数 `character`：输入字符。
- 返回：小写字母转大写，其余原样返回。
#### `IsCanonicalBase`（方法）

```cpp
inline bool IsCanonicalBase(char character) noexcept
```

是否为可参与 k-mer / GC 计算的规范碱基（A/C/G/T）。

- 参数 `character`：输入字符，大小写均可。
- 返回：A/C/G/T（含小写）返回 true。
#### `AppendUnsigned`（方法）

```cpp
inline void AppendUnsigned(String& text, unsigned long long value)
```

把无符号整数追加到文本，避免引入 String::Format 的重型依赖。

- 参数 `text`：输出文本。
- 参数 `value`：待写入的整数。
#### `AppendFixed`（方法）

```cpp
inline void AppendFixed(String& text, double value)
```

把浮点数按 4 位小数追加到文本。

- 参数 `text`：输出文本。
- 参数 `value`：待写入的数值。
#### `KmerCounter`（类型）

```cpp
class KmerCounter final {
```

k-mer 计数与核酸基础度量。全部静态函数，无可配置状态。

- 说明：k 上限固定为 31：k-mer 表用 String 存储，31 已足够覆盖常规种子/索引场景， 同时避免 `4^k` 级别的内存承诺；更大的 k 直接返回空表而不是截断。
#### `KmerCounter::MaxKmerLength`（字段）

```cpp
static constexpr UInt32 MaxKmerLength = 31
```

允许的最大 k 值。

#### `KmerCounter::KmerCounter`（方法）

```cpp
KmerCounter()
```

禁用实例化：本类只承载静态函数。

#### `KmerCounter::Count`（方法）

```cpp
static Collections::Dictionary<String, UInt32> Count(const String& sequence, UInt32 k)
```

统计全部 k-mer 的出现次数。

- 参数 `sequence`：核酸序列，大小写不敏感。
- 参数 `k`：k-mer 长度，有效范围 1..31。
- 返回：键为大写 k-mer、值为出现次数的字典；k 越界或序列短于 k 时返回空表。 任一碱基不是 A/C/G/T 的窗口整段跳过（该窗口不产生 k-mer）， 而不只是丢弃该字符，以免 N 两侧的碱基被错误拼成一个新 k-mer。
#### `KmerCounter::Frequent`（方法）

```cpp
static Collections::Dictionary<String, UInt32> Frequent(const String& sequence, UInt32 k, UInt32 minCount)
```

只保留出现次数达到阈值的 k-mer。

- 参数 `sequence`：核酸序列。
- 参数 `k`：k-mer 长度，有效范围 1..31。
- 参数 `minCount`：最小出现次数；传 0 等价于不筛选（全部保留）。
- 返回：筛选后的字典；k 越界时为空表。
#### `KmerCounter::ReverseComplement`（方法）

```cpp
static String ReverseComplement(const String& sequence)
```

反向互补：A<->T、C<->G，其余字符原样保留。

- 参数 `sequence`：输入序列。
- 返回：反向互补串。大小写跟随输入（'a' 得 't'）；N、'-' 等非 ACGT 字符 不参与互补、按原字符原样写入，因此不会像 Sequences::ReverseComplement 那样把未知碱基改写成 'N'，便于在带 gap / 小写软屏蔽的序列上保真往返。
#### `KmerCounter::GcContent`（方法）

```cpp
static double GcContent(const String& sequence)
```

GC 含量。

- 参数 `sequence`：输入序列。
- 返回：G+C 占 A/C/G/T 总数的比例，范围 [0,1]；空序列或全为歧义字符时返回 0。
- 说明：分母不含 N 等歧义码，与 Sequences::GcContent 的语义一致。
#### `Orf`（类型）

```cpp
struct Orf final {
```

一个开放阅读框（ORF）。

- 说明：坐标约定：`[Start, Start + Length)` 为 0 基半开区间，且 Length **包含**起始密码子 ATG 与末尾终止密码子，即 Length 必为 3 的倍数。 对反向链，Start 已从反向互补坐标映射回原序列：若反向互补链上的 ORF 起于 s、长 L、原序列长 n，则 Start = n - s - L。
#### `Orf::Start`（字段）

```cpp
SizeType Start
```

在原序列上的 0 基起点（反向链已映射回原序列坐标）。

#### `Orf::Length`（字段）

```cpp
SizeType Length
```

核苷酸长度，含起始与终止密码子，恒为 3 的倍数。

#### `Orf::Frame`（字段）

```cpp
Int32 Frame
```

读框号。正向为 1..3，对应读框在序列上的偏移 0..2； 反向为 -1..-3，对应读框在**反向互补链**上的偏移 0..2 （即 -1 表示反向互补链上从 0 位开始的读框）。

#### `Orf::ReverseStrand`（字段）

```cpp
bool ReverseStrand = false
```

true 表示该 ORF 位于反向互补链。

#### `Orf::Protein`（字段）

```cpp
String Protein
```

肽链（单字母，不含末尾 '*'）。正向链直接翻译原序列片段；反向链翻译 反向互补链上的对应片段，因此它就是该 ORF 编码的蛋白序列。 含歧义碱基的密码子由 GeneticCode 翻译为 'X'。

#### `OrfFinder`（类型）

```cpp
class OrfFinder final {
```

查找 ATG..(TAA|TAG|TGA) 形式的开放阅读框。

- 说明：扫描规则（每个读框一次线性扫描）： 仅在"当前没有打开 ORF"时接受 ATG 作为起点；已打开时遇到的内部 ATG 被忽略，不做嵌套起点枚举。这样做避免了同一读框内起点组合 爆炸（长度 n 的 ATG 串会产生 O(n^2) 个 ORF）。 遇到终止密码子即收尾，并在收尾后把起点重置为空，允许下游的新 ATG 开启下一个 ORF；因此同一读框内 ORF 互不重叠。 序列末尾仍未遇到终止密码子的 5' 端 ORF（不完整 ORF）不报告， 因为其 3' 边界无法由序列自身确定。 不同读框之间、正向与反向链之间的 ORF 可以重叠。 返回顺序为：正向 frame 1、2、3，随后反向 frame -1、-2、-3； 同读框内按起点升序，**不**按坐标全局排序。
#### `OrfFinder::OrfFinder`（方法）

```cpp
OrfFinder()
```

禁用实例化：本类只承载静态函数。

#### `OrfFinder::Find`（方法）

```cpp
static Collections::List<Orf> Find(const String& sequence, SizeType minNucleotides = 30, bool includeReverse = false)
```

查找所有完整 ORF。

- 参数 `sequence`：核酸序列，大小写不敏感。
- 参数 `minNucleotides`：最小核苷酸长度（含终止密码子）；短于该值的 ORF 被丢弃。
- 参数 `includeReverse`：是否同时扫描反向互补链。
- 返回：ORF 列表；没有命中时为空。
#### `OrfFinder::Longest`（方法）

```cpp
static Orf Longest(const String& sequence, SizeType minNucleotides = 30, bool includeReverse = false)
```

取最长的 ORF。

- 参数 `sequence`：核酸序列。
- 参数 `minNucleotides`：最小核苷酸长度（含终止密码子）。
- 参数 `includeReverse`：是否同时扫描反向互补链。
- 返回：长度最大的 ORF；并列时取扫描顺序中的第一个（先正向、再反向， 读框 1/2/3 优先）。没有命中时返回默认构造对象（Length == 0、Frame == 0）。
#### `SequenceStats`（类型）

```cpp
struct SequenceStats final {
```

一条序列的组成统计结果。

#### `SequenceStats::Length`（字段）

```cpp
SizeType Length
```

序列总字符数（含歧义字符，不做任何归一）。

#### `SequenceStats::ACgt`（字段）

```cpp
UInt32 ACgt[4] = {0, 0, 0, 0}
```

四种规范碱基的计数，下标固定为 A=0、C=1、G=2、T=3，大小写不敏感。 用 UInt32 而非 SizeType：单条序列的碱基数远达不到 2^32，可省一半内存。

#### `SequenceStats::Ambiguous`（字段）

```cpp
SizeType Ambiguous
```

非 A/C/G/T 的字符数（N、U、'-'、数字等一切其它字节）。

#### `SequenceStats::GcContent`（字段）

```cpp
double GcContent = 0.0
```

GC 含量，(C+G)/(A+C+G+T)，范围 [0,1]；无规范碱基时为 0。

#### `SequenceStats::LongestHomopolymer`（字段）

```cpp
SizeType LongestHomopolymer
```

最长同碱基连续段长度，只统计 A/C/G/T 组成的段。

#### `SequenceStats::ToText`（方法）

```cpp
String ToText() const
```

单行文本摘要，便于日志/表格输出。

- 返回：形如 `Length=9, A=3, C=3, G=2, T=1, Ambiguous=0, GC=0.5556, LongestHomopolymer=3` 的文本；GC 固定 4 位小数。
#### `SequenceStatistics`（类型）

```cpp
class SequenceStatistics final {
```

序列组成与测序质量统计。全部静态函数。

#### `SequenceStatistics::SequenceStatistics`（方法）

```cpp
SequenceStatistics()
```

禁用实例化：本类只承载静态函数。

#### `SequenceStatistics::Analyze`（方法）

```cpp
static SequenceStats Analyze(const String& sequence)
```

统计碱基组成、GC 含量与最长同碱基段。

- 参数 `sequence`：核酸序列，大小写不敏感。
- 返回：统计结果；空序列得到全零对象。
- 说明：同碱基段遇到非 A/C/G/T 字符即中断，因此 "AAA-N-AAA" 的最长段是 3 而不是 7； 这样歧义区不会被当成真实的多聚碱基。
#### `SequenceStatistics::QualitySummary`（类型）

```cpp
struct QualitySummary final {
```

质量串（Phred+33，即 FASTQ 的 ASCII 质量行）的汇总指标。

#### `SequenceStatistics::QualitySummary::Mean`（字段）

```cpp
double Mean = 0.0
```

算术平均 Phred 分数。

#### `SequenceStatistics::QualitySummary::Median`（字段）

```cpp
double Median = 0.0
```

中位数 Phred 分数；偶数个时取中间两个的平均。

#### `SequenceStatistics::QualitySummary::FractionBelowQ20`（字段）

```cpp
double FractionBelowQ20 = 0.0
```

Phred 严格小于 20 的碱基占比，范围 [0,1]。

#### `SequenceStatistics::AnalyzeQuality`（方法）

```cpp
static QualitySummary AnalyzeQuality(const String& qualityAscii)
```

分析质量串。

- 参数 `qualityAscii`：FASTQ 质量行原文（未做任何裁剪）。
- 返回：均值 / 中位数 / 低于 Q20 比例；空串返回全零。
- 说明：Phred = ASCII - 33。小于 33 的字节按 Q0 计（不产生负分数）， 大于 126 的字节按 Q93 计，二者都只影响极端异常输入，不会越界。
#### `FastaReader`（类型）

```cpp
class FastaReader final {
```

FASTA 多记录读写。

- 说明：记录类型直接复用 Sequence.h 的 `FastaRecord`（字段 Name / Description / Sequence），不在此重复定义同名结构体；需求里的 "Id" 即该结构的 Name（'>' 之后、首个空白之前的文本）。 解析同样委托 Sequences::TryParseFasta：忽略空行与 ';' 注释行、序列行 拼接、剔除空白与数字、序列统一大写。
#### `FastaReader::FastaReader`（方法）

```cpp
FastaReader()
```

禁用实例化：本类只承载静态函数。

#### `FastaReader::Parse`（方法）

```cpp
static Collections::List<FastaRecord> Parse(const String& text)
```

解析多记录 FASTA 文本。

- 参数 `text`：FASTA 文本。
- 返回：记录列表；文本非法或没有任何记录时为空列表（不抛异常）。
#### `FastaReader::LoadFile`（方法）

```cpp
static bool LoadFile(const String& path, Collections::List<FastaRecord>& out, String& error)
```

从文件读取并解析 FASTA。

- 参数 `path`：文件路径（UTF-8；读取时自动识别 BOM）。
- 参数 `out`：成功时写入解析结果；失败时不修改。
- 参数 `error`：失败时的错误信息（可为空字符串）。
- 返回：读取且至少解析出一条记录时 true。
#### `FastaReader::Write`（方法）

```cpp
static String Write(const Collections::List<FastaRecord>& records, SizeType lineWidth = 60)
```

按固定宽度折行输出 FASTA 文本。

- 参数 `records`：记录列表；空列表返回空文本。
- 参数 `lineWidth`：序列行宽度；传 0 表示不折行（整条序列写在一行）。
- 返回：以 '\n' 结尾的 FASTA 文本：每条记录先写 `>Name[ 空格 Description]`， 再按 lineWidth 切分序列写行。序列中的换行不会被额外插入，也不会被清理， 因此调用方应保证 Sequence 本身不含空白（Parse/Write 往返时天然成立）。