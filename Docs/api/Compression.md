# ASL API 参考 · Compression

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 21 |
| 类型 / 别名 | 67 |
| 方法 / 函数 | 325 |
| 字段 | 58 |
| 枚举值 | 10 |
| 符号总数 | 460 |
| 已文档化 | 460 |

## 头文件

- `ASL/Compression/Bwt.h`
- `ASL/Compression/BwtStream.h`
- `ASL/Compression/CodecPerfKernels.h`
- `ASL/Compression/Compression.h`
- `ASL/Compression/Deflate.h`
- `ASL/Compression/DeflateStream.h`
- `ASL/Compression/DeltaZigZagBulk.h`
- `ASL/Compression/GZip.h`
- `ASL/Compression/GZipStreamDecoder.h`
- `ASL/Compression/HuffmanCoding.h`
- `ASL/Compression/IntegerCodecs.h`
- `ASL/Compression/Lz4Block.h`
- `ASL/Compression/Lzf.h`
- `ASL/Compression/Lzss.h`
- `ASL/Compression/LzwCompression.h`
- `ASL/Compression/RangeCoder.h`
- `ASL/Compression/RansCoder.h`
- `ASL/Compression/ReedSolomon.h`
- `ASL/Compression/SimpleCodecs.h`
- `ASL/Compression/VarintBulkEncode.h`
- `ASL/Compression/VarintG8iu.h`

## ASL/Compression/Bwt.h

#### `Bwt`（类型）

```cpp
class Bwt final {
```

Burrows-Wheeler 变换及其逆变换。

- 说明：只用循环移位排序表与 LF 映射，不构造 n×n 的排序矩阵。所有函数对空输入与单字节 输入都有明确定义，调用方不必特判。
#### `Bwt::Bwt`（方法）

```cpp
Bwt()
```

禁用实例化。

#### `Bwt::Transform`（方法）

```cpp
static bool Transform(const UInt8* input, SizeType size, Collections::List<UInt8>& out, UInt32& primaryIndex, String& error)
```

对一段字节做 BWT，输出最后一列与 primary 索引。

- 参数 `input`：输入数据； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `out`：输出最后一列，长度与输入相同。
- 参数 `primaryIndex`：输出原串在排序矩阵中的行号，逆变换必需。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：复杂度 O(n log n)（循环移位排序的倍增 + 计数排序），额外内存约 16 字节/输入字节。 结构上不做块大小限制，但调用方应自行分块：排序缓冲与块长成正比， 一次性对几百 MB 做变换会直接把内存吃穿。
#### `Bwt::InverseTransform`（方法）

```cpp
static bool InverseTransform(const UInt8* input, SizeType size, UInt32 primaryIndex, Collections::List<UInt8>& out, String& error)
```

由最后一列与 primary 索引还原原始字节。

- 参数 `input`：BWT 输出的最后一列。
- 参数 `size`：字节数。
- 参数 `primaryIndex`：变换时得到的 primary 索引。
- 参数 `out`：输出原始数据，长度与输入相同。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：primary 越界必须拒绝：它会被当成 LF 链的起点，越界的起点不会立刻崩溃， 而是把整条链读成另一段合法但错误的置换，最终解出"长度正确、内容全错" 的数据——这类错误比崩溃难查得多。
#### `BwtCodec`（类型）

```cpp
class BwtCodec final {
```

BWT + MTF + 零游程 + Huffman 的分块压缩器。

- 说明：产物是自定义容器（魔数 XBWT），不与 bzip2 兼容：bzip2 的块头用位级编码、 码长表用两段 delta 编码，复刻它既不能带来互操作收益，又会让"两套格式各自 演化"的风险翻倍。这里的容器只求自洽、可校验、易审计。
#### `BwtCodec::DefaultBlockSize`（字段）

```cpp
static constexpr SizeType DefaultBlockSize = 256u * 1024u
```

默认块大小（256 KiB）。

- 说明：块越大，BWT 的上下文越长、压缩率越高，但排序缓冲按 16 字节/字节线性增长： 256 KiB 块约占 4 MiB，是"明显优于 DEFLATE"与"内存可控"之间的折中。 bzip2 用 900 KiB 是为了压过 gzip；本库更在意可预测的内存占用。
#### `BwtCodec::BwtCodec`（方法）

```cpp
BwtCodec()
```

禁用实例化。

#### `BwtCodec::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, String& error)
```

用默认块大小压缩。

- 参数 `input`：输入数据。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
#### `BwtCodec::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType blockSize, String& error)
```

按指定块大小压缩。

- 参数 `input`：输入数据。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `blockSize`：每块的原始字节数，会被夹到 [MinBlockSize, MaxBlockSize]。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：每块独立选择"原样存储"或"BWT 编码"：小块（或高熵数据）用 BWT 时， 129 字节码长表 + 8 字节头往往比省下的字节还多，此时保留原样反而更小。 这个比较用的是精确字节数，不是启发式。
#### `BwtCodec::Decompress`（方法）

```cpp
static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

解压本压缩器产出的数据。

- 参数 `input`：压缩数据起点。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；失败时被清空。
- 参数 `maxOutputBytes`：允许的最大输出字节数，0 表示不限。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：每个块头声明的长度都会先与剩余上限、剩余输入比较，再决定是否分配； 一个声明 4 GiB 而实际只有 10 字节的输入不会让进程先申请 4 GiB 内存。
#### `BwtCodec::LooksLikeBwt`（方法）

```cpp
static bool LooksLikeBwt(const UInt8* data, SizeType size) noexcept
```

判断数据是否以本格式的魔数开头。

- 参数 `data`：数据起点。
- 参数 `size`：字节数。
- 返回：至少 4 字节且前 3 字节为 XBWT 魔数时返回 true。
## ASL/Compression/BwtStream.h

#### `BwtStreamEncoder`（类型）

```cpp
class BwtStreamEncoder final {
```

流式 BWT 压缩器。

- 说明：每攒满一个块就压缩并吐出，最后一块（可能为空）由 `Finish` 写出终止帧。 块越大压缩率越好，但排序缓冲按 16 字节/输入字节增长；默认 256 KiB 与 `BwtCodec::DefaultBlockSize` 一致。
#### `BwtStreamEncoder::DefaultBlockSize`（字段）

```cpp
static constexpr SizeType DefaultBlockSize = BwtCodec::DefaultBlockSize
```

默认块大小。

#### `BwtStreamEncoder::MinBlockSize`（字段）

```cpp
static constexpr SizeType MinBlockSize = 4096u
```

最小块大小（再小码长表开销占比过高）。

#### `BwtStreamEncoder::BwtStreamEncoder`（方法）

```cpp
explicit BwtStreamEncoder(SizeType blockSize = DefaultBlockSize) noexcept : blockSize_(blockSize < MinBlockSize ? MinBlockSize : blockSize) , totalInput_(0) , finished_(false) , headerWritten_(false)
```

构造编码器。

- 参数 `blockSize`：目标块大小，小于最小值时按最小值处理。
#### `BwtStreamEncoder::Write`（方法）

```cpp
bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
```

写入一段原始数据，必要时压缩并吐出整块。

- 参数 `data`：输入数据。
- 参数 `size`：字节数。
- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
#### `BwtStreamEncoder::Flush`（方法）

```cpp
bool Flush(Collections::List<UInt8>& out, String& error)
```

把当前缓冲压成一块但不终结流。

- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
#### `BwtStreamEncoder::Finish`（方法）

```cpp
bool Finish(Collections::List<UInt8>& out, String& error)
```

写出最后一块与终止帧。

- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：幂等；即使没有写入任何数据，也会产出完整的文件头和一个终止帧， 这样的流解压出空结果而不是"格式错误"。
#### `BwtStreamEncoder::TotalInput`（方法）

```cpp
UInt64 TotalInput() const noexcept
```

累计输入字节数。

#### `BwtStreamEncoder::IsFinished`（方法）

```cpp
bool IsFinished() const noexcept
```

是否已写出终止帧。

#### `BwtStreamDecoder`（类型）

```cpp
class BwtStreamDecoder final {
```

流式 BWT 解压器。

- 说明：输入按任意分片喂入。解析器先收 9 字节文件头，再按帧头声明的长度收齐一帧 （这一步必须整帧缓冲：BWT 的 Huffman 符号流需要随机访问），解完立即交付并 释放该帧缓冲。峰值内存约为"一帧压缩数据 + 一帧原始输出"。
#### `BwtStreamDecoder::BwtStreamDecoder`（方法）

```cpp
explicit BwtStreamDecoder(SizeType maxOutputBytes = 0) noexcept : maxOutputBytes_(maxOutputBytes) , totalOutput_(0) , state_(State::Header) , need_(HeaderBytes) , finished_(false) , failed_(false)
```

构造解码器。

- 参数 `maxOutputBytes`：累计输出上限，0 表示不限。
#### `BwtStreamDecoder::Write`（方法）

```cpp
bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
```

喂入压缩数据，并交付所有已完成的帧。

- 参数 `data`：输入分片。
- 参数 `size`：字节数。
- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：没有确定错误时返回 true。
- 说明：与 Deflate 一样，"数据还没到齐"不视为错误；调用方必须在没有更多数据时 调用 `Finish`，由它把未完成状态升级为截断错误。
#### `BwtStreamDecoder::Finish`（方法）

```cpp
bool Finish(Collections::List<UInt8>& out, String& error)
```

声明输入结束。

- 参数 `out`：输出容器，剩余已完整帧被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：见到终止帧时返回 true。
#### `BwtStreamDecoder::IsComplete`（方法）

```cpp
bool IsComplete() const noexcept
```

是否见到终止帧。

#### `BwtStreamDecoder::TotalOutput`（方法）

```cpp
UInt64 TotalOutput() const noexcept
```

累计交付字节数。

## ASL/Compression/CodecPerfKernels.h

#### `CodecPerfKernels`（类型）

```cpp
class CodecPerfKernels final {
```

编解码窗口与字节扫描内核。

#### `CodecPerfKernels::CodecPerfKernels`（方法）

```cpp
CodecPerfKernels()
```

静态类，禁止实例化。

#### `CodecPerfKernels::CodecPerfKernelsSlidingSum`（方法）

```cpp
static void CodecPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `CodecPerfKernels::CodecPerfKernelsCountByte`（方法）

```cpp
static SizeType CodecPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `CodecPerfKernels::CodecPerfKernelsEncodeHex`（方法）

```cpp
static void CodecPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
## ASL/Compression/Compression.h

#### `Adler32Ops`（类型）

```cpp
class Adler32Ops final {
```

Adler-32 校验和快速计算与组合。

#### `Adler32Ops::Adler32Ops`（方法）

```cpp
Adler32Ops()
```

静态类，禁止实例化。

#### `Adler32Ops::Compute`（方法）

```cpp
static UInt32 Compute(const UInt8* data, SizeType size, UInt32 seed = 1) noexcept
```

计算 RFC 1950 Adler-32。

- 参数 `data`：字节数组（size 为 0 时可为空）。
- 参数 `size`：字节数。
- 参数 `seed`：前一状态；首次传 1。
- 返回：高 16 位为 B、低 16 位为 A 的校验值。
#### `Adler32Ops::Compute`（方法）

```cpp
static UInt32 Compute(StringView text, UInt32 seed = 1) noexcept
```

计算字符串字节的 Adler-32。

- 参数 `text`：输入文本。
- 参数 `seed`：前一状态；首次传 1。
- 返回：32 位校验值。
#### `Adler32Ops::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 adler1, UInt32 adler2, SizeType length2) noexcept
```

合并两段数据的 Adler-32 校验值（等价于拼接后整体计算）。

- 参数 `adler1`：第一段校验值。
- 参数 `adler2`：第二段校验值。
- 参数 `length2`：第二段字节数。
- 返回：两段拼接后的 Adler-32。
#### `BitPackingWidth`（类型）

```cpp
class BitPackingWidth final {
```

定宽整数位打包与解包工具。

#### `BitPackingWidth::BitPackingWidth`（方法）

```cpp
BitPackingWidth()
```

静态类，禁止实例化。

#### `BitPackingWidth::BitsRequired`（方法）

```cpp
static UInt32 BitsRequired(UInt64 maxValue) noexcept
```

计算表示最大值所需的最少位数。

- 参数 `maxValue`：最大无符号值。
- 返回：1..64 位；0 返回 1。
#### `BitPackingWidth::PackedBytes`（方法）

```cpp
static SizeType PackedBytes(SizeType count, UInt32 width) noexcept
```

计算打包 count 个 width 位值需要的字节数。

- 参数 `count`：值个数。
- 参数 `width`：每个值位宽，范围 1..64。
- 返回：所需字节数；宽度非法返回 0。
#### `BitPackingWidth::Pack`（方法）

```cpp
static SizeType Pack(const UInt64* values, SizeType count, UInt32 width, UInt8* output, SizeType outputBytes) noexcept
```

把无符号值按固定位宽连续打包到输出缓冲。

- 参数 `values`：输入值数组。
- 参数 `count`：值个数。
- 参数 `width`：每个值位宽，范围 1..64。
- 参数 `output`：输出字节缓冲。
- 参数 `outputBytes`：输出缓冲容量。
- 返回：写出的字节数；容量不足或参数非法返回 0。
#### `BitPackingWidth::Unpack`（方法）

```cpp
static SizeType Unpack(const UInt8* input, SizeType inputBytes, SizeType count, UInt32 width, UInt64* output) noexcept
```

按固定位宽从字节缓冲解包无符号值。

- 参数 `input`：输入字节缓冲。
- 参数 `inputBytes`：输入字节数。
- 参数 `count`：要解包的值个数。
- 参数 `width`：每个值位宽，范围 1..64。
- 参数 `output`：输出值数组。
- 返回：成功返回解包个数 count；参数非法或数据不足返回 0。
#### `DeltaVarint`（类型）

```cpp
class DeltaVarint final {
```

有符号整数序列的增量 ZigZag varint 编码器。

#### `DeltaVarint::DeltaVarint`（方法）

```cpp
DeltaVarint()
```

静态类，禁止实例化。

#### `DeltaVarint::Encode`（方法）

```cpp
static String Encode(const Int64* values, SizeType count)
```

把整数数组编码为增量 varint 字节串。

- 参数 `values`：有符号整数序列。
- 参数 `count`：元素个数。
- 返回：编码字节串；空序列返回空串。
#### `DeltaVarint::Append`（方法）

```cpp
static void Append(Int64& previous, bool first, Int64 value, String& output)
```

单值追加到已有编码流（首值需由调用方单独调用并维护前值）。

- 参数 `previous`：前一个绝对值，首值传 0 且 为 true。
- 参数 `first`：是否序列首值。
- 参数 `value`：当前绝对值。
- 参数 `output`：追加目标。
#### `DeltaVarint::TryDecode`（方法）

```cpp
static bool TryDecode(StringView input, Collections::List<Int64>& output)
```

解码增量 varint 字节串。

- 参数 `input`：编码字节。
- 参数 `output`：成功时写入解码序列（调用前清空）；失败保持不变。
- 返回：全部字节恰好构成合法序列返回 true；截断/溢出/尾随返回 false。
#### `FrequencyNormalize`（类型）

```cpp
class FrequencyNormalize final {
```

符号频次表归一化与校验工具。

#### `FrequencyNormalize::FrequencyNormalize`（方法）

```cpp
FrequencyNormalize()
```

静态类，禁止实例化。

#### `FrequencyNormalize::Total`（方法）

```cpp
static UInt64 Total(const UInt32* counts, SizeType alphabet) noexcept
```

计算频次表总和。

- 参数 `counts`：频次数组。
- 参数 `alphabet`：符号个数。
- 返回：总和；空指针返回 0。
#### `FrequencyNormalize::NonZeroCount`（方法）

```cpp
static SizeType NonZeroCount(const UInt32* counts, SizeType alphabet) noexcept
```

统计频次非零的符号个数。

- 参数 `counts`：频次数组。
- 参数 `alphabet`：符号个数。
- 返回：非零频次个数；空指针返回 0。
#### `FrequencyNormalize::Normalize`（方法）

```cpp
static bool Normalize(const UInt32* counts, SizeType alphabet, UInt32 target, UInt32* output) noexcept
```

把原始频次表归一化到指定总和。

- 参数 `counts`：原始频次数组。
- 参数 `alphabet`：符号个数。
- 参数 `target`：目标总和，必须不小于非零符号数且大于 0。
- 参数 `output`：归一化结果数组，失败时保持不变。
- 返回：成功返回 true；参数非法或无有效频次返回 false。
#### `FrequencyNormalize::Verify`（方法）

```cpp
static bool Verify(const UInt32* counts, const UInt32* normalized, SizeType alphabet, UInt32 target) noexcept
```

校验归一化结果的总和与零符号约束。

- 参数 `counts`：原始频次数组。
- 参数 `normalized`：归一化结果数组。
- 参数 `alphabet`：符号个数。
- 参数 `target`：期望目标总和。
- 返回：总和等于 target、零保持为零、非零不小于 1 时返回 true。
#### `HuffmanTable`（类型）

```cpp
class HuffmanTable final {
```

规范 Huffman 码表构建与位反转工具。

#### `HuffmanTable::HuffmanTable`（方法）

```cpp
HuffmanTable()
```

静态类，禁止实例化。

#### `HuffmanTable::CountNonZero`（方法）

```cpp
static SizeType CountNonZero(const UInt8* lengths, SizeType alphabet) noexcept
```

统计非零码长符号个数。

- 参数 `lengths`：码长数组。
- 参数 `alphabet`：符号数。
- 返回：码长大于 0 的符号个数；空指针返回 0。
#### `HuffmanTable::IsKraftValid`（方法）

```cpp
static bool IsKraftValid(const UInt8* lengths, SizeType alphabet) noexcept
```

校验 Kraft 不等式（最长码长 16 位）。

- 参数 `lengths`：码长数组。
- 参数 `alphabet`：符号数。
- 返回：所有码长不超过 16 且 Kraft 和不超过 1 返回 true。
#### `HuffmanTable::BuildCodes`（方法）

```cpp
static bool BuildCodes(const UInt8* lengths, SizeType alphabet, UInt16* codes, UInt32* sortedSymbols, UInt16* blCount) noexcept
```

由码长数组生成规范 Huffman 码字。

- 参数 `lengths`：码长数组，0 表示未使用符号。
- 参数 `alphabet`：符号数。
- 参数 `codes`：输出码字数组，长度 alphabet。
- 参数 `sortedSymbols`：按码长/符号排序的工作区，长度 alphabet。
- 参数 `blCount`：长度 17 的码长计数数组。
- 返回：Kraft 合法且参数有效返回 true；失败不改 codes。
#### `HuffmanTable::BitReverse`（方法）

```cpp
static UInt16 BitReverse(UInt16 code, UInt32 bits) noexcept
```

反转码字的最低 bits 位。

- 参数 `code`：原始码字。
- 参数 `bits`：有效位数，范围 0..16。
- 返回：反转后的码字。
#### `Mtf`（类型）

```cpp
class Mtf final {
```

字节 Move-To-Front 编解码器。

#### `Mtf::Mtf`（方法）

```cpp
Mtf()
```

静态类，禁止实例化。

#### `Mtf::Encode`（方法）

```cpp
static String Encode(StringView input)
```

执行 Move-To-Front 变换。

- 参数 `input`：原始字节流。
- 返回：索引字节流（长度与输入相同）。
#### `Mtf::Decode`（方法）

```cpp
static String Decode(StringView input)
```

逆 Move-To-Front 变换，还原原始字节流。

- 参数 `input`：索引字节流（每字节作为 0..255 索引）。
- 返回：还原字节流（长度相同）。
#### `PackBitsOps`（类型）

```cpp
class PackBitsOps final {
```

Apple PackBits 行程编码快速路径。

#### `PackBitsOps::PackBitsOps`（方法）

```cpp
PackBitsOps()
```

静态类，禁止实例化。

#### `PackBitsOps::EncodedBound`（方法）

```cpp
static SizeType EncodedBound(SizeType inputLength) noexcept
```

估算编码后最大字节数（不含安全余量之外的额外头）。

- 参数 `inputLength`：原始字节数。
- 返回：Encode 输出长度的上界。
#### `PackBitsOps::EncodeInto`（方法）

```cpp
static bool EncodeInto(StringView input, String& output)
```

编码到目标字符串末尾（一次预留精确上界）。

- 参数 `input`：原始字节。
- 参数 `output`：追加目标；失败时保持不变（空输入时不追加）。
- 返回：成功返回 true；输入为空返回 false。
#### `PackBitsOps::Encode`（方法）

```cpp
static String Encode(StringView input)
```

编码为 PackBits 字节串。

- 参数 `input`：原始字节。
- 返回：编码结果；空输入返回空串。
#### `PackBitsOps::DecodeInto`（方法）

```cpp
static bool DecodeInto(StringView input, String& output)
```

解码到目标字符串末尾（一次预留容量）。

- 参数 `input`：PackBits 编码字节。
- 参数 `output`：追加目标；解码失败时保持不变。
- 返回：成功返回 true；控制码越界或负载截断返回 false。
#### `PackBitsOps::Decode`（方法）

```cpp
static String Decode(StringView input)
```

解码为原始字节串。

- 参数 `input`：PackBits 编码字节。
- 返回：解码结果；失败返回空串。
#### `PackBitsOps::DecodedLength`（方法）

```cpp
static bool DecodedLength(StringView input, SizeType& length) noexcept
```

预计算 PackBits 解码后的字节数（不解压）。

- 参数 `input`：PackBits 编码字节。
- 参数 `length`：输出解码字节数（失败时保持不变）。
- 返回：码流合法返回 true，控制码或截断错误返回 false。
#### `RunLengthRun`（类型）

```cpp
struct RunLengthRun {
```

单个游程：重复字节值与其连续长度。

#### `RunLengthRun::Value`（字段）

```cpp
UInt8 Value
```

重复出现的字节值。

#### `RunLengthRun::Length`（字段）

```cpp
SizeType Length
```

连续重复的字节个数。

#### `RunLengthOps`（类型）

```cpp
class RunLengthOps final {
```

游程编码与解码工具。

#### `RunLengthOps::RunLengthOps`（方法）

```cpp
RunLengthOps()
```

静态类，禁止实例化。

#### `RunLengthOps::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* data, SizeType length, RunLengthRun* output, SizeType capacity) noexcept
```

把字节缓冲编码为游程数组。

- 参数 `data`：输入字节缓冲。
- 参数 `length`：输入字节数。
- 参数 `output`：游程输出数组。
- 参数 `capacity`：输出数组可容纳的游程数。
- 返回：实际写出的游程数；容量不足时可能只编码前缀。
#### `RunLengthOps::Decode`（方法）

```cpp
static SizeType Decode(const RunLengthRun* runs, SizeType runCount, UInt8* output, SizeType capacity) noexcept
```

把游程数组解码回字节并写入输出缓冲。

- 参数 `runs`：游程数组。
- 参数 `runCount`：游程个数。
- 参数 `output`：输出字节缓冲。
- 参数 `capacity`：输出容量。
- 返回：实际写出字节数；达到容量后停止。
#### `RunLengthOps::CountRuns`（方法）

```cpp
static SizeType CountRuns(const UInt8* data, SizeType length) noexcept
```

统计缓冲包含的游程个数（不写出）。

- 参数 `data`：输入字节缓冲。
- 参数 `length`：输入字节数。
- 返回：游程数；空缓冲返回 0。
#### `RunLengthOps::MaxRunLength`（方法）

```cpp
static SizeType MaxRunLength(const UInt8* data, SizeType length) noexcept
```

计算最长游程的字节长度。

- 参数 `data`：输入字节缓冲。
- 参数 `length`：输入字节数。
- 返回：最长游程长度；空缓冲返回 0。
#### `RunLengthOps::DecodedLength`（方法）

```cpp
static SizeType DecodedLength(const RunLengthRun* runs, SizeType runCount) noexcept
```

计算游程数组解码后的总字节数。

- 参数 `runs`：游程数组。
- 参数 `runCount`：游程个数。
- 返回：解码总长度；空指针返回 0。
#### `ZigZag`（类型）

```cpp
class ZigZag final {
```

有符号整数 ZigZag 映射与数组差分编码工具。

#### `ZigZag::ZigZag`（方法）

```cpp
ZigZag()
```

静态类，禁止实例化。

#### `ZigZag::Encode32`（方法）

```cpp
static UInt32 Encode32(Int32 value) noexcept
```

把 32 位有符号整数映射为无符号 ZigZag 码。

- 参数 `value`：有符号输入。
- 返回：ZigZag 编码值。
#### `ZigZag::Decode32`（方法）

```cpp
static Int32 Decode32(UInt32 value) noexcept
```

还原 32 位 ZigZag 码为有符号整数。

- 参数 `value`：ZigZag 编码值。
- 返回：原始有符号整数。
#### `ZigZag::Encode64`（方法）

```cpp
static UInt64 Encode64(Int64 value) noexcept
```

把 64 位有符号整数映射为无符号 ZigZag 码。

- 参数 `value`：有符号输入。
- 返回：ZigZag 编码值。
#### `ZigZag::Decode64`（方法）

```cpp
static Int64 Decode64(UInt64 value) noexcept
```

还原 64 位 ZigZag 码为有符号整数。

- 参数 `value`：ZigZag 编码值。
- 返回：原始有符号整数。
#### `ZigZag::EncodeDelta32`（方法）

```cpp
static SizeType EncodeDelta32(const Int32* data, SizeType count, UInt32* output, Int32 previous = 0) noexcept
```

对 32 位数组做前向差分并编码为 ZigZag 无符号值。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组，可与输入相同。
- 参数 `previous`：首个元素之前的前值，默认为 0。
- 返回：写出元素数；空指针返回 0。
#### `ZigZag::DecodeDelta32`（方法）

```cpp
static SizeType DecodeDelta32(const UInt32* data, SizeType count, Int32* output, Int32 previous = 0) noexcept
```

还原差分 ZigZag 数组为原始 32 位序列。

- 参数 `data`：ZigZag 差分数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组，可与输入相同。
- 参数 `previous`：首个元素之前的前值，默认为 0。
- 返回：写出元素数；空指针返回 0。
#### `ZigZag::EncodeDelta64`（方法）

```cpp
static SizeType EncodeDelta64(const Int64* data, SizeType count, UInt64* output, Int64 previous = 0) noexcept
```

对 64 位数组做前向差分并编码为 ZigZag 无符号值。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组，可与输入相同。
- 参数 `previous`：首个元素之前的前值，默认为 0。
- 返回：写出元素数；空指针返回 0。
#### `ZigZag::DecodeDelta64`（方法）

```cpp
static SizeType DecodeDelta64(const UInt64* data, SizeType count, Int64* output, Int64 previous = 0) noexcept
```

还原差分 ZigZag 数组为原始 64 位序列。

- 参数 `data`：ZigZag 差分数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出数组，可与输入相同。
- 参数 `previous`：首个元素之前的前值，默认为 0。
- 返回：写出元素数；空指针返回 0。
## ASL/Compression/Deflate.h

#### `DeflateLevel`（类型）

```cpp
enum class DeflateLevel : UInt8 {
```

DEFLATE 的压缩等级；等级只影响编码器的搜索强度与块形式，不影响可解性。

- 说明：等级同时控制两件事：LZ77 哈希链的搜索深度，以及是否值得为每块建动态码表。 Store 完全不压缩；Fast 只探 16 步且只用固定码表（省下三次建树）；Default 探 64 步并在三种块形式里择优；Best 探 256 步并启用惰性匹配（下一个位置能 吃到更长匹配时先写一个字面量）。`DeflateLevel` 与 zlib 的 `Z_DEFAULT_COMPRESSION` 等档位没有数值对应关系，只是形状相似。
#### `Store`（枚举值）

```cpp
Store = 0
```

不压缩：每 65535 字节一个 stored 块，输出体积约为输入 + 5 字节/块。

#### `Fast`（枚举值）

```cpp
Fast = 1
```

快速：哈希链只探 16 步，适合热路径或已压缩数据。

#### `Default`（枚举值）

```cpp
Default = 2
```

默认：哈希链探 64 步，在速度与压缩率之间取平衡。

#### `Best`（枚举值）

```cpp
Best = 3
```

最佳：哈希链探 256 步，尽量榨干重复模式。

#### `InflateStatus`（类型）

```cpp
enum class InflateStatus : UInt8 {
```

逐块解压的结果，供增量解码器判断"该等更多输入"还是"数据真的坏了"。

- 说明：截断与损坏在块内部无法区分（两者都表现为"读到一半没有字节"），因此这里把 这类失败统一报成 `NeedMoreInput`，由调用方在输入明确结束时升级为错误。 只有"输出超过上限"这种与输入长度无关的失败才直接判 `Failed`。
#### `BlockComplete`（枚举值）

```cpp
BlockComplete = 0
```

正好解完一个块，位流可以继续。

#### `NeedMoreInput`（枚举值）

```cpp
NeedMoreInput = 1
```

当前缓冲不足以解完这个块，需要更多输入。

#### `Failed`（枚举值）

```cpp
Failed = 2
```

数据确实不可解（例如保留块类型、输出超限）。

#### `ReverseBits`（方法）

```cpp
inline UInt32 ReverseBits(UInt32 bits, UInt32 bitCount) noexcept
```

把 的低 位按位翻转。

- 参数 `bits`：待翻转的值，只用低位部分。
- 参数 `bitCount`：有效位数，0~32；为 0 时返回 0。
- 返回：翻转后的值，位宽不变。
- 说明：DEFLATE 的 Huffman 码按 MSB-first 定义，而位流是 LSB-first 追加，所以 写入前必须把码字翻过来。这里逐位循环而不是 64 位掩码技巧，因为码长最多 15 位、调用频率远低于解压路径，可读性更重要。
#### `WindowSize`（字段）

```cpp
inline constexpr UInt32 WindowSize = 32768
```

LZ77 滑动窗口大小（32 KiB），同时也是最大回溯距离。

#### `MinMatchLength`（字段）

```cpp
inline constexpr UInt32 MinMatchLength = 3
```

最小匹配长度；短于 3 的匹配不划算（长度码加距离码至少要 13 位）。

#### `MaxMatchLength`（字段）

```cpp
inline constexpr UInt32 MaxMatchLength = 258
```

最大匹配长度，由长度码 285 定义。

#### `MaxCodeLength`（字段）

```cpp
inline constexpr UInt32 MaxCodeLength = 15
```

DEFLATE 允许的最大 Huffman 码长。

#### `LiteralSymbolCount`（字段）

```cpp
inline constexpr UInt32 LiteralSymbolCount = 288
```

字面量/长度符号上限，含 286、287 两个保留值。

#### `DistanceSymbolCount`（字段）

```cpp
inline constexpr UInt32 DistanceSymbolCount = 32
```

距离符号上限，含 30、31 两个保留值。

#### `HashBucketCount`（字段）

```cpp
inline constexpr UInt32 HashBucketCount = 1u << 15
```

哈希桶数量：2^15 个桶配 32 KiB 窗口，平均链长约 1。

#### `MaxStoredBlock`（字段）

```cpp
inline constexpr UInt32 MaxStoredBlock = 65535
```

stored 块单块能承载的最大字节数（LEN 是 16 位字段）。

#### `MaxBlockTokens`（字段）

```cpp
inline constexpr UInt32 MaxBlockTokens = 16384
```

一个令牌块最多容纳多少个令牌。

- 说明：16384 是"频率统计收敛"和"表头开销占比"之间的折中：块越大，Huffman 表 越贴近整体分布、表头越摊薄，但一次编码要缓存的令牌也越多；16384 个令牌 最多占 64 KiB 内存，而表头只有几十字节，占比已经低于 0.1%。
#### `LengthBase`（字段）

```cpp
inline constexpr UInt16 LengthBase[29] = { 3, 4, 5, 6, 7, 8, 9, 10, 11, 13, 15, 17, 19, 23, 27, 31, 35, 43, 51, 59, 67, 83, 99, 115, 131, 163, 195, 227, 258 }
```

长度码 257~285 的起始长度（RFC 1951 §3.2.5）。

#### `LengthExtraBits`（字段）

```cpp
inline constexpr UInt8 LengthExtraBits[29] = { 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 1, 2, 2, 2, 2, 3, 3, 3, 3, 4, 4, 4, 4, 5, 5, 5, 5, 0 }
```

与 `LengthBase` 一一对应的附加位数；码 285 没有附加位。

#### `DistanceBase`（字段）

```cpp
inline constexpr UInt16 DistanceBase[30] = { 1, 2, 3, 4, 5, 7, 9, 13, 17, 25, 33, 49, 65, 97, 129, 193, 257, 385, 513, 769, 1025, 1537, 2049, 3073, 4097, 6145, 8193, 12289, 16385, 24577 }
```

距离码 0~29 的起始距离（RFC 1951 §3.2.5）。

#### `DistanceExtraBits`（字段）

```cpp
inline constexpr UInt8 DistanceExtraBits[30] = { 0, 0, 0, 0, 1, 1, 2, 2, 3, 3, 4, 4, 5, 5, 6, 6, 7, 7, 8, 8, 9, 9, 10, 10, 11, 11, 12, 12, 13, 13 }
```

与 `DistanceBase` 一一对应的附加位数，最大 13（覆盖到 32768）。

#### `CodeLengthOrder`（字段）

```cpp
inline constexpr UInt8 CodeLengthOrder[19] = { 16, 17, 18, 0, 8, 7, 9, 6, 10, 5, 11, 4, 12, 3, 13, 2, 14, 1, 15 }
```

码长码（0~18）在 dynamic 块头里的传输顺序（RFC 1951 §3.2.7）。 不是自然序；HCLEN 只给出前缀若干项，剩余项按 0 处理。

#### `LengthCodeIndex`（方法）

```cpp
inline UInt32 LengthCodeIndex(UInt32 length) noexcept
```

按长度查长度码下标（0 对应符号 257，28 对应 285）。

- 参数 `length`：匹配长度，约定范围 3~258。
- 返回：长度码下标；从大到小找第一个 `base <= length` 的码， 保证 258 归到码 285 而不是码 284 的附加区间。
#### `DistanceCodeIndex`（方法）

```cpp
inline UInt32 DistanceCodeIndex(UInt32 distance) noexcept
```

按距离查距离码（0~29）。

- 参数 `distance`：回溯距离，约定范围 1~32768。
- 返回：覆盖该距离的距离码；同样从大到小查找，避免边界值落到低一档。
#### `FillFixedLiteralLengths`（方法）

```cpp
inline void FillFixedLiteralLengths(UInt8 (&lengths)[LiteralSymbolCount]) noexcept
```

固定 Huffman 块的字面量/长度码长表（RFC 1951 §3.2.6）。

- 参数 `lengths`：输出数组，长度必须是 288。
- 说明：0~143 用 8 位、144~255 用 9 位、256~279 用 7 位、280~287 用 8 位。 这组码长满足 Kraft 等式（1/4 + 1/2 + 1/4 = 1），因此用通用规范 Huffman 构造即可得到与 RFC 完全一致的码字，不必手抄码表——手抄错一位就会得到 "看起来合理但永远对不上"的静默错误。
#### `Hash3`（方法）

```cpp
inline UInt32 Hash3(const UInt8* data) noexcept
```

三字节乘法散列，取乘积高位使 2^15 个桶近似均匀。

- 参数 `data`：指向至少 3 个可读字节的起点。
- 返回：0 ~ `HashBucketCount - 1` 之间的桶下标。
- 说明：先拼成 24 位再乘黄金比例常数：乘法把低位的规律性推到高位，取高位就能 避开"ASCII 文本低位分布极偏"的问题。这里不做滚动更新，因为一次性压缩 不需要 zlib 那种逐字节递推的省算力技巧。
#### `ChainLimit`（方法）

```cpp
inline UInt32 ChainLimit(DeflateLevel level) noexcept
```

把压缩等级映射为哈希链的最大搜索深度。

- 参数 `level`：压缩等级。
- 返回：每步最多比较多少个候选位置；Store 返回 0（不做匹配搜索）。
- 说明：等级除了决定这里的搜索深度，还决定是否启用动态码表与惰性匹配（见 `CompressBlocks`）。Best 用 256 步已覆盖绝大多数重复模式，再深 收益递减而耗时线性上升。
#### `BitWriter`（类型）

```cpp
class BitWriter final {
```

DEFLATE 位流写入器：把位按 LSB-first 追加到 `Collections::List<UInt8>`。

- 说明：内部维护一个 64 位累加器与 0~7 的位计数，写满 8 位就吐一个字节。因为单次 最多写 32 位，累加器最多用到 7 + 32 = 39 位，UInt64 足够，不会溢出。 对象只持有目标容器的引用（不拥有），生命周期由调用方保证；容器扩容不影响 正确性，因为每次都通过引用重新取指针。
#### `BitWriter::BitWriter`（方法）

```cpp
explicit BitWriter(Collections::List<UInt8>& output) noexcept : target(&output) , buffer(0) , bufferedBits(0)
```

绑定输出容器；已有内容会被保留，新字节追加在末尾。

- 参数 `output`：接收位流的容器，必须以引用形式活得比本对象长。
#### `BitWriter::WriteBits`（方法）

```cpp
void WriteBits(UInt32 value, UInt32 bitCount)
```

写入不超过 32 位的字段，低位先出。

- 参数 `value`：待写入的值；高于 的位被忽略。
- 参数 `bitCount`：要写多少位，0 表示不写；大于 32 时按 32 处理。
- 说明：这里刻意不检查"写的是否超出容器容量"——输出是内存容器，容量由 List 自行增长；真正的错误只可能来自分配失败，那属于 List 的异常范围。
#### `BitWriter::WriteHuffmanCode`（方法）

```cpp
void WriteHuffmanCode(UInt32 code, UInt32 bitCount)
```

写入一个 Huffman 码：先按 MSB-first 取码，翻转后再按 LSB-first 写入。

- 参数 `code`：规范码，按 RFC 表里的 MSB-first 形式给出。
- 参数 `bitCount`：码长，1~15。
- 说明：这是全文件唯一需要"反转位序"的地方。漏掉这一步时压缩端与解压端都是 自己写的会互相抵消（自测能过），但与真实 zlib 数据一交叉就立刻失败， 所以单独抽成有名字的函数而不是让调用方自己拼。
#### `BitWriter::WriteAlignedByte`（方法）

```cpp
void WriteAlignedByte(UInt8 value)
```

补齐到字节边界后再写一个整字节。

- 参数 `value`：要写入的字节。
- 说明：stored 块头之后的数据区必须是字节对齐的，这个入口把"补零 + 写字节"合成一步。
#### `BitWriter::WriteAlignedBytes`（方法）

```cpp
void WriteAlignedBytes(const UInt8* data, SizeType size)
```

补齐到字节边界后追加一段连续字节。

- 参数 `data`：源数据； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 说明：stored 块的数据区走这里：一次 PushRange 比逐字节 PushBack 快，且 不会在补充字节与数据之间插进多余的分支。
#### `BitWriter::TakeRemainder`（方法）

```cpp
void TakeRemainder(UInt32& bits, UInt32& count) const noexcept
```

取出尚未落地的缓冲位（0~7 位），用于跨调用保持位连续性。

- 参数 `bits`：输出位值，低位对齐。
- 参数 `count`：输出位数，0~7。
- 说明：DEFLATE 的块之间没有"对齐标记"，因此把流切成多段写入时，上一段末尾的 不完整字节必须由下一段接着写。丢掉这几位（或者当成填充补零）会让下一块 的块头错位，解压端读到的就是垃圾——这正是"分段压缩能在自家解压器上跑通、 交给 zlib 就报 LEN/NLEN 不匹配"的根因。
#### `BitWriter::SeedRemainder`（方法）

```cpp
void SeedRemainder(UInt32 bits, UInt32 count) noexcept
```

用上一段遗留的缓冲位初始化写入器。

- 参数 `bits`：遗留位值。
- 参数 `count`：遗留位数，必须小于 8。
#### `BitWriter::AlignToByte`（方法）

```cpp
void AlignToByte() noexcept
```

把当前位缓冲的剩余高位补零后落成一个字节；已在边界上则什么都不做。

- 说明：补零是 RFC 1951 对 stored 块的要求（"skip any remaining bits in current partially used byte"）。丢弃未满字节里已写入的位是安全的：那里只可能是 本块最后几个字段的填充。
#### `BitWriter::BitPosition`（方法）

```cpp
UInt64 BitPosition() const noexcept
```

从流开始算起已经写出的总位数（含尚未落地的缓冲位）。

- 返回：位数，等于 `ByteCount() * 8 + 缓冲位数`。
#### `BitWriter::ByteCount`（方法）

```cpp
SizeType ByteCount() const noexcept
```

已经落地到容器的整字节数；用于在 stored 块里回填 LEN/NLEN。

- 返回：容器当前长度，不含尚未凑满一字节的缓冲位。
#### `BitReader`（类型）

```cpp
class BitReader final {
```

DEFLATE 位流读取器：按 LSB-first 从只读缓冲取位，越界一律返回 false。

- 说明：读取失败时**不推进**读指针：调用方在判断失败后可以直接放弃，也可以换一种 解释重试，不会因为"读了一半"而错位。这一点对"截断输入必须干净地失败" 很关键——如果越界时推进了指针，后续错误信息就会指向错误的偏移。
#### `BitReader::BitReader`（方法）

```cpp
explicit BitReader(const UInt8* data, SizeType size) noexcept : source(data) , byteLength(size) , bitOffset(0)
```

绑定一段只读字节。

- 参数 `data`：数据起点； 为 0 时可为 nullptr。
- 参数 `size`：字节数，读取位置以位为单位从这里推导。
#### `BitReader::ReadBits`（方法）

```cpp
bool ReadBits(UInt32 bitCount, UInt32& out)
```

读若干位，LSB-first 组装到 的低位。

- 参数 `bitCount`：要读的位数，1~32。
- 参数 `out`：输出值，高位补 0；失败时被置 0。
- 返回：剩余位不足或参数非法时返回 false，且读指针不动。
- 说明：位序不能换：DEFLATE 的字段是"最低位先出现在流里"，所以第 i 个读到的位 要放到结果的第 i 位，而不是左移累加。
#### `BitReader::ReadAlignedByte`（方法）

```cpp
bool ReadAlignedByte(UInt8& out)
```

先对齐到字节边界，再读一个整字节。

- 参数 `out`：输出字节；失败时被置 0。
- 返回：对齐后仍有完整字节时返回 true。
- 说明：对齐会丢弃当前字节里剩余的填充位。RFC 1951 允许这些位是任意值，所以 "跳过"而不是"校验为零"才是正确行为。
#### `BitReader::ReadAlignedBytes`（方法）

```cpp
bool ReadAlignedBytes(UInt8* destination, SizeType byteCount)
```

先对齐到字节边界，再读一段连续字节。

- 参数 `destination`：目标缓冲，必须能容纳 字节。
- 参数 `byteCount`：字节数；0 时直接成功。
- 返回：剩余不足时返回 false，且不写目标缓冲、不推进读指针。
- 说明：stored 块的数据区走这条路径：一次 memcpy 比逐字节读快得多，也保证原子性。
#### `BitReader::AlignToByte`（方法）

```cpp
void AlignToByte() noexcept
```

把读位置推到下一个字节边界，丢弃本字节剩余的填充位。

#### `BitReader::HasBits`（方法）

```cpp
bool HasBits() const noexcept
```

是否还有未消费的位。

- 返回：读位置严格小于总位数时为 true。
#### `BitReader::BitPosition`（方法）

```cpp
UInt64 BitPosition() const noexcept
```

从流起点算起已消费的位数。

- 返回：位偏移；可用于错误信息里定位出错位置。
#### `BitReader::SeekBits`（方法）

```cpp
bool SeekBits(UInt64 offset) noexcept
```

把读位置直接设到指定的位偏移。

- 参数 `offset`：目标位偏移。
- 返回：偏移不超过总位数时返回 true 并生效；越界时返回 false 且不改动位置。
- 说明：给"可恢复解压"用：增量解码器在每个块结束时记下位偏移，下一批数据到达后 从该偏移继续，而不是从头重扫整个流。允许偏移停在非字节边界上——块与块 之间本来就没有对齐要求。
#### `Checksums`（类型）

```cpp
class Checksums final {
```

DEFLATE 相关的两种校验：Adler-32（zlib 容器）与 CRC-32（gzip 容器）。

- 说明：两者都提供 seed 形参以支持分片累计：把上一次的返回值传回去即可，等价于对 拼接后的整段数据算一次。
#### `Checksums::Checksums`（方法）

```cpp
Checksums()
```

禁用实例化：只有静态函数，没有状态。

#### `Checksums::Adler32`（方法）

```cpp
static UInt32 Adler32(const UInt8* data, SizeType size, UInt32 seed = 1) noexcept
```

计算 RFC 1950 定义的 Adler-32。

- 参数 `data`：数据起点； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `seed`：上一次的结果；首次调用传 1（这也是空数据的校验值）。
- 返回：32 位校验值，高 16 位是 B、低 16 位是 A。
- 说明：模数是 65521（小于 2^16 的最大素数）。为了不做除法，每 5552 字节才取一次 模：5552 是使 B 在累加过程中不会溢出 UInt32 的最大块长（255*n*(n+1)/2 与 65521*(n+1) 都小于 2^32-1）。超过这个块长就必须中途归约，否则会静默溢出。
#### `Checksums::Crc32`（方法）

```cpp
static UInt32 Crc32(const UInt8* data, SizeType size, UInt32 seed = 0)
```

计算 CRC-32/ISO-HDLC（即 gzip、PNG、ZIP 用的那种）。

- 参数 `data`：数据起点； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `seed`：上一次的结果；首次调用传 0（与 zlib 的 crc32(0, ...) 一致）。
- 返回：32 位校验值。
- 说明：直接复用 `Cryptography::Crc`：它已经按 CRC RevEng 目录实现了 CRC-32/ISO-HDLC（poly 0x04C11DB7、init/xorout 全 1、refin/refout 为真， check 值 0xCBF43926），再造一张 256 项表只会多一份手抄风险。 关键映射是 `init = ReverseBits32(seed) ^ 0xFFFFFFFF`，不是 `seed ^ 0xFFFFFFFF`：`Crc::Compute` 的引擎是 MSB-first，输出时会 做一次 `ReflectOut`（32 位全翻转）再异或；而 crc32 的 seed 语义是 "上一段已经翻转、已经异或过的最终值"。把最终值直接当寄存器初值，等于把 上一次的输出又翻转了一遍。seed=0 时两种写法恰好重合（0 翻转仍是 0， 异或全 1 后是 0xFFFFFFFF），所以单段调用永远看不出问题——分片累计 （例如流式 gzip 的 CRC）才会静默算出错误值。
#### `HuffmanCode`（类型）

```cpp
struct HuffmanCode final {
```

规范 Huffman 码表（RFC 1951 §3.2.2），用于 fixed/dynamic 两族码表。

- 说明：只保存"码长到符号"的规范排布，不展开成大查找表：DEFLATE 的码表最多 288 个 符号、码长 15，逐位解码已经足够快，而查表会把对象撑到几十 KB，放在栈上很危险。 每个对象约 1.5 KB，仍建议不要一次建太多份。
#### `HuffmanCode::Build`（方法）

```cpp
static bool Build(const UInt8* lengths, SizeType symbolCount, HuffmanCode& out, String& error)
```

由码长表构造规范码表。

- 参数 `lengths`：每个符号的码长，0 表示该符号不使用。
- 参数 `symbolCount`：符号个数，最多 288。
- 参数 `out`：输出码表；失败时保持无效状态（`IsValid` 为 false）。
- 参数 `error`：失败原因；成功时被清空。
- 返回：码表合法时返回 true。
- 说明：拒绝三种非法输入，这是安全解码的前提： 1. 超额订阅（over-subscribed）：Kraft 和大于 1，即出现"两个不同符号共享 同一码字前缀"的矛盾，任何解码都会产生歧义，必须报错而不是随便挑一个； 2. 完全不完整：所有码长都为 0，没有可解码的符号； 3. 一般意义的不完整（Kraft 和小于 1）。这里唯一放行的特例是"只有一个 符号且码长为 1"——RFC 1951 §3.2.7 明确说只用一个距离码时就该这样编码， 剩下那个码字永远不出现，属于合法的 incomplete code。其它不完整码表在 zlib 里同样被拒绝，放行会让损坏数据被解成看似合理的垃圾。
#### `HuffmanCode::Encode`（方法）

```cpp
bool Encode(UInt32 symbol, UInt32& bits, UInt32& bitCount) const noexcept
```

把 编码为规范码。

- 参数 `symbol`：符号值，必须小于构造时的符号个数且码长非 0。
- 参数 `bits`：输出码字，**MSB-first**，调用方需先翻转再交给 BitWriter。
- 参数 `bitCount`：输出码长。
- 返回：符号可用时返回 true；未构造、越界或该符号码长为 0 时返回 false。
- 说明：这里坚持返回 MSB-first 的规范码而不是直接反转：解码端与编码端的对称性 更容易验证，也让"到底哪一层负责翻转"只有一个明确答案（BitWriter 的 WriteHuffmanCode）。
#### `HuffmanCode::Decode`（方法）

```cpp
bool Decode(BitReader& reader, UInt32& symbol) const
```

从位流解码一个符号。

- 参数 `reader`：位流读取器，读到一半失败时其位置可能已前移。
- 参数 `symbol`：输出符号。
- 返回：读到的码字属于本表时返回 true；位流耗尽或码字未定义时返回 false。
- 说明：采用规范解码（与 zlib 的 puff 相同）：逐位读入并左移进累积码，每加一位就 判断该长度下的码字区间 [first, first + count) 是否命中。命中时按"小于该 长度的码字数"换算符号下标。这正好抵消了编码端的位序反转：位流按发送顺序 逐位到达，累积码自然回到 MSB-first 的数值。 与查表法相比它省内存但慢一些；码长上限 15，最坏每符号 15 次一位读。
#### `HuffmanCode::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

码表是否可用于编解码。

- 返回：成功通过 `Build` 后为 true。
#### `HuffmanCode::SymbolCount`（方法）

```cpp
SizeType SymbolCount() const noexcept
```

实际拥有码字的符号个数（码长非 0 的数量）。

- 返回：0 ~ 288；未构造时为 0。注意它可能小于构造时传入的符号个数， 因为一列全 0 的码长表示"该符号不使用"。
#### `HuffmanCode::MaxBitLength`（方法）

```cpp
UInt32 MaxBitLength() const noexcept
```

本表的最大码长。

- 返回：1 ~ 15；未构造时为 0。
- 说明：dynamic 块头里码长码的最大长度也必须落入 15，越界要在读之前就拒绝。
#### `HuffmanCode::ReverseBits`（方法）

```cpp
static UInt32 ReverseBits(UInt32 bits, UInt32 bitCount) noexcept
```

把 MSB-first 的规范码翻转为 DEFLATE 位流所需的 LSB-first 值。

- 参数 `bits`：规范码。
- 参数 `bitCount`：码长。
- 返回：可直接交给 `BitWriter::WriteBits` 的值。
- 说明：对外暴露是为了让调用方（含测试）能显式验证位序，而不必依赖内部细节。
#### `Deflate`（类型）

```cpp
class Deflate final {
```

RFC 1951 原始 DEFLATE 流的压缩与解压。

- 说明：压缩端先做 LZ77（32 KiB 窗口 + 3 字节哈希链），再把令牌按块编码成 stored / 固定 Huffman / 动态 Huffman 中位数最少的一种；解压端是完整的三种 块类型解码器。两端共享同一套长度/距离表，避免"编码用一张表、解码用另一张表" 这类只有交叉测试才能发现的错位。
#### `Deflate::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, DeflateLevel level, String& error)
```

把一段内存压缩为原始 DEFLATE 位流（无 zlib 头、无校验尾）。

- 参数 `input`：输入数据； 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 参数 `out`：输出容器；成功时被清空并填成完整位流，失败时内容未定义。
- 参数 `level`：压缩等级；`Store` 产出 stored 块，其余产出 fixed 块。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
- 说明：单块输出：整个输入放在一个 BFINAL=1 的块里，不会切成多块（stored 例外， 受 16 位 LEN 限制必须每 65535 字节一块）。超过 2 GiB 的输入无法用 Int32 表示哈希链位置，自动退回 stored，保证不会因为位置回绕而产生错误匹配。
#### `Deflate::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, String& error)
```

省略压缩等级的版本，等价于传 `DeflateLevel::Default`。

- 参数 `input`：输入数据。
- 参数 `size`：输入字节数。
- 参数 `out`：输出容器。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
- 说明：用重载而不是默认实参，是因为 排在 level 之后， C++ 不允许"非尾部形参带默认值"；拆成两个入口既保留了 `Compress(in, n, out, error)` 的写法，也不必给引用形参造一个哑对象。
#### `Deflate::CompressWithDictionary`（方法）

```cpp
static bool CompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize, const UInt8* input, SizeType size, Collections::List<UInt8>& out, DeflateLevel level, String& error)
```

用预设字典压缩：解压时必须提供同一份字典。

- 参数 `dictionary`：字典字节；nullptr 表示无字典。
- 参数 `dictionarySize`：字典字节数，只有最后 32768 字节有效。
- 参数 `input`：输入数据。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `level`：压缩等级。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
- 说明：典型用途是 HTTP 的 `deflate-dict` 与 RFC 1950 的 FDICT：双方事先约定 一段"领域字典"（例如一组常见 JSON 键名），短消息的重复内容就能直接命中 字典而不必自带。字典本身不进入压缩产物，因此字典选得越贴合数据， 收益越大；选错则连表头开销都收不回来。
#### `Deflate::Decompress`（方法）

```cpp
static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

解压原始 DEFLATE 位流。

- 参数 `input`：位流起点； 为 0 时可为 nullptr。
- 参数 `size`：位流字节数。
- 参数 `out`：输出容器；成功时被清空并填成解压结果。
- 参数 `maxOutputBytes`：允许的最大输出字节数，0 表示不限。
- 参数 `error`：失败原因；成功时被清空。
- 返回：解压成功返回 true。
- 说明：是防解压炸弹的唯一闸门：DEFLATE 的压缩比 理论上没有上限（几百字节可膨胀成几 GB），因此在没有显式上限时本函数会 按流内容持续增长内存。处理不可信输入时务必给一个业务上合理的上界 （例如"不超过 HTTP 请求声明的长度"）。 中途失败时 被清空，避免调用方误用半截数据。
#### `Deflate::DecompressWithConsumed`（方法）

```cpp
static bool DecompressWithConsumed(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, SizeType& consumed, String& error)
```

解压原始 DEFLATE 位流，并报告它占用了多少字节输入。

- 参数 `input`：位流起点； 为 0 时可为 nullptr。
- 参数 `size`：位流字节数。
- 参数 `out`：输出容器；成功时被清空并填成解压结果。
- 参数 `maxOutputBytes`：允许的最大输出字节数，0 表示不限。
- 参数 `consumed`：成功时为位流占用的整字节数（末字节按向上取整）， 失败时为 0。用于在同一段输入里继续解析后续结构（gzip 的 CRC/ISIZE、 多成员拼接等）。
- 参数 `error`：失败原因；成功时被清空。
- 返回：解压成功返回 true。
- 说明：DEFLATE 流本身以位为单位结束，最后一个字节里通常还剩若干填充位。容器格式 （gzip、zlib）的尾部总在下一字节边界上，因此这里按 `ceil(bits/8)` 汇报占用长度，而不是精确的位数——调用方拿到的游标可以直接用于后续 定长字段的读取。 不检查"位流之后还有没有多余字节"：拼接多个 DEFLATE 流是合法用法， 判定尾部内容属于谁由容器层负责。
#### `Deflate::DecompressWithDictionary`（方法）

```cpp
static bool DecompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize, const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

用预设字典解压原始 DEFLATE 位流。

- 参数 `dictionary`：字典字节；必须与压缩端使用的完全一致。
- 参数 `dictionarySize`：字典字节数，只有最后 32768 字节参与回溯。
- 参数 `input`：位流起点。
- 参数 `size`：位流字节数。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `maxOutputBytes`：允许的最大输出字节数，0 表示不限。
- 参数 `error`：失败原因；成功时被清空。
- 返回：解压成功返回 true。
- 说明：字典被当作"流开始之前已经输出过的字节"参与回溯，但不计入输出、也不占用 ：上限针对的是真正交付给调用方的数据。 字典不匹配不会立刻暴露成"距离越界"——大多数情况下会解出一段长度正确、 内容错误的数据，因此容器层（RFC 1950 的 DICTID）才用 Adler-32 提前校验。
#### `Deflate::InflateOneBlock`（方法）

```cpp
static InflateStatus InflateOneBlock(const UInt8* input, SizeType size, UInt64 startBit, Collections::List<UInt8>& out, SizeType maxOutputBytes, const UInt8* dictionary, SizeType dictionarySize, bool& finished, UInt64& endBit, String& error, bool enforceOutputLimit = false)
```

从指定位偏移开始，只解一个 DEFLATE 块并报告块结束位置。

- 参数 `input`：位流缓冲。
- 参数 `size`：缓冲字节数。
- 参数 `startBit`：本块起始位偏移（可以停在字节中间）。
- 参数 `out`：输出容器；本块解出的字节被追加。
- 参数 `maxOutputBytes`：本块允许写入的最大字节数，0 表示不限。
- 参数 `dictionary`：回溯字典，可空。
- 参数 `dictionarySize`：字典字节数。
- 参数 `finished`：输出本块是否为 BFINAL 块。
- 参数 `endBit`：输出本块结束后的位偏移（仅 `BlockComplete` 时有效）。
- 参数 `error`：失败或需要更多输入时的原因。
- 返回：块完成 / 需要更多输入 / 数据不可解。
- 说明：这是增量解压的积木：调用方持有一段缓冲与一个"块边界"位偏移，反复调用本函数 推进。返回 `NeedMoreInput` 时 里可能已有本块的 部分输出（函数无法在块中间回滚），调用方应丢弃这一段的增量、保留位偏移 不变，等新数据到了再重试同一个块。 之所以按块而不是按"每条指令"切分，是因为块内状态（Huffman 表、窗口）在 块边界上可以完整重建，不需要把解码器写成显式状态机。
#### `Deflate::DecompressTo`（方法）

```cpp
static bool DecompressTo(const UInt8* input, SizeType size, UInt8* output, SizeType outputCapacity, SizeType& written, String& error)
```

把原始 DEFLATE 位流解压到调用方预分配的定长缓冲。

- 参数 `input`：位流起点。
- 参数 `size`：位流字节数。
- 参数 `output`：目标缓冲，容量由 给出。
- 参数 `outputCapacity`：目标缓冲容量；0 时只接受空结果。
- 参数 `written`：实际写出的字节数；失败时为 0。
- 参数 `error`：失败原因；成功时被清空。
- 返回：解压成功且完全装进目标缓冲时返回 true。
- 说明：适用于"已知原始大小"的场景（例如 zlib 头里没有长度、但协议另有声明）： 一次分配到位，避免 List 反复扩容与最后的大块拷贝。 缓冲不足时返回 false 而不是部分成功——部分结果对调用方没有意义，且会让 "写出去的长度"与"实际内容"不一致。
#### `Zlib`（类型）

```cpp
class Zlib final {
```

RFC 1950 zlib 容器：2 字节头 + DEFLATE 数据 + 大端 Adler-32。

- 说明：与 `Deflate` 的差别只在包装：头部携带压缩等级提示与窗口大小，尾部带 完整性校验。解压时**必须**校验 Adler-32，否则截断/篡改的数据会被当成成功。
#### `Zlib::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, DeflateLevel level, String& error)
```

压缩为 zlib 流。

- 参数 `input`：输入数据； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写为完整 zlib 流。
- 参数 `level`：压缩等级，决定 `FLEVEL` 提示位与 DEFLATE 块类型。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
- 说明：头部第二字节按 RFC 1950 §2.2 选择：Store/Fast 用 0x01（FLEVEL=0，最快）、 Default 用 0x9C（FLEVEL=2）、Best 用 0xDA（FLEVEL=3）。三者都满足 (0x78*256 + FLG) % 31 == 0 的 FCHECK 约定，因此任意解压器都能直接接受。 FLEVEL 只是给解压端的性能提示，不参与解码决策。
#### `Zlib::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, String& error)
```

省略压缩等级的版本，等价于传 `DeflateLevel::Default`。

- 参数 `input`：输入数据。
- 参数 `size`：输入字节数。
- 参数 `out`：输出容器；成功时为完整 zlib 流。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
- 说明：同 `Deflate::Compress`：error 位于 level 之后，无法用默认实参表达， 因此提供 4 参重载。默认档位是 Default，头部相应写 0x789C。
#### `Zlib::CompressWithDictionary`（方法）

```cpp
static bool CompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize, const UInt8* input, SizeType size, Collections::List<UInt8>& out, DeflateLevel level, String& error)
```

用预设字典压缩为带 FDICT 的 zlib 流。

- 参数 `dictionary`：字典字节；nullptr 表示无字典（退化为普通压缩）。
- 参数 `dictionarySize`：字典字节数，只有最后 32768 字节参与匹配。
- 参数 `input`：输入数据。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写为完整 zlib 流。
- 参数 `level`：压缩等级。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
- 说明：FDICT 置位后头部多出 4 字节 DICTID（字典的 Adler-32，大端），解压端必须 提供同一份字典才能解。DICTID 的作用不是安全校验，而是把"字典选错了" 这种必然导致数据错乱的情况提前暴露成明确的错误——否则解出来的是长度 正确、内容全错的字节，排查成本极高。
#### `Zlib::DecompressWithDictionary`（方法）

```cpp
static bool DecompressWithDictionary(const UInt8* dictionary, SizeType dictionarySize, const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

用预设字典解压 zlib 流（支持 FDICT，也接受未置位 FDICT 的普通流）。

- 参数 `dictionary`：字典字节；流里声明了 FDICT 时必须提供。
- 参数 `dictionarySize`：字典字节数。
- 参数 `input`：zlib 流起点。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `maxOutputBytes`：允许的最大输出字节数，0 表示不限。
- 参数 `error`：失败原因；成功时被清空。
- 返回：解压并校验通过时返回 true。
- 说明：流未声明 FDICT 时忽略字典、等价于普通 `Decompress`：同一个服务端可能 对"短消息用字典、长消息不用"两种请求都返回 `Content-Encoding: deflate`， 客户端不该为此准备两条解压路径。 声明了 FDICT 却没有提供字典、或 DICTID 不匹配，都返回明确错误而不是尝试 硬解——后者只会产出错乱数据。
#### `Zlib::Decompress`（方法）

```cpp
static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

解压 zlib 流并校验 Adler-32。

- 参数 `input`：zlib 流起点。
- 参数 `size`：字节数，至少 6（2 字节头 + 4 字节校验）。
- 参数 `out`：输出容器；成功时被覆写为解压结果。
- 参数 `maxOutputBytes`：允许的最大输出字节数，0 表示不限。
- 参数 `error`：失败原因；成功时被清空。
- 返回：头部合法、DEFLATE 数据可解且校验一致时返回 true。
- 说明：校验失败时 被清空：内容虽然"解出来了"，但已被证明 不可信，交付给调用方只会让问题延后到更难排查的地方。 尾部 4 字节不参与 DEFLATE 解码（BitReader 只覆盖 [2, size-4)），因此末尾 有额外附加数据时会被忽略，这与 zlib 的宽容行为一致。
#### `Zlib::ValidateHeader`（方法）

```cpp
static bool ValidateHeader(const UInt8* data, SizeType size, String& error)
```

只校验 2 字节 zlib 头，用于在完整解压前快速判别与诊断。

- 参数 `data`：流起点。
- 参数 `size`：字节数。
- 参数 `error`：不合法时的具体原因；合法时被清空。
- 返回：头部可被本实现解压时返回 true。
- 说明：依次检查：CM 必须是 8（DEFLATE）、CINFO 不得大于 7（窗口不超过 32 KiB）、 (CMF*256 + FLG) 必须被 31 整除（FCHECK）、FDICT 必须为 0（本实现不支持 预置字典，若置位则数据无法在缺少字典时解出，必须明确报错而不是解出垃圾）。
#### `CompressionUtil`（类型）

```cpp
class CompressionUtil final {
```

面向字符串与体积判断的便捷包装。

- 说明：这里的字符串按字节处理，不做编码转换：`String` 内部是 char 序列， 文本压缩的语义就是"把这些字节压小"，与它是不是 UTF-8 无关。
#### `CompressionUtil::CompressionUtil`（方法）

```cpp
CompressionUtil()
```

禁用实例化：全部是静态函数。

#### `CompressionUtil::CompressString`（方法）

```cpp
static bool CompressString(const String& text, Collections::List<UInt8>& out, String& error)
```

把字符串按字节压缩为 zlib 流。

- 参数 `text`：输入文本。
- 参数 `out`：输出容器；成功时为完整 zlib 流。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
#### `CompressionUtil::DecompressString`（方法）

```cpp
static bool DecompressString(const UInt8* data, SizeType size, String& out, String& error)
```

把 zlib 流解压回字符串。

- 参数 `data`：zlib 流起点。
- 参数 `size`：字节数。
- 参数 `out`：输出字符串；成功时被覆写。
- 参数 `error`：失败原因；成功时被清空。
- 返回：解压并校验通过时返回 true。
- 说明：不检查解压结果是否为合法 UTF-8：二进制数据也能原样还原，是否当作文本是 调用方的判断。空结果显式构造空串，避免 `List::Data()` 在空列表上 返回 nullptr 时把空指针交给 String 构造。
#### `CompressionUtil::CompressionRatio`（方法）

```cpp
static double CompressionRatio(SizeType originalSize, SizeType compressedSize) noexcept
```

压缩比：压缩后体积除以原始体积。

- 参数 `originalSize`：原始字节数。
- 参数 `compressedSize`：压缩后字节数。
- 返回：比值，小于 1 表示变小；原始为 0 时返回 0 以避免除零。
- 说明：返回值不带百分号，调用方自行格式化；原始为 0 视为"没有可比信息"，用 0 而不是 1 或无穷大，避免上层算出 NaN 后到处传播。
#### `CompressionUtil::LooksLikeZlib`（方法）

```cpp
static bool LooksLikeZlib(const UInt8* data, SizeType size) noexcept
```

判断一段数据是否像 zlib 流。

- 参数 `data`：数据起点。
- 参数 `size`：字节数。
- 返回：首字节为 0x78 且 (b0*256 + b1) % 31 == 0 时返回 true。
- 说明：这是"嗅探"而非校验：0x78 表示 CINFO=7、CM=8，FCHECK 再过滤掉 1/31 的 误判。若要确定可解，仍需调用 `Zlib::ValidateHeader` 与完整解压。 只读 2 字节，因此可以安全地在缩短的输入上调用。
#### `BitWriterPack`（类型）

```cpp
class BitWriterPack final {
```

LSB 优先的位写入器（写入到内部字节缓冲）。

#### `BitWriterPack::BitWriterPack`（方法）

```cpp
BitWriterPack() noexcept
```

构造空写入器。

#### `BitWriterPack::PutBits`（方法）

```cpp
bool PutBits(UInt32 value, UInt32 bits)
```

写入低位对齐的若干位（低 位有效）。

- 参数 `value`：待写入值。
- 参数 `bits`：位宽，范围 1..32。
- 返回：成功返回 true；位宽非法返回 false 且状态不变。
#### `BitWriterPack::AlignToByte`（方法）

```cpp
void AlignToByte()
```

填充 0 位直到当前字节边界。

#### `BitWriterPack::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

已写入的总位数（含尚未刷出的位）。

- 返回：位数。
#### `BitWriterPack::TakeBytes`（方法）

```cpp
String TakeBytes()
```

刷新尾部不足一字节的位并返回字节缓冲（消费内部缓冲）。

- 返回：完整位流字节。
#### `BitWriterPack::Reset`（方法）

```cpp
void Reset() noexcept
```

丢弃全部未完成位与字节，回到空状态。

#### `BitReaderSource`（类型）

```cpp
class BitReaderSource final {
```

LSB 优先的位读取器（从给定字节流按位读取）。

#### `BitReaderSource::BitReaderSource`（方法）

```cpp
explicit BitReaderSource(StringView source) noexcept : source_(source)
```

构造读取器并绑定字节视图。

- 参数 `source`：位流字节。
#### `BitReaderSource::ReadBits`（方法）

```cpp
bool ReadBits(UInt32 bits, UInt32& value) noexcept
```

读取若干位（LSB 优先组合）。

- 参数 `bits`：位宽，范围 1..32。
- 参数 `value`：成功时写入低位对齐的值；失败保持不变。
- 返回：剩余位数足够返回 true；否则不推进位置返回 false。
#### `BitReaderSource::AlignToByte`（方法）

```cpp
void AlignToByte() noexcept
```

跳过到下一个字节边界。

#### `BitReaderSource::BitsRemaining`（方法）

```cpp
SizeType BitsRemaining() const noexcept
```

剩余可读位数。

- 返回：总位数 - 当前位偏移。
#### `BitReaderSource::BitPosition`（方法）

```cpp
SizeType BitPosition() const noexcept
```

当前位偏移（自流起点）。

- 返回：已消费位数。
## ASL/Compression/DeflateStream.h

#### `DeflateEncoder`（类型）

```cpp
class DeflateEncoder final {
```

增量 DEFLATE 压缩器：分片输入、分块输出、内存有界。

- 说明：内部状态只有三项：未编码的输入尾巴、最近 32 KiB 已编码数据（下一块的字典）、 以及压缩等级与块大小。总内存约为"块大小 + 32 KiB + 匹配器的 160 KiB"， 与已经压过多少数据无关。 块与块之间通过窗口前缀实现跨块匹配：否则 32 KiB 窗口在每块开头都是空的， 长距离重复会全部失效，压缩率会比一次性压缩明显变差。
#### `DeflateEncoder::DefaultBlockSize`（字段）

```cpp
static constexpr SizeType DefaultBlockSize = 64u * 1024u
```

默认块大小：64 KiB 原始字节。

- 说明：块越大，表头越摊薄、压缩率越好，但"多久吐一次字节"的延迟越高； 64 KiB 在两者之间，且是常见网络写缓冲的整数倍。
#### `DeflateEncoder::MinBlockSize`（字段）

```cpp
static constexpr SizeType MinBlockSize = 1024u
```

最小块大小：1 KiB（再小表头开销会超过收益）。

#### `DeflateEncoder::DeflateEncoder`（方法）

```cpp
explicit DeflateEncoder(DeflateLevel level = DeflateLevel::Default, SizeType blockSize = DefaultBlockSize) noexcept : level_(level) , blockSize_(blockSize < MinBlockSize ? MinBlockSize : blockSize) , totalInput_(0) , finished_(false)
```

构造编码器。

- 参数 `level`：压缩等级。
- 参数 `blockSize`：块大小，小于 `MinBlockSize` 时按最小值处理。
#### `DeflateEncoder::Write`（方法）

```cpp
bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
```

喂入一段输入，并把已凑满的块压缩后追加到 。

- 参数 `data`：输入数据； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：只有当缓冲达到块大小才会真正压块，因此输出可能为空——这是流式压缩的 正常行为，调用方不应据此判断"压缩没生效"。 写完最后一片后必须调用 `Finish`，否则产物缺少 BFINAL 块， 解压端会认为数据被截断。
#### `DeflateEncoder::Flush`（方法）

```cpp
bool Flush(Collections::List<UInt8>& out, String& error)
```

把当前缓冲压成一个非最终块（不结束整条流）。

- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：用于"想尽快把已收数据发出去"的场景（例如长连接上的心跳刷新）。缓冲为空时 不产出任何字节：写一个空的非最终块只会浪费 5 字节，没有任何语义收益。
#### `DeflateEncoder::Finish`（方法）

```cpp
bool Finish(Collections::List<UInt8>& out, String& error)
```

压缩剩余数据并写出最终块，结束整条流。

- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：幂等：重复调用返回 true 且不再产出字节。即使从未写入任何数据，也会产出一个 只含块结束符的合法空流。
#### `DeflateEncoder::PendingBytes`（方法）

```cpp
SizeType PendingBytes() const noexcept
```

尚未编码的输入字节数。

- 返回：0 ~ 块大小-1。
#### `DeflateEncoder::TotalInput`（方法）

```cpp
UInt64 TotalInput() const noexcept
```

累计写入的输入字节数。

- 返回：已通过 `Write` 提交的总量。
#### `DeflateEncoder::IsFinished`（方法）

```cpp
bool IsFinished() const noexcept
```

是否已经调用过 `Finish`。

- 返回：结束后返回 true。
#### `DeflateDecoder`（类型）

```cpp
class DeflateDecoder final {
```

增量 DEFLATE 解压器：分片输入、按块检查点、内存有界。

- 说明：内部保留"从最近一个未完成块的起点开始"的输入字节，因此输入缓冲上界是 "一个块的压缩长度 + 本次分片长度"；另外保留最近 32 KiB 已交付数据，供下一块 做跨块回溯（否则跨块匹配会被判成距离越界）。已完成的块立即交付给调用方， 不在内部累积。 只支持无字典的流；需要预设字典时用 `Deflate::DecompressWithDictionary` 一次性解压（字典场景的数据量通常很小）。
#### `DeflateDecoder::DeflateDecoder`（方法）

```cpp
explicit DeflateDecoder(SizeType maxOutputBytes = 0, bool enforceOutputLimit = false) noexcept : checkpointBit_(0) , totalOutput_(0) , maxOutputBytes_(maxOutputBytes) , enforceOutputLimit_(enforceOutputLimit) , complete_(false)
```

构造解码器。

- 参数 `maxOutputBytes`：允许的最大输出字节数（累计）。
- 参数 `enforceOutputLimit`：true 时 0 表示严格零上限；false 时 0 表示不限。
#### `DeflateDecoder::Write`（方法）

```cpp
bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
```

喂入一段压缩数据，并尽可能多地把已完成的块解出来。

- 参数 `data`：压缩数据； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `out`：输出容器，解出的字节被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：数据仍可能可解（含"还需要更多输入"）时返回 true。
- 说明：返回 true 不代表流已经结束：调用 `IsComplete` 判断。返回 false 表示 已确定不可解（保留块类型、输出超过上限、输入缓冲区异常），此时对象的 状态不再可信。 流结束后再写入的字节会被直接忽略（不缓冲、不解码）——多成员拼接与尾部 校验由容器层负责，在这里无限缓冲只会变成内存增长点。
#### `DeflateDecoder::WriteStreaming`（方法）

```cpp
bool WriteStreaming(const UInt8* data, SizeType size, const std::function<bool(const UInt8*, SizeType)>& onBlock, String& error)
```

按完成的 DEFLATE 块调用接收器，而不累计解压输出。

- 参数 `data`：压缩输入切片。
- 参数 `size`：字节数。
- 参数 `onBlock`：接收非空块输出；返回 false 立即中止。
- 参数 `error`：失败原因。
- 返回：未发生解码或接收器错误时返回 true；输入可能仍需更多。
- 说明：回调块在 DEFLATE 校验容器尾部之前交付；gzip 容器须将其视为暂定数据。
#### `DeflateDecoder::Finish`（方法）

```cpp
bool Finish(Collections::List<UInt8>& out, String& error)
```

声明输入结束，并做最后一次解码尝试。

- 参数 `out`：输出容器，剩余字节被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：流完整（见到 BFINAL 块）时返回 true。
- 说明：这是唯一会把"数据不够"升级成错误的入口：在此之前所有"读到一半"的失败都 被当成"还没收全"。因此调用方必须在确实没有更多数据时调用它，否则会把 合法但尚未收完的流传成截断错误。
#### `DeflateDecoder::FinishStreaming`（方法）

```cpp
bool FinishStreaming(const std::function<bool(const UInt8*, SizeType)>& onBlock, String& error)
```

声明输入结束，并以块回调方式报告最后完成的输出。

- 参数 `onBlock`：接收最后的非空 DEFLATE 块。
- 参数 `error`：失败原因。
- 返回：流完整结束时返回 true；截断或回调取消时返回 false。
#### `DeflateDecoder::IsComplete`（方法）

```cpp
bool IsComplete() const noexcept
```

是否已经解到 BFINAL 块。

- 返回：流完整结束时返回 true。
#### `DeflateDecoder::BufferedInput`（方法）

```cpp
SizeType BufferedInput() const noexcept
```

当前未消费的输入字节数。

- 返回：缓冲长度；已完成时为最终块之后的残余字节数。
#### `DeflateDecoder::TakeUnconsumedInput`（方法）

```cpp
bool TakeUnconsumedInput(Collections::List<UInt8>& out)
```

把最终 DEFLATE 块之后的未消费输入移出解码器。

- 参数 `out`：接收尾随字节；调用前内容被覆写。
- 返回：仅当已遇到最终块时返回 true；输出包含未消费的完整字节。
- 说明：位流末尾向上取整到字节边界；末字节的填充位属于 DEFLATE，不返回。
#### `DeflateDecoder::TotalOutput`（方法）

```cpp
UInt64 TotalOutput() const noexcept
```

累计交付给调用方的字节数。

- 返回：输出总量。
## ASL/Compression/DeltaZigZagBulk.h

#### `DeltaZigZagBulk`（类型）

```cpp
class DeltaZigZagBulk final {
```

单调序列的差值 zigzag varint 批量编码。

- 说明：时间戳、递增 ID 这类序列相邻差值很小，先差分再 zigzag， 绝大多数值压到 1-2 字节；解码端只需累加还原。
#### `DeltaZigZagBulk::DeltaZigZagBulk`（方法）

```cpp
DeltaZigZagBulk()
```

静态类，禁止实例化。

#### `DeltaZigZagBulk::Encode`（方法）

```cpp
static SizeType Encode(const Int64* values, SizeType count, Byte* output, SizeType capacity) noexcept
```

编码差值序列。

- 参数 `values`：已排序的输入序列。
- 参数 `count`：元素个数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：容量。
- 返回：写入字节数；容量不足返回 0 且不写。
#### `DeltaZigZagBulk::Decode`（方法）

```cpp
static SizeType Decode(const Byte* input, SizeType count, Int64* values, SizeType capacity) noexcept
```

解码差值序列。

- 参数 `input`：输入缓冲。
- 参数 `count`：字节数。
- 参数 `values`：输出数组。
- 参数 `capacity`：输出容量（元素个数）。
- 返回：解码出的元素个数。
#### `DeltaZigZagBulk::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(const Int64* values, SizeType count) noexcept
```

编码后的字节数上界。

- 参数 `values`：输入序列。
- 参数 `count`：元素个数。
- 返回：字节数。
## ASL/Compression/GZip.h

#### `GZipHeader`（类型）

```cpp
struct GZipHeader final {
```

gzip 成员头部的解析结果。

- 说明：只保留对调用方有意义的字段：MTIME 按 RFC 是 Unix 时间戳（0 表示"未提供"）， XFL 是给解压器的性能提示（2 = 最大压缩、4 = 最快），OS 是生成该文件的 操作系统编号（本实现写 255 = 未知，避免伪造平台信息）。
#### `GZipHeader::Flags`（字段）

```cpp
UInt8 Flags
```

原始 FLG 字节。

#### `GZipHeader::ModifiedTime`（字段）

```cpp
UInt32 ModifiedTime
```

MTIME：Unix 时间戳，0 表示未提供。

#### `GZipHeader::ExtraFlags`（字段）

```cpp
UInt8 ExtraFlags
```

XFL：压缩等级提示。

#### `GZipHeader::OperatingSystem`（字段）

```cpp
UInt8 OperatingSystem = 255
```

OS：生成平台编号（0 = FAT，3 = Unix，255 = 未知）。

#### `GZipHeader::FileName`（字段）

```cpp
String FileName
```

FNAME 字段内容（不含结尾的 0）；未提供时为空串。

#### `GZipHeader::Comment`（字段）

```cpp
String Comment
```

FCOMMENT 字段内容（不含结尾的 0）；未提供时为空串。

#### `GZipHeader::HasExtra`（字段）

```cpp
bool HasExtra = false
```

是否存在 FEXTRA 字段（本实现跳过其内容，只记录有无）。

#### `GZipHeader::HasHeaderCrc`（字段）

```cpp
bool HasHeaderCrc = false
```

是否存在 FHCRC 字段。

#### `GZip`（类型）

```cpp
class GZip final {
```

gzip 容器的压缩与解压。

- 说明：全部为静态函数，不持有状态。压缩产物包含 10 字节固定头（无文件名/注释时）、 DEFLATE 数据、8 字节尾部；解压端支持 FEXTRA/FNAME/FCOMMENT/FHCRC 与多成员。
#### `GZip::GZip`（方法）

```cpp
GZip()
```

禁用实例化。

#### `GZip::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, DeflateLevel level, String& error)
```

压缩为单成员 gzip 流（无文件名、无注释）。

- 参数 `input`：输入数据； 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `level`：DEFLATE 压缩等级，同时决定 XFL 提示位。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
#### `GZip::Compress`（方法）

```cpp
static bool Compress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, String& error)
```

压缩为单成员 gzip 流，使用默认压缩等级。

- 参数 `input`：输入数据。
- 参数 `size`：字节数。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
#### `GZip::AppendMemberHeader`（方法）

```cpp
static void AppendMemberHeader(Collections::List<UInt8>& out, const char* fileName, const char* comment, UInt32 modifiedTime, DeflateLevel level)
```

追加一个 gzip 成员头（不含 DEFLATE 数据与尾部）。

- 参数 `out`：输出容器，内容被追加。
- 参数 `fileName`：FNAME 内容，nullptr 或空串表示不写。
- 参数 `comment`：FCOMMENT 内容，nullptr 或空串表示不写。
- 参数 `modifiedTime`：MTIME 时间戳，0 表示未提供。
- 参数 `level`：压缩等级，决定 XFL 提示位。
- 说明：单独暴露是为了让流式编码器（`GZipEncoder`）复用同一套头部规则： 两处各写一份的话，FLG 位与 XFL 的取值迟早会分叉，产物在 gunzip 里表现 出"同一份库的两个入口不一致"的怪现象。
#### `GZip::CompressNamed`（方法）

```cpp
static bool CompressNamed(const UInt8* input, SizeType size, const char* fileName, const char* comment, UInt32 modifiedTime, Collections::List<UInt8>& out, DeflateLevel level, String& error)
```

压缩为带文件名/注释/时间戳的 gzip 流。

- 参数 `input`：输入数据。
- 参数 `size`：字节数。
- 参数 `fileName`：FNAME 内容，nullptr 表示不写该字段。按字节原样写入， 不做编码转换——RFC 1952 规定它是 ISO 8859-1，但实际工具普遍直接写 UTF-8。
- 参数 `comment`：FCOMMENT 内容，nullptr 表示不写。
- 参数 `modifiedTime`：MTIME 时间戳，0 表示"未提供"。
- 参数 `out`：输出容器；成功时被覆写。
- 参数 `level`：DEFLATE 压缩等级。
- 参数 `error`：失败原因；成功时被清空。
- 返回：压缩成功返回 true。
- 说明：不写 FHCRC：它只是"头部被传输损坏"的弱校验，而整段数据的 CRC32 已经 在尾部覆盖了实际内容；写上它会让绝大多数工具链的字节级产物与 zlib 不同， 降低可比性。
#### `GZip::Decompress`（方法）

```cpp
static bool Decompress(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

解压 gzip 流（支持多成员拼接）并逐成员校验 CRC32 与 ISIZE。

- 参数 `input`：gzip 流起点。
- 参数 `size`：字节数，至少 18（10 字节头 + 8 字节尾）。
- 参数 `out`：输出容器；成功时为所有成员解压结果的拼接。
- 参数 `maxOutputBytes`：允许的最大输出字节数（所有成员合计）， 0 表示不限。
- 参数 `error`：失败原因；成功时被清空。
- 返回：每个成员都通过校验时返回 true。
- 说明：校验失败时输出被清空：CRC 不匹配意味着数据在传输中损坏，"能解出来"并不 代表"内容可信"。 多成员之间不允许出现任何非 gzip 字节；遇到尾部垃圾会明确报错，而不是像 某些实现那样静默忽略——静默忽略会让"文件被拼接坏"表现为"数据莫名少了 一段"。
#### `GZip::ReadHeader`（方法）

```cpp
static bool ReadHeader(const UInt8* data, SizeType size, GZipHeader& header, SizeType& payloadOffset, String& error)
```

解析一个成员头部，并给出 DEFLATE 数据相对流起点的偏移。

- 参数 `data`：成员起点（必须以 1F 8B 开头）。
- 参数 `size`：可用字节数。
- 参数 `header`：输出头部字段。
- 参数 `payloadOffset`：输出 DEFLATE 数据相对 的字节偏移。
- 参数 `error`：失败原因；成功时被清空。
- 返回：头部完整且合法时返回 true。
- 说明：只有 FEXTRA/FNAME/FCOMMENT/FHCRC 四个变长字段需要跳读，其余都是定长。 所有长度都先与剩余字节数比较再使用，绝不按声明长度分配内存——一个 4 字节 的 XLEN 声明 65535 而实际只剩 3 字节的输入，必须在这里被拒绝。 存在 FHCRC 时顺手校验：规范说它是头部 CRC32 的低 16 位，算上从 1F 到 FHCRC 之前的所有字节。
#### `GZip::HeaderSizeBytes`（方法）

```cpp
static constexpr SizeType HeaderSizeBytes() noexcept
```

固定 gzip 头部的字节数。

- 返回：RFC 1952 固定头部长度 10。
#### `GZip::LooksLikeGzip`（方法）

```cpp
static bool LooksLikeGzip(const UInt8* data, SizeType size) noexcept
```

判断一段数据是否以 gzip 魔数开头。

- 参数 `data`：数据起点。
- 参数 `size`：字节数。
- 返回：至少 2 字节且前两字节为 1F 8B 时返回 true。
- 说明：只做魔数嗅探，不检查 CM 字段：调用方通常用它决定"要不要走 gzip 解压"， 更严格的判别交给 `ReadHeader`。魔数只有 2 字节，误判概率约 1/65536， 因此嗅探为真之后仍然必须能容忍 `ReadHeader` 失败。
#### `GZipEncoder`（类型）

```cpp
class GZipEncoder final {
```

流式 gzip 压缩器：分片写入、内存有界、自动累计 CRC-32 与 ISIZE。

- 说明：内部由 `ASL::Compression::DeflateEncoder` 负责 DEFLATE 体，本类只做三件事： 首次写入时补上成员头、把每个数据分片累进 CRC-32、收尾时写出尾部两个字段。 头部在第一次 `Write`/`Flush`/`Finish` 时才写出，因此可以在 构造之后、真正开始写之前决定是否带文件名——顺序错了也不会写出半截头部。 不支持多成员拼接：一个对象对应一个成员，需要多成员就多次构造。
#### `GZipEncoder::GZipEncoder`（方法）

```cpp
explicit GZipEncoder(DeflateLevel level = DeflateLevel::Default, const char* fileName = nullptr, const char* comment = nullptr, UInt32 modifiedTime = 0, SizeType blockSize = DeflateEncoder::DefaultBlockSize) : deflate_(level, blockSize) , level_(level) , crc_(0) , total_(0) , headerWritten_(false...
```

构造流式 gzip 编码器。

- 参数 `level`：DEFLATE 压缩等级。
- 参数 `fileName`：FNAME 内容，可为 nullptr。
- 参数 `comment`：FCOMMENT 内容，可为 nullptr。
- 参数 `modifiedTime`：MTIME 时间戳，0 表示未提供。
- 参数 `blockSize`：DEFLATE 块大小，默认 64 KiB。
#### `GZipEncoder::Write`（方法）

```cpp
bool Write(const UInt8* data, SizeType size, Collections::List<UInt8>& out, String& error)
```

写入一段原始数据，必要时先补上成员头。

- 参数 `data`：原始数据。
- 参数 `size`：字节数。
- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：CRC 只对**被接受**的字节累计：编码器要么整段接受、要么在写之前就失败， 因此不会出现"CRC 算进去了但数据没进流"的错位。
#### `GZipEncoder::Flush`（方法）

```cpp
bool Flush(Collections::List<UInt8>& out, String& error)
```

把当前缓冲压成一个非最终块并写出。

- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
#### `GZipEncoder::Finish`（方法）

```cpp
bool Finish(Collections::List<UInt8>& out, String& error)
```

结束成员：写最终块与 CRC-32/ISIZE 尾部。

- 参数 `out`：输出容器，内容被追加。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：幂等。即使从未写入任何数据，也会产出一个完整的空成员（10 字节头 + 空块 + 8 字节尾），这样的文件在 gunzip 里是合法的空文件。
#### `GZipEncoder::TotalInput`（方法）

```cpp
UInt64 TotalInput() const noexcept
```

累计写入的原始字节数。

- 返回：已提交给编码器的总量（对 2^32 取模前的完整值）。
#### `GZipEncoder::IsFinished`（方法）

```cpp
bool IsFinished() const noexcept
```

是否已写出尾部。

- 返回：结束之后返回 true。
## ASL/Compression/GZipStreamDecoder.h

#### `GZipStreamDecoder`（类型）

```cpp
class GZipStreamDecoder final {
```

RFC 1952 gzip 解压器：增量接收输入并回调已解出的数据。

- 说明：当前成员头部与尚未完成的 DEFLATE 块会缓冲；块间保留 32 KiB 回溯窗口，CRC/ISIZE 以常量状态累计。已消费字节在成员进度确认后立即丢弃，因此状态内存与整个 gzip 流长度无关；压缩输入暂存上界为一个未完成 DEFLATE 块 + 最近一次输入切片。 回调在 DEFLATE 块完成时执行，早于尾部 CRC/ISIZE 验证，接收方须将数据视为暂定； 回调指针只在本次回调期间有效，需要保留数据时应自行复制。 直到 IsComplete() 返回 true。回调收到一个非空块而非输入切片；块被拆开或合并 与输入 Write 的切分方式无关。回调返回 false 会立即进入失败状态。
#### `GZipStreamDecoder::GZipStreamDecoder`（方法）

```cpp
explicit GZipStreamDecoder(SizeType maxOutputBytes = 0, bool enforceOutputLimit = false) noexcept : maxOutputBytes_(maxOutputBytes) , enforceOutputLimit_(enforceOutputLimit || maxOutputBytes != 0) , totalOutput_(0) , memberOutput_(0) , memberCrc_(0) , phase_(Phase::Header) , sawMember_(false) , c...
```

构造增量 gzip 解压器。

- 参数 `maxOutputBytes`：所有成员合计的最大输出量；0 默认表示不限。
- 参数 `enforceOutputLimit`：true 时启用硬上限，令 0 只允许空输出。
#### `GZipStreamDecoder::Write`（方法）

```cpp
bool Write(const UInt8* data, SizeType size, const std::function<bool(const UInt8*, SizeType)>& onData, String& error)
```

输入更多压缩字节，并在 DEFLATE 块完成时回调输出。

- 参数 `data`：输入切片；size 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 参数 `onData`：接收已解出的非空块；返回 false 中止并使解码器失败。
- 参数 `error`：失败原因；成功时清空。
- 返回：输入仍可能构成合法 gzip 时返回 true（包括尚需更多数据）。
- 说明：回调数据在成员尾部校验前发出。发生校验失败时此前回调无法撤回。
#### `GZipStreamDecoder::Finish`（方法）

```cpp
bool Finish(const std::function<bool(const UInt8*, SizeType)>& onData, String& error)
```

声明输入结束；缺失的 DEFLATE 字节、成员尾部或新成员头都会失败。

- 参数 `onData`：接收最后完成的 DEFLATE 块。
- 参数 `error`：失败原因。
- 返回：至少有一个 gzip 成员且所有成员校验通过时返回 true。
#### `GZipStreamDecoder::IsComplete`（方法）

```cpp
bool IsComplete() const noexcept
```

是否已结束并校验完所有成员。

- 返回：只有调用 Finish 成功后为 true。
#### `GZipStreamDecoder::TotalOutput`（方法）

```cpp
UInt64 TotalOutput() const noexcept
```

截至当前已回调的解压字节数。

- 返回：所有成员的输出总量。
#### `GZipStreamDecoder::BufferedInput`（方法）

```cpp
SizeType BufferedInput() const noexcept
```

当前保留的未解析输入字节数。

- 返回：输入缓冲长度，不包含已经处理的成员数据。
## ASL/Compression/HuffmanCoding.h

#### `HuffmanBuilder`（类型）

```cpp
class HuffmanBuilder final {
```

由符号频率构造长度受限的 Huffman 码长表，并分配规范码。

- 说明：全静态、无状态。0 频符号不参与构造（码长为 0，表示该符号不在码表中）， 这与 DEFLATE 的 "length 0 = 未使用" 约定一致。
#### `HuffmanBuilder::MaxAlphabet`（字段）

```cpp
static constexpr UInt32 MaxAlphabet = 512
```

本实现允许的最大字母表大小。

- 说明：上限存在的意义是让内部临时数组可以放在栈上而不必每次构造都申请堆内存： 288（DEFLATE 字面量表）、32（距离表）、19（码长表）、256（字节表）都在 范围内，而 512 已经覆盖到"按 16 位符号切分"的 BWT 后端用量。
#### `HuffmanBuilder::HuffmanBuilder`（方法）

```cpp
HuffmanBuilder()
```

禁用实例化。

#### `HuffmanBuilder::BuildLengths`（方法）

```cpp
static bool BuildLengths(const UInt32* frequencies, UInt32 symbolCount, UInt32 maxBits, UInt8* lengths) noexcept
```

由频率表构造长度不超过 的码长表。

- 参数 `frequencies`：每个符号的出现次数；0 表示该符号不使用。
- 参数 `symbolCount`：符号个数，1 ~ `MaxAlphabet`。
- 参数 `maxBits`：允许的最大码长，通常 15（DEFLATE 主表）或 7（码长表）。
- 参数 `lengths`：输出码长表，长度至少 ； 不使用的位置写 0。
- 返回：构造成功返回 true；参数非法、没有任何非零频率、或 小于 `ceil(log2(符号数))` 时返回 false。
- 说明：流程分三步： 1. 用双队列法（Leaves 队列 + 内部结点队列，二者都按权重非降序）建最优树， 复杂度 O(n log n) 来自排序，合并本身是线性的； 2. 自根向下计算深度，超过 的结点钳到上限并计入 溢出数，再按 zlib 的"把一个叶子下沉、把两个溢出项提为兄弟"修正码长直方图； 3. 按频率升序把码长从长到短分配给符号（低频拿长码），最后校验 Kraft 和。 第 3 步的校验不是形式主义：历史实现里出现过"修正后总长少一个单位"的 静默损坏，产物在自家解码器上能过（因为解码器不检查完备性），交给 zlib 才报 "invalid code lengths"。校验失败时退回"频率平滑"（给所有非零频率 加同一个常数后重建），这条路必然收敛到接近均匀的树，深度不超过 `ceil(log2(符号数)) + 1`，因此不会再次超限。
#### `HuffmanBuilder::AssignCanonicalCodes`（方法）

```cpp
static bool AssignCanonicalCodes(const UInt8* lengths, UInt32 symbolCount, UInt16* codes) noexcept
```

按码长表分配规范码（MSB-first，与 RFC 1951 §3.2.2 一致）。

- 参数 `lengths`：码长表，0 表示该符号不使用。
- 参数 `symbolCount`：符号个数。
- 参数 `codes`：输出规范码，长度至少 ； 不使用的符号写 0。
- 返回：码长的 Kraft 和不超过 1（即可以无歧义分配）时返回 true。
- 说明：分配规则是"同码长按符号序号递增、码长每加一整体左移一位"，与解码端的 规范解码完全对应。返回的码字是 MSB-first 形式，写进 LSB-first 位流之前 必须做位序翻转（Deflate 的 BitWriter::WriteHuffmanCode 负责这一步）。 这里不校验完备性：不完整的码表仍然可以分配出无歧义的码字，只是会有 一些位模式永远不出现，是否接受由调用方决定。
#### `HuffmanBuilder::IsComplete`（方法）

```cpp
static bool IsComplete(const UInt8* lengths, UInt32 symbolCount, UInt32 maxBits) noexcept
```

判断码长表是否恰好用满码空间（Kraft 和等于 1）。

- 参数 `lengths`：码长表。
- 参数 `symbolCount`：符号个数。
- 参数 `maxBits`：码长上限，用于把 Kraft 和换算成整数。
- 返回：完备（或"单个 1 位码"这一 DEFLATE 特例）时返回 true。
- 说明：用整数比较而不是浮点累加 2^-len：浮点在 15 层时仍然精确，但一旦有人把 上限改成 30 层以上就会因为舍入把"差一个单位"判成相等。这里统一左移到 位，全程整数，不会出现这种误判。
#### `HuffmanBuilder::BitCost`（方法）

```cpp
static UInt64 BitCost(const UInt8* lengths, const UInt32* frequencies, UInt32 symbolCount) noexcept
```

计算码长表在给定频率下的总位数（不含任何头部开销）。

- 参数 `lengths`：码长表。
- 参数 `frequencies`：每个符号的出现次数。
- 参数 `symbolCount`：符号个数。
- 返回：加权位数；某个非零频率的符号码长为 0 时返回 0（表示码表不匹配）。
- 说明：用于"动态表 vs 固定表 vs 直接存储"的代价比较。返回值是 UInt64：输入 上亿字节时加权位数会超过 2^32，用 32 位会在比较时回绕成"动态表更划算"。
#### `CodeLengthRun`（类型）

```cpp
struct CodeLengthRun final {
```

码长游程编码的一个单元：符号 + 可选的附加位。

- 说明：与 DEFLATE §3.2.7 的三元组一一对应，但去掉了"符号"必须是 0~18 的隐含约束， 由 `CodeLengthCodec` 负责保证。字段用最窄的宽度，一个单元 4 字节， 一个 286 符号的码长表最坏情况约 286 个单元，可以放心放在栈上。
#### `CodeLengthRun::Symbol`（字段）

```cpp
UInt8 Symbol
```

码长符号：0~15 表示码长本身，16/17/18 表示游程。

#### `CodeLengthRun::ExtraBits`（字段）

```cpp
UInt8 ExtraBits
```

紧跟其后的附加位数（0/2/3/7）。

#### `CodeLengthRun::ExtraValue`（字段）

```cpp
UInt16 ExtraValue
```

附加位的值，按 LSB-first 写入位流。

#### `CodeLengthCodec`（类型）

```cpp
class CodeLengthCodec final {
```

把码长表压成 0~18 的符号序列（含 16/17/18 三种游程）。

- 说明：只有一条规则需要小心：符号 16 表示"重复**上一个**码长 3~6 次"，因此它 不能作为序列的第一个符号出现。编码端遇到开头就是长串相同值时，必须先原样 写出第一个值再开游程；解码端遇到孤立的 16 必须报错而不是猜一个默认值。
#### `CodeLengthCodec::SymbolCount`（字段）

```cpp
static constexpr UInt32 SymbolCount = 19
```

码长字母表的符号个数（0~18）。

#### `CodeLengthCodec::CodeLengthCodec`（方法）

```cpp
CodeLengthCodec()
```

禁用实例化。

#### `CodeLengthCodec::Encode`（方法）

```cpp
static void Encode(const UInt8* lengths, UInt32 count, Collections::List<CodeLengthRun>& out)
```

把码长表编码为游程序列。

- 参数 `lengths`：码长表；每项 0~15。
- 参数 `count`：码长个数，0 时输出为空。
- 参数 `out`：输出容器；内容被追加（不清空），便于把字面量表与距离表 拼进同一个码长流。
- 说明：游程阈值刻意与 RFC 对齐：零游程 3~10 用 17、11~138 用 18，非零游程 3~6 用 16。把阈值调得更激进（例如 2 也用游程）会让码长表的位数变多， 因为游程符号自身还要占 1~7 位。
#### `CodeLengthCodec::Decode`（方法）

```cpp
static bool Decode(const CodeLengthRun* runs, SizeType runCount, UInt8* lengths, UInt32 count) noexcept
```

把游程序列还原成码长表（`Encode` 的逆运算）。

- 参数 `runs`：游程序列。
- 参数 `runCount`：单元个数。
- 参数 `lengths`：输出码长表，长度至少 。
- 参数 `count`：期望还原出的码长个数。
- 返回：序列自洽且恰好填满 项时返回 true。
- 说明：三种失败都会被拒绝：16 出现在首位、展开后超出 、 展开后不足 。全部返回 false 而不是"尽力而为"， 因为截断的码长表会让后续的规范码分配整体错位，错误会跑到很远的地方才炸。
#### `CodeLengthCodec::Frequencies`（方法）

```cpp
static void Frequencies(const CodeLengthRun* runs, SizeType runCount, UInt32 (&frequencies)[SymbolCount]) noexcept
```

统计游程序列里每个码长符号出现的次数（用于构造码长码表）。

- 参数 `runs`：游程序列。
- 参数 `runCount`：单元个数。
- 参数 `frequencies`：输出数组，长度必须是 `SymbolCount`； 进入前会被清零。
- 说明：只统计符号本身，不统计附加位：附加位是定长写入的，不参与 Huffman 编码， 它们的位数在代价模型里单独按 `ExtraBits` 累加。
#### `CodeLengthCodec::ExtraBitCount`（方法）

```cpp
static UInt64 ExtraBitCount(const CodeLengthRun* runs, SizeType runCount) noexcept
```

游程序列的附加位总数（这些位不经过 Huffman 编码）。

- 参数 `runs`：游程序列。
- 参数 `runCount`：单元个数。
- 返回：位数之和。
## ASL/Compression/IntegerCodecs.h

#### `BitWriter`（类型）

```cpp
class BitWriter final {
```

MSB 优先的位写入器：64 位累加缓冲，批量写位。

- 说明：原实现每写一位就做一次 `bitPosition % 8`、一次 `push_back` 边界检查、一次 `back()` 访问。编码一个 32 位整数要写几十位， 批量场景下这些常数开销会盖过编码本身。这里改为先在 64 位缓冲里 拼接，攒满 8 位才落一个字节。
#### `BitWriter::BitWriter`（方法）

```cpp
explicit BitWriter(std::vector<UInt8>& output) noexcept : output_(output)
```

绑定输出字节流。

#### `BitWriter::WriteBits`（方法）

```cpp
void WriteBits(UInt64 value, SizeType count) noexcept
```

写 value 的低 count 位（MSB 优先）。

- 参数 `value`：值。
- 参数 `count`：位数，0..64。
#### `BitWriter::WriteOnes`（方法）

```cpp
void WriteOnes(SizeType count) noexcept
```

写 count 个 1 位。

#### `BitWriter::Flush`（方法）

```cpp
void Flush() noexcept
```

把不足一字节的尾部左对齐补齐。

#### `BitWriter::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

已写位数（不含补齐）。

#### `BitReader`（类型）

```cpp
class BitReader final {
```

MSB 优先的位读取器（字节级批量取位）。

#### `BitReader::BitReader`（方法）

```cpp
BitReader(const UInt8* data, SizeType size) noexcept : data_(data), size_(size)
```

绑定数据。

#### `BitReader::ReadBits`（方法）

```cpp
bool ReadBits(SizeType count, UInt64& value) noexcept
```

读 count 位到 value（高位在前）；越界返回 false。

#### `BitReader::ReadBit`（方法）

```cpp
bool ReadBit(bool& bit) noexcept
```

读一位；越界返回 false。

#### `BitReader::Position`（方法）

```cpp
SizeType Position() const noexcept
```

当前位位置。

#### `DeltaEncoding`（类型）

```cpp
class DeltaEncoding final {
```

一阶差分编解码器。

- 说明：时序数据（传感器读数、时间戳、单调递增 ID）相邻值接近，差分后数值范围 大幅缩小，再交给 Gamma / Varint 编码能省很多空间。
#### `DeltaEncoding::DeltaEncoding`（方法）

```cpp
DeltaEncoding()
```

构造 `DeltaEncoding`：按参数初始化实例。

#### `DeltaEncoding::Encode`（方法）

```cpp
static std::vector<Int64> Encode(const std::vector<Int64>& values)
```

差分编码（首元素原样保留）。

#### `DeltaEncoding::Decode`（方法）

```cpp
static std::vector<Int64> Decode(const std::vector<Int64>& deltas)
```

差分解码（前缀和）。

#### `RleEncoding`（类型）

```cpp
class RleEncoding final {
```

游程编码（RLE）：(count, byte) 对表示连续重复字节。

#### `RleEncoding::MaximumRun`（字段）

```cpp
static constexpr SizeType MaximumRun = 255
```

单段最大长度（count 用一个字节表示）。

#### `RleEncoding::RleEncoding`（方法）

```cpp
RleEncoding()
```

构造 `RleEncoding`：按参数初始化实例。

#### `RleEncoding::Encode`（方法）

```cpp
static std::vector<UInt8> Encode(const std::vector<UInt8>& data)
```

编码。

#### `RleEncoding::Decode`（方法）

```cpp
static std::vector<UInt8> Decode(const std::vector<UInt8>& pairs)
```

解码。

- 说明：原实现逐字节 push_back。改为先算总长、resize 一次、每段用 memset 填充——游程本身就是同一字节的重复，memset 比循环快数倍。
#### `GammaCoding`（类型）

```cpp
class GammaCoding final {
```

Elias gamma 位流编解码器。

- 说明：v 的码长 = 2·floor(log2 v)+1，码字是 b 个 0、一个 1、再 b 位尾数。 合并后编码改成一次 `WriteBits(value | (1<<b), 2b+1)`： 因为 value 的最高位恒为 1，与分隔符 1 天然重合。
#### `GammaCoding::GammaCoding`（方法）

```cpp
GammaCoding()
```

构造 `GammaCoding`：按参数初始化实例。

#### `GammaCoding::Encode`（方法）

```cpp
static std::vector<UInt8> Encode(UInt64 value)
```

编码一个正整数（0 返回空流）。

#### `GammaCoding::BitLength`（方法）

```cpp
static SizeType BitLength(UInt64 value) noexcept
```

编码位数（不含字节填充）。

#### `GammaCoding::EncodeAll`（方法）

```cpp
static SizeType EncodeAll(const std::vector<UInt64>& values, std::vector<UInt8>& output, SizeType* bitCount = nullptr)
```

批量编码：多个正整数写进同一条位流（无逐值字节对齐）。

- 返回：写入的位数（不含末尾补齐）。
- 说明：单值 `Encode` 每次都会 Flush 到字节边界，批量场景下既有填充浪费， 又要为每个值构造一个 vector。本重载共享一条位流，只在末尾补齐。
#### `GammaCoding::DecodeAll`（方法）

```cpp
static bool DecodeAll(const UInt8* data, SizeType size, SizeType count, std::vector<UInt64>& values, SizeType* bitsConsumed = nullptr) noexcept
```

批量解码 count 个正整数。

#### `GammaCoding::DecodeAll`（方法）

```cpp
static bool DecodeAll(const std::vector<UInt8>& bytes, SizeType count, std::vector<UInt64>& values, SizeType* bitsConsumed = nullptr) noexcept
```

批量解码（vector 版本）。

#### `GammaCoding::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& stream, SizeType& position, UInt64& output) noexcept
```

从位流解码（position 为位位置，跨调用保持）。

#### `GolombRice`（类型）

```cpp
class GolombRice final {
```

Golomb–Rice 编解码器（一元商 + k 位余数）。

#### `GolombRice::MaximumUnary`（字段）

```cpp
static constexpr SizeType MaximumUnary = 1u << 24
```

一元前缀允许的最大长度。

#### `GolombRice::GolombRice`（方法）

```cpp
GolombRice()
```

构造 `GolombRice`：按参数初始化实例。

#### `GolombRice::ZigZagEncode`（方法）

```cpp
static UInt64 ZigZagEncode(Int64 value) noexcept
```

有符号 zigzag 映射。

#### `GolombRice::ZigZagDecode`（方法）

```cpp
static Int64 ZigZagDecode(UInt64 value) noexcept
```

zigzag 逆映射。

#### `GolombRice::BitLength`（方法）

```cpp
static SizeType BitLength(UInt64 value, UInt8 k) noexcept
```

单个值的码长。

#### `GolombRice::Encode`（方法）

```cpp
static bool Encode(const std::vector<UInt64>& values, UInt8 k, std::vector<UInt8>& output, SizeType* bitCount = nullptr)
```

编码；k 非法或一元前缀过长返回 false。

- 说明：余数连同分隔 0 一次写入：`WriteBits(remainder, k+1)` 因为 remainder < 2^k，最高位天然是 0，正好充当分隔符。
#### `GolombRice::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, SizeType count, UInt8 k, std::vector<UInt64>& values, SizeType* bitsConsumed = nullptr) noexcept
```

解码 count 个值；数据不足或溢出返回 false。

#### `GolombRice::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& bytes, SizeType count, UInt8 k, std::vector<UInt64>& values, SizeType* bitsConsumed = nullptr) noexcept
```

vector 版本解码。

#### `GolombRice::Encode`（方法）

```cpp
static String Encode(const UInt32* values, SizeType count, UInt32 k)
```

把无符号整数序列按参数 k 编码为字节串。

- 参数 `values`：非负整数数组。
- 参数 `count`：元素个数。
- 参数 `k`：余数位宽，范围 0..31（越界截断到 [0,31]）。
- 返回：位打包后的字节串；空序列返回空串。
#### `GolombRice::Decode`（方法）

```cpp
static bool Decode(StringView stream, SizeType count, UInt32 k, Collections::List<UInt32>& output)
```

从位流解码指定个数的 Rice 编码值。

- 参数 `stream`：Encode 产生的字节串。
- 参数 `count`：要解码的元素个数。
- 参数 `k`：编码时使用的余数位宽（截断到 [0,31]）。
- 参数 `output`：成功时覆盖写入结果；失败保持不变。
- 返回：完整解码 count 个值且无溢出返回 true；截断/溢出返回 false。
#### `GolombRice::EstimateK`（方法）

```cpp
static UInt32 EstimateK(const UInt32* values, SizeType count) noexcept
```

按均值估计一个启发式 Rice 参数 k（floor(log2(mean))）。

- 参数 `values`：非负整数数组。
- 参数 `count`：元素个数。
- 返回：0..31 的参数；空或均值 < 2 返回 0。
#### `EliasFano`（类型）

```cpp
class EliasFano final {
```

Elias-Fano 编码的单调递增序列。

- 说明：每个数拆成高位 h_i = v_i >> l 与低位 v_i & (2^l−1)。高位用差分 一元串（第 i 个 1 之前有 h_i 个 0），低位定长 l 位。 原实现把高位串存进 `vector<UInt8>`，每个字节只放 1 位—— 空间是理论值的 8 倍，解码也要逐字节遍历。这里改为真正的位压缩 （`vector<UInt64>`），并提供每 64 元素一个锚点，使 `At()` 从「每次全量解码」变成 O(1) 位扫描。
#### `EliasFano::EliasFano`（方法）

```cpp
explicit EliasFano(const UInt64* values, SizeType count)
```

从严格递增序列构造。

#### `EliasFano::BitLength`（方法）

```cpp
UInt64 BitLength() const noexcept
```

理论编码位数。

#### `EliasFano::Count`（方法）

```cpp
SizeType Count() const noexcept
```

元素数。

#### `EliasFano::LowBits`（方法）

```cpp
UInt32 LowBits() const noexcept
```

低位位数。

#### `EliasFano::StorageBytes`（方法）

```cpp
SizeType StorageBytes() const noexcept
```

实际占用字节数（高位字 + 低位字）。

#### `EliasFano::Decode`（方法）

```cpp
std::vector<UInt64> Decode() const
```

解码出完整序列。

#### `EliasFano::At`（方法）

```cpp
UInt64 At(SizeType index) const noexcept
```

取第 index 个元素（锚点 + 位扫描，O(1) 摊销）。

#### `Simple8b`（类型）

```cpp
class Simple8b final {
```

Simple-8b：把 60 位以内的整数序列压进 64 位字。

#### `Simple8b::SelectorCount`（字段）

```cpp
static constexpr UInt32 SelectorCount = 14
```

有效 selector 数量（0..13）。

#### `Simple8b::Simple8b`（方法）

```cpp
Simple8b()
```

构造 `Simple8b`：按参数初始化实例。

#### `Simple8b::SlotCount`（方法）

```cpp
static constexpr UInt32 SlotCount(UInt32 selector) noexcept
```

selector 对应的槽位数。

#### `Simple8b::BitWidth`（方法）

```cpp
static constexpr UInt32 BitWidth(UInt32 selector) noexcept
```

selector 对应的每槽位宽。

#### `Simple8b::Encode`（方法）

```cpp
static bool Encode(const std::vector<UInt64>& values, std::vector<UInt64>& words)
```

把一个整数序列编码为 64 位字。

#### `Simple8b::Decode`（方法）

```cpp
static bool Decode(const UInt64* words, SizeType wordCount, SizeType valueCount, std::vector<UInt64>& values)
```

解码指定数量的值。

#### `Simple8b::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt64>& words, SizeType valueCount, std::vector<UInt64>& values)
```

解码指定数量的值（vector 版本）。

#### `StreamVByte`（类型）

```cpp
class StreamVByte final {
```

Stream VByte：按 4 个整数一组的分组变长整数编码。

#### `StreamVByte::StreamVByte`（方法）

```cpp
StreamVByte()
```

构造 `StreamVByte`：按参数初始化实例。

#### `StreamVByte::BytesFor`（方法）

```cpp
static SizeType BytesFor(UInt32 value) noexcept
```

单个整数占用的字节数（1..4）。

#### `StreamVByte::EncodedSize`（方法）

```cpp
static SizeType EncodedSize( const std::vector<UInt32>& values) noexcept
```

编码后的总字节数。

#### `StreamVByte::Encode`（方法）

```cpp
static std::vector<UInt8> Encode( const std::vector<UInt32>& values)
```

编码（控制字节区 + 数据区）。

#### `StreamVByte::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, SizeType count, std::vector<UInt32>& values) noexcept
```

解码 count 个元素；数据不足或控制位与数据不符返回 false。

#### `StreamVByte::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& bytes, SizeType count, std::vector<UInt32>& values) noexcept
```

vector 版本。

## ASL/Compression/Lz4Block.h

#### `Lz4Block`（类型）

```cpp
class Lz4Block final {
```

LZ4 块编解码器。

#### `Lz4Block::Lz4Block`（方法）

```cpp
Lz4Block()
```

构造 `Lz4Block`：按参数初始化实例。

#### `Lz4Block::Compress`（方法）

```cpp
static std::vector<UInt8> Compress(const UInt8* data, SizeType size)
```

压缩一个块。

- 参数 `data`：输入字节。
- 参数 `size`：字节数。
- 返回：LZ4 块；空输入返回空。
#### `Lz4Block::Decompress`（方法）

```cpp
static bool Decompress(const UInt8* data, SizeType size, SizeType originalSize, std::vector<UInt8>& output)
```

解压一个块。

- 参数 `data`：LZ4 块。
- 参数 `size`：块字节数。
- 参数 `originalSize`：原始字节数。
- 参数 `output`：输出（会清空并调整内容）。
- 返回：成功返回 true。
## ASL/Compression/Lzf.h

#### `LzfDecodeStatus`（类型）

```cpp
enum class LzfDecodeStatus : UInt8 {
```

LZF 解压状态。

#### `Ok`（枚举值）

```cpp
Ok = 0
```

成功。

#### `Malformed`（枚举值）

```cpp
Malformed = 1
```

数据损坏（截断/距离越界）。

#### `Capacity`（枚举值）

```cpp
Capacity = 2
```

输出缓冲区不足（仅 DecompressInto 会返回）。

#### `Lzf`（类型）

```cpp
class Lzf final {
```

LZF 块压缩器。

#### `Lzf::MaxOffset`（字段）

```cpp
static constexpr SizeType MaxOffset = 8192
```

窗口大小（最大回引用距离）。

#### `Lzf::MaxMatch`（字段）

```cpp
static constexpr SizeType MaxMatch = 264
```

单次匹配最大长度。

#### `Lzf::MinMatch`（字段）

```cpp
static constexpr SizeType MinMatch = 3
```

最小可编码匹配长度。

#### `Lzf::HashSize`（字段）

```cpp
static constexpr SizeType HashSize = 1u << 16
```

哈希表槽位数量。

#### `Lzf::Compress`（方法）

```cpp
static bool Compress(const void* data, SizeType length, Collections::List<Byte>& output)
```

压缩数据。

- 参数 `data`：输入指针（可为空，长度须为 0）。
- 参数 `length`：输入字节数。
- 参数 `output`：输出缓冲（会先清空）。
- 返回：成功返回 true。
#### `Lzf::Decompress`（方法）

```cpp
static bool Decompress(const void* data, SizeType length, SizeType expectedLength, Collections::List<Byte>& output)
```

把 LZF 压缩数据解压到列表。

- 参数 `data`：压缩数据。
- 参数 `length`：压缩字节数。
- 参数 `expectedLength`：期望解压字节数。
- 参数 `output`：输出字节列表（先清空）。
- 返回：解压结果与期望长度一致且格式合法返回 true。
#### `Lzf::DecompressInto`（方法）

```cpp
static LzfDecodeStatus DecompressInto(const void* data, SizeType length, Byte* destination, SizeType capacity, SizeType& written)
```

解压到调用方缓冲区（零临时分配）。

- 参数 `data`：压缩数据。
- 参数 `length`：压缩数据字节数。
- 参数 `destination`：目标缓冲区。
- 参数 `capacity`：目标容量。
- 参数 `written`：输出：实际写入字节数。
- 返回：状态码。
#### `Lzf::Decode`（方法）

```cpp
static LzfDecodeStatus Decode(const Byte* source, SizeType length, Byte* destination, SizeType capacity, SizeType& written)
```

核心解码循环。

- 参数 `source`：压缩数据。
- 参数 `length`：压缩数据字节数。
- 参数 `destination`：目标缓冲区。
- 参数 `capacity`：目标容量。
- 参数 `written`：输出：写入字节数。
- 返回：状态码。
## ASL/Compression/Lzss.h

#### `LzssToken`（类型）

```cpp
struct LzssToken {
```

LZSS token。

#### `LzssToken::IsMatch`（字段）

```cpp
bool IsMatch = false
```

是否为匹配。

#### `LzssToken::Literal`（字段）

```cpp
UInt8 Literal
```

字面量值（IsMatch=false 时有效）。

#### `LzssToken::Distance`（字段）

```cpp
SizeType Distance
```

匹配距离（IsMatch=true 时有效）。

#### `LzssToken::Length`（字段）

```cpp
SizeType Length
```

匹配长度（IsMatch=true 时有效）。

#### `Lzss`（类型）

```cpp
class Lzss final {
```

LZSS 编解码器（模板化窗口与最短匹配）。

- 类型参数 `WindowSize`：滑动窗口字节数。
- 类型参数 `MinMatch`：触发匹配的最短长度。
#### `Lzss::Lzss`（方法）

```cpp
Lzss()
```

构造 `Lzss`：按参数初始化实例。

#### `Lzss::Compress`（方法）

```cpp
static std::vector<LzssToken> Compress(const UInt8* data, SizeType size)
```

压缩字节序列。

- 参数 `data`：输入。
- 参数 `size`：字节数。
- 返回：token 列表。
#### `Lzss::Decompress`（方法）

```cpp
static std::vector<UInt8> Decompress(const std::vector<LzssToken>& tokens)
```

解压 token 序列。

- 参数 `tokens`：token 列表。
- 返回：恢复的字节序列。
#### `Lzss::WindowSize`（字段）

```cpp
static constexpr SizeType WindowSize = 4096
```

滑动窗口最大回溯距离。

#### `Lzss::MinMatch`（字段）

```cpp
static constexpr SizeType MinMatch = 3
```

最短匹配长度。

#### `Lzss::MaxMatch`（字段）

```cpp
static constexpr SizeType MaxMatch = 18
```

最长匹配长度。

#### `Lzss::Compress`（方法）

```cpp
static String Compress(StringView input)
```

压缩字节串；空输入返回空串。

- 参数 `input`：原始字节。
- 返回：压缩令牌流。
#### `Lzss::DecompressInto`（方法）

```cpp
static bool DecompressInto(StringView input, String& output)
```

解压令牌流到目标字符串（失败时保持目标不变）。

- 参数 `input`：压缩令牌流。
- 参数 `output`：追加目标；损坏输入返回 false 且不追加任何字节。
- 返回：解压成功返回 true；截断、非法长度或偏移越界返回 false。
#### `Lzss::Decompress`（方法）

```cpp
static String Decompress(StringView input)
```

解压为独立字符串；失败返回空串。

- 参数 `input`：压缩令牌流。
- 返回：解压结果。
#### `Lzss::Hash3`（方法）

```cpp
static UInt32 Hash3(StringView data, SizeType pos) noexcept
```

计算三字节滚动哈希。

- 参数 `data`：输入数据。
- 参数 `pos`：起始下标。
- 返回：哈希桶下标。
#### `Lzss::FlushLiterals`（方法）

```cpp
static void FlushLiterals(StringView input, SizeType start, SizeType count, String& output)
```

把一段字面量按块写出到压缩流。

- 参数 `input`：输入数据。
- 参数 `start`：起始下标。
- 参数 `count`：字节数。
- 参数 `output`：输出流。
- 返回：无返回值。
## ASL/Compression/LzwCompression.h

#### `LzwCompression`（类型）

```cpp
class LzwCompression final {
```

LZW 编解码器。

#### `LzwCompression::LzwCompression`（方法）

```cpp
LzwCompression()
```

构造 `LzwCompression`：按参数初始化实例。

#### `LzwCompression::Encode`（方法）

```cpp
static std::vector<UInt32> Encode(const std::vector<UInt8>& data)
```

编码。

- 参数 `data`：字节序列。
- 返回：码序列。
#### `LzwCompression::Decode`（方法）

```cpp
static std::vector<UInt8> Decode(const std::vector<UInt32>& codes)
```

解码。

- 参数 `codes`：码序列。
- 返回：原始字节序列；非法流返回空。
## ASL/Compression/RangeCoder.h

#### `AdaptiveByteModel`（类型）

```cpp
class AdaptiveByteModel final {
```

自适应 order-0 频率模型。

#### `AdaptiveByteModel::AdaptiveByteModel`（方法）

```cpp
AdaptiveByteModel()
```

构造 `AdaptiveByteModel`：按参数初始化实例。

#### `AdaptiveByteModel::Reset`（方法）

```cpp
void Reset() noexcept
```

恢复为全部频率 1。

#### `AdaptiveByteModel::Total`（方法）

```cpp
UInt32 Total() const noexcept
```

总频率。

- 返回：当前所有符号频率之和。
#### `AdaptiveByteModel::Frequency`（方法）

```cpp
UInt32 Frequency(UInt32 symbol) const noexcept
```

单符号频率。

- 参数 `symbol`：符号。
- 返回：频率，恒 ≥1。
#### `AdaptiveByteModel::Prefix`（方法）

```cpp
UInt32 Prefix(UInt32 symbol) const noexcept
```

符号之前的累积频率。

- 参数 `symbol`：符号。
- 返回：sum(freq[0..symbol))。
#### `AdaptiveByteModel::Find`（方法）

```cpp
UInt32 Find(UInt32 value) const noexcept
```

由累积值反查符号。

- 参数 `value`：[0, Total()) 内的值。
- 返回：对应的符号。
#### `AdaptiveByteModel::Update`（方法）

```cpp
void Update(UInt32 symbol) noexcept
```

编码/解码一个符号后更新模型。

- 参数 `symbol`：刚处理的符号。
#### `RangeCoder`（类型）

```cpp
class RangeCoder final {
```

自适应算术编码器。

#### `RangeCoder::RangeCoder`（方法）

```cpp
RangeCoder()
```

构造 `RangeCoder`：按参数初始化实例。

#### `RangeCoder::Encode`（方法）

```cpp
static std::vector<UInt8> Encode(const UInt8* data, SizeType size)
```

编码一段字节。

- 参数 `data`：输入。
- 参数 `size`：字节数。
- 返回：算术编码码流；空输入返回空。
#### `RangeCoder::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, SizeType outputSize, std::vector<UInt8>& output)
```

解码。

- 参数 `data`：码流。
- 参数 `size`：码流字节数。
- 参数 `outputSize`：原始字节数。
- 参数 `output`：输出。
- 返回：成功返回 true（算术编码无法从码流判断截断）。
## ASL/Compression/RansCoder.h

#### `RansModel`（类型）

```cpp
struct RansModel final {
```

rANS 静态模型：归一化频率、累积起点与槽位表。

#### `RansModel::Total`（字段）

```cpp
UInt32 Total
```

总频率（固定 4096）。

#### `RansCoder`（类型）

```cpp
class RansCoder final {
```

静态 rANS 编解码器。

#### `RansCoder::ScaleBits`（字段）

```cpp
static constexpr UInt32 ScaleBits = 12
```

频率精度位数。

#### `RansCoder::TotalFrequency`（字段）

```cpp
static constexpr UInt32 TotalFrequency = 1u << ScaleBits
```

归一化总频率。

#### `RansCoder::StateLowerBound`（字段）

```cpp
static constexpr UInt32 StateLowerBound = 1u << 23
```

状态下界。

#### `RansCoder::RansCoder`（方法）

```cpp
RansCoder()
```

构造 `RansCoder`：按参数初始化实例。

#### `RansCoder::BuildModel`（方法）

```cpp
static bool BuildModel(const std::array<UInt32, 256>& counts, RansModel& model)
```

由符号计数构建模型。

- 参数 `counts`：256 个符号的计数。
- 参数 `model`：输出模型。
- 返回：至少一个非零计数返回 true。
#### `RansCoder::BuildModel`（方法）

```cpp
static bool BuildModel(const UInt8* data, SizeType size, RansModel& model)
```

由一段数据统计计数并构建模型。

- 参数 `data`：输入字节。
- 参数 `size`：字节数。
- 参数 `model`：输出模型。
- 返回：输入非空返回 true。
#### `RansCoder::Encode`（方法）

```cpp
static std::vector<UInt8> Encode(const UInt8* data, SizeType size, const RansModel& model)
```

编码一段字节。

- 参数 `data`：输入字节。
- 参数 `size`：字节数。
- 参数 `model`：已构建的模型。
- 返回：编码结果；输入含零频符号时为空。
#### `RansCoder::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, SizeType outputSize, const RansModel& model, std::vector<UInt8>& output)
```

解码。

- 参数 `data`：编码字节。
- 参数 `size`：字节数。
- 参数 `outputSize`：原始字节数。
- 参数 `model`：与编码一致的模型。
- 参数 `output`：输出（会调整大小）。
- 返回：成功返回 true。
## ASL/Compression/ReedSolomon.h

#### `GaloisTables`（类型）

```cpp
struct GaloisTables final {
```

GF(256) 的指数/对数表（本原多项式 0x11D，α = 2）。

#### `GaloisTables::GaloisTables`（方法）

```cpp
GaloisTables() noexcept
```

构造 `GaloisTables`：按参数初始化实例。

#### `Tables`（方法）

```cpp
inline const GaloisTables& Tables() noexcept
```

取全局 GF 表。

#### `Multiply`（方法）

```cpp
inline UInt8 Multiply(UInt8 left, UInt8 right) noexcept
```

GF(256) 乘法。

#### `Inverse`（方法）

```cpp
inline UInt8 Inverse(UInt8 value) noexcept
```

GF(256) 乘法逆元；0 无逆元，返回 0。

#### `Power`（方法）

```cpp
inline UInt8 Power(UInt8 base, UInt64 exponent) noexcept
```

α^exponent，α = 2。

#### `Evaluate`（方法）

```cpp
inline UInt8 Evaluate( const std::vector<UInt8>& coefficients, UInt8 point) noexcept
```

按降幂系数求多项式在 point 处的值（Horner）。

#### `EvaluateAscending`（方法）

```cpp
inline UInt8 EvaluateAscending( const std::vector<UInt8>& coefficients, UInt8 point) noexcept
```

按升幂系数求多项式在 point 处的值。

#### `ReedSolomonResult`（类型）

```cpp
struct ReedSolomonResult final {
```

Reed–Solomon 解码结果。

#### `ReedSolomonResult::Success`（字段）

```cpp
bool Success = false
```

是否成功纠正（或本来就无错）。

#### `ReedSolomonResult::CorrectedErrors`（字段）

```cpp
SizeType CorrectedErrors
```

纠正的字节数。

#### `ReedSolomonResult::Uncorrectable`（字段）

```cpp
bool Uncorrectable = false
```

是否检测到不可纠正的错误。

#### `ReedSolomon`（类型）

```cpp
class ReedSolomon final {
```

系统化 Reed–Solomon 编解码器（GF(256)）。

#### `ReedSolomon::ReedSolomon`（方法）

```cpp
ReedSolomon()
```

构造 `ReedSolomon`：按参数初始化实例。

#### `ReedSolomon::ReedSolomon`（方法）

```cpp
explicit ReedSolomon(SizeType parityBytes)
```

按 parity 字节数初始化；非法参数使对象无效。

#### `ReedSolomon::Initialize`（方法）

```cpp
bool Initialize(SizeType parityBytes)
```

初始化：parity 必须是 2..64 的偶数。生成多项式 g(x) = ∏(x + α^i), i = 0..parity-1。

#### `ReedSolomon::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

对象是否可用。

#### `ReedSolomon::ParityBytes`（方法）

```cpp
SizeType ParityBytes() const noexcept
```

parity 字节数。

#### `ReedSolomon::MaxCorrectableErrors`（方法）

```cpp
SizeType MaxCorrectableErrors() const noexcept
```

可纠正的字节错误上限（parity / 2）。

#### `ReedSolomon::Generator`（方法）

```cpp
const std::vector<UInt8>& Generator() const noexcept
```

生成多项式系数（降幂，长度 parity+1，首项为 1）。

#### `ReedSolomon::Encode`（方法）

```cpp
bool Encode(const std::vector<UInt8>& data, std::vector<UInt8>& codeword) const
```

系统化编码：输出 = data 后接 parity，长度 data.size() + parity。 超长（> 255）或无效对象返回 false。

#### `ReedSolomon::Decode`（方法）

```cpp
bool Decode(const std::vector<UInt8>& received, std::vector<UInt8>& data, ReedSolomonResult& result) const
```

解码：输入完整码字（data + parity）。返回 false 表示输入非法 （空、超长、短于 parity）；否则 result.Success 表示是否恢复成功。

## ASL/Compression/SimpleCodecs.h

#### `SetError`（方法）

```cpp
inline void SetError(String& error, const char* message)
```

把失败原因写入调用方提供的错误槽。

- 参数 `error`：接收人类可读原因的输出串，成功后由调用方清空。
- 参数 `message`：以 NUL 结尾的静态说明文本。
- 说明：消息文本一律来自本文件的字符串字面量，不做格式化，因此不会抛异常。
#### `ClearError`（方法）

```cpp
inline void ClearError(String& error) noexcept
```

成功路径上清空错误槽，避免上一次失败的消息残留造成误判。

- 参数 `error`：待清空的错误槽。
- 说明：noexcept；只把长度归零，不释放缓冲区。
#### `ExceedsLimit`（方法）

```cpp
inline bool ExceedsLimit(SizeType current, SizeType additional, SizeType limit) noexcept
```

判断"已有 current 字节再追加 additional 字节是否突破 limit"。

- 参数 `current`：已经产出的字节数或元素数。
- 参数 `additional`：本次准备追加的数量。
- 参数 `limit`：调用方给定的硬上限。
- 返回：会突破上限时返回 true；先比较 current 再比较差值，避免加法溢出。
#### `ZigZagEncode`（方法）

```cpp
inline UInt64 ZigZagEncode(Int64 value) noexcept
```

ZigZag 映射：把有符号整数折成无符号，使绝对值小的负数也落在小编码上。

- 参数 `value`：待映射的有符号值。
- 返回：0,-1,1,-2,2 依次映射为 0,1,2,3,4。
- 说明：用"符号位全 1 掩码"的写法而不是 `value >> 63`：右移负数在 C++20 之前是实现定义行为，掩码写法在补码表示下与算术右移等价，且不依赖 编译器选项。
#### `ZigZagDecode`（方法）

```cpp
inline Int64 ZigZagDecode(UInt64 encoded) noexcept
```

ZigZag 逆映射：还原 ZigZagEncode 之前的整数。

- 参数 `encoded`：ZigZag 编码后的无符号值。
- 返回：原始有符号整数；低位的符号标记决定高位是否取反。
- 说明：无符号转有符号在 C++20 起明确定义为按模 2^64 解释，因此 INT64_MIN 也能原样还原。
#### `VarInt`（类型）

```cpp
class VarInt final {
```

类型 `VarInt`：职责与用法见下列公开成员。

#### `VarInt::WriteUInt64`（方法）

```cpp
static void WriteUInt64(Collections::List<UInt8>& out, UInt64 value)
```

把无符号值按 LEB128 追加到字节列表尾部。

- 参数 `out`：输出列表；已有内容保留，新字节追加在末尾。
- 参数 `value`：待编码的 64 位无符号值。
- 说明：写入 1..10 字节；不检查容量上限，列表扩容失败由 List 的分配器负责。
#### `VarInt::WriteUInt64`（方法）

```cpp
static SizeType WriteUInt64(UInt8* output, SizeType capacity, UInt64 value)
```

把无符号值编码到调用方的固定缓冲区。

- 参数 `output`：目标缓冲区首地址；为 nullptr 时视为容量不足。
- 参数 `capacity`：缓冲区可写字节数。
- 参数 `value`：待编码的 64 位无符号值。
- 返回：实际写入的字节数（1..10）；容量不足时返回 0 且一个字节都不写。
- 说明：先算 EncodedSize 再逐字节写，因此不会出现"写了一半才发现放不下"的 半成品缓冲。返回 0 与合法的 0 字节输出不可能混淆：LEB128 至少 1 字节。
#### `VarInt::ReadUInt64`（方法）

```cpp
static bool ReadUInt64(const UInt8* data, SizeType size, SizeType& offset, UInt64& value)
```

从字节流中读取一个 LEB128 无符号整数。

- 参数 `data`：输入缓冲区首地址，可指向流的中间位置。
- 参数 `size`：缓冲区总字节数。
- 参数 `offset`：输入输出参数：进入时是起始下标，成功时推进到编码末尾。
- 参数 `value`：成功后写入解析出的值。
- 返回：成功返回 true；截断、超过 10 字节、第 10 字节高位越界或非最短编码返回 false。
- 说明：四类拒绝理由与判定方式： 1. 截断：还没遇到"最高位为 0"的终止字节就耗尽 size； 2. 超过 10 字节：第 10 个字节仍带续位标记，继续读会超出 UInt64 的 64 位； 3. 溢出：第 10 个字节的有效位只能是 0 或 1（它对应 bits 63）， 大于 1 就说明这个数无法用 64 位表示； 4. 非最短编码：多字节编码的最后一个字节有效位为 0，说明该值本可以用更少 字节表示。接受它会破坏"同一值只有一种编码"的前提，从而让基于字节 比较的去重 / 签名失效，因此按损坏输入处理。 失败时 offset 与 value 均保持进入时的值不变，调用方可以安全重试。
#### `VarInt::WriteInt64`（方法）

```cpp
static void WriteInt64(Collections::List<UInt8>& out, Int64 value)
```

把有符号值按 ZigZag + LEB128 追加到字节列表尾部。

- 参数 `out`：输出列表；新字节追加在末尾。
- 参数 `value`：待编码的有符号 64 位整数。
- 说明：先做 ZigZag 再走 UInt64 编码，使 -1 只占 1 字节、-2 也只要 1 字节。 若直接按补码写 LEB128，负数会固定占满 10 字节。
#### `VarInt::ReadInt64`（方法）

```cpp
static bool ReadInt64(const UInt8* data, SizeType size, SizeType& offset, Int64& value)
```

从字节流中读取一个 ZigZag + LEB128 有符号整数。

- 参数 `data`：输入缓冲区首地址。
- 参数 `size`：缓冲区总字节数。
- 参数 `offset`：输入输出参数：成功时推进到编码末尾。
- 参数 `value`：成功后写入还原出的有符号值。
- 返回：底层 UInt64 读取失败时返回 false；此时 offset 与 value 不变。
- 说明：拒绝条件与 ReadUInt64 完全一致，只是多一步 ZigZag 逆映射。
#### `VarInt::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(UInt64 value) noexcept
```

计算某个值编码后的字节数，不实际写入。

- 参数 `value`：待估算的无符号值。
- 返回：1（值小于 128）到 10（值不小于 2^63）之间的字节数。
- 说明：与 WriteUInt64 共用"每次吃掉 7 位"的规则，因此返回值恒等于实际写入 字节数；调用方可以据此预分配缓冲或判断容量是否足够。
#### `Rle`（类型）

```cpp
class Rle final {
```

类型 `Rle`：职责与用法见下列公开成员。

#### `Rle::Encode`（方法）

```cpp
static bool Encode(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

把一段字节编码成游程格式并写入 out。

- 参数 `input`：输入字节首地址；size 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 参数 `out`：输出列表；进入时先被清空，成功后内容是完整编码流。
- 参数 `maxOutputBytes`：本次允许产出的最大字节数；0 表示不允许任何输出。
- 参数 `error`：失败原因的输出槽，成功时被清空。
- 返回：编码完成返回 true；输入为空指针、或输出会超过上限时返回 false 并清空 out。
- 说明：上限在写入每一段之前检查（用段所需字节数与已产出字节数比较），因此 失败时不会留下一个"看似合法但被截断"的流。
#### `Rle::Decode`（方法）

```cpp
static bool Decode(const UInt8* input, SizeType size, Collections::List<UInt8>& out, SizeType maxOutputBytes, String& error)
```

把游程格式的字节流还原成原始数据。

- 参数 `input`：编码流首地址；size 为 0 时可为 nullptr。
- 参数 `size`：编码流字节数。
- 参数 `out`：输出列表；进入时先被清空，失败时同样被清空。
- 参数 `maxOutputBytes`：解压结果允许的最大字节数，用于拦截解压炸弹。
- 参数 `error`：失败原因的输出槽，成功时被清空。
- 返回：成功返回 true；指针为空、段体被截断、或结果超过上限时返回 false。
- 说明：所有读取都先比较"剩余字节数"再访问，因此损坏的流只会得到 false， 不会读越界。重复段的长度为 1 或 2 属于合法但非最优编码，解码器照样 接受——格式校验只负责"结构完整"，不负责"重新编码能得到相同字节"。
#### `Rle::EstimateEncodedSize`（方法）

```cpp
static SizeType EstimateEncodedSize(const UInt8* input, SizeType size) noexcept
```

按与 Encode 相同的贪心策略估算编码后的字节数。

- 参数 `input`：输入字节首地址；size 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 返回：编码器将产出的精确字节数；输入为空指针时返回 0。
- 说明：估算与 Encode 走同一套分段规则，因此返回值不是宽松上界而是精确值， 可以直接拿来和原始长度比较决定"是否值得压缩"。最坏情况（完全随机、 无 3 连）约为 size + size / 128 字节。
#### `Delta`（类型）

```cpp
class Delta final {
```

类型 `Delta`：职责与用法见下列公开成员。

#### `Delta::EncodeI64`（方法）

```cpp
static void EncodeI64(const Int64* input, SizeType count, Collections::List<Int64>& out)
```

对 Int64 序列做一阶差分。

- 参数 `input`：输入序列首地址；count 为 0 时可为 nullptr。
- 参数 `count`：元素个数。
- 参数 `out`：输出列表；进入时先被清空，成功后元素个数与输入相同。
- 说明：减法在 UInt64 域内完成再转回 Int64，因此即使相邻两项跨满整个 64 位取值范围（例如 INT64_MAX 后面跟 INT64_MIN）也不会触发有符号 溢出这一未定义行为；结果按模 2^64 解释，DecodeI64 可以原样还原。
#### `Delta::DecodeI64`（方法）

```cpp
static void DecodeI64(const Int64* input, SizeType count, Collections::List<Int64>& out)
```

把一阶差分还原成原序列。

- 参数 `input`：差分序列首地址；count 为 0 时可为 nullptr。
- 参数 `count`：元素个数。
- 参数 `out`：输出列表；进入时先被清空，成功后元素个数与输入相同。
- 说明：前缀和同样在 UInt64 域内累加，与 EncodeI64 的模 2^64 语义严格互逆。
#### `Delta::EncodeBytes`（方法）

```cpp
static void EncodeBytes(const UInt8* input, SizeType size, Collections::List<UInt8>& out)
```

对字节流做一阶差分（模 256）。

- 参数 `input`：输入字节首地址；size 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 参数 `out`：输出列表；进入时先被清空，成功后字节数不变。
- 说明：首字节原样输出；每个后续字节等于"当前减前一个"，按 256 取模。
#### `Delta::DecodeBytes`（方法）

```cpp
static void DecodeBytes(const UInt8* input, SizeType size, Collections::List<UInt8>& out)
```

把字节差分还原成原始字节流。

- 参数 `input`：差分字节流首地址；size 为 0 时可为 nullptr。
- 参数 `size`：字节数。
- 参数 `out`：输出列表；进入时先被清空，成功后字节数不变。
- 说明：累加在 UInt8 内完成，模 256 的回绕与 EncodeBytes 一致。
#### `BitPacking`（类型）

```cpp
class BitPacking final {
```

类型 `BitPacking`：职责与用法见下列公开成员。

#### `BitPacking::Pack`（方法）

```cpp
static bool Pack(const UInt32* values, SizeType count, UInt32 bitWidth, Collections::List<UInt8>& out, String& error)
```

把取值范围在 [0, 2^bitWidth) 的整数序列打包成字节流。

- 参数 `values`：输入值数组；count 为 0 时可为 nullptr。
- 参数 `count`：值的个数。
- 参数 `bitWidth`：每个值的位宽，必须落在 1..32。
- 参数 `out`：输出列表；进入时先被清空，成功后长度等于 PackedSize。
- 参数 `error`：失败原因的输出槽，成功时被清空。
- 返回：成功返回 true；位宽非法、指针为空、或某个值超出位宽可表示范围时返回 false。
- 说明：越界值不截断也不取模：静默丢高位会让解包结果与原数据不符，而且这类 错误在列式存储里往往要等到下游聚合才发现，所以按失败处理并清空 out。
#### `BitPacking::Unpack`（方法）

```cpp
static bool Unpack(const UInt8* data, SizeType size, SizeType count, UInt32 bitWidth, Collections::List<UInt32>& out, String& error)
```

把打包后的字节流还原成整数序列。

- 参数 `data`：打包流首地址；count 为 0 时可为 nullptr。
- 参数 `size`：打包流可用字节数，允许大于 PackedSize（尾部多余字节被忽略）。
- 参数 `count`：要还原的值的个数。
- 参数 `bitWidth`：每个值的位宽，必须落在 1..32，且与打包时一致。
- 参数 `out`：输出列表；进入时先被清空，成功后长度等于 count。
- 参数 `error`：失败原因的输出槽，成功时被清空。
- 返回：成功返回 true；位宽非法、指针为空、或 size 小于 PackedSize 时返回 false。
- 说明：每次取位前都保证"当前字节下标小于 size"：字节数由 PackedSize 精确算好 并与 size 比较过，因此循环内的读取不可能越界。
#### `BitPacking::PackedSize`（方法）

```cpp
static SizeType PackedSize(SizeType count, UInt32 bitWidth) noexcept
```

计算打包 count 个 bitWidth 位整数所需的字节数。

- 参数 `count`：值的个数。
- 参数 `bitWidth`：每个值的位宽，必须落在 1..32。
- 返回：向上取整的字节数；位宽非法或 count*bitWidth 溢出 SizeType 时返回 0。
- 说明：公式为 (count * bitWidth + 7) / 8。返回值与 Pack 实际写入的字节数 严格一致：Pack 每攒满 8 位吐 1 字节，尾部不足 8 位的余数再补 1 字节， 正好是向上取整。例：count = 100、bitWidth = 5 时为 (500 + 7) / 8 = 63。
#### `BitPacking::RequiredBitWidth`（方法）

```cpp
static UInt32 RequiredBitWidth(UInt32 maxValue) noexcept
```

计算恰好装下给定最大值所需的最小位宽。

- 参数 `maxValue`：取值上界（含自身），即序列中的最大元素。
- 返回：1..32 之间的位宽；maxValue 为 0 时返回 1。
- 说明：0 也返回 1 而不是 0：位宽 0 无法表示任何值，也会让 PackedSize 变成 0，调用方拿它去调 Pack 只会得到参数错误。按 1 位处理可以让"全零列" 正常走完打包路径。
#### `Base64UrlCodec`（类型）

```cpp
class Base64UrlCodec final {
```

类型 `Base64UrlCodec`：职责与用法见下列公开成员。

#### `Base64UrlCodec::Encode`（方法）

```cpp
static String Encode(const UInt8* data, SizeType size, bool padding = false)
```

把字节序列编码成 URL 安全 Base64 文本。

- 参数 `data`：输入字节首地址；size 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 参数 `padding`：true 时输出末尾补 '=' 到 4 的倍数；默认 false 不补。
- 返回：编码结果；输入长度为 0 时返回空串。
- 说明：输出长度 = (size / 3) * 4 + (余 1 字节 ? 2 : 余 2 字节 ? 3 : 0)， 开启填充时每个不完整组再补 1 或 2 个 '='。编码不做换行、不分块。
#### `Base64UrlCodec::Decode`（方法）

```cpp
static bool Decode(const StringView& text, Collections::List<UInt8>& out, String& error)
```

解码 URL 安全 Base64 文本。

- 参数 `text`：待解码文本，可带也可不带 '=' 填充。
- 参数 `out`：输出列表；进入时先被清空，失败时同样被清空。
- 参数 `error`：失败原因的输出槽，成功时被清空。
- 返回：成功返回 true；出现非法字符、长度模 4 余 1、或填充数量与长度不匹配时返回 false。
- 说明：校验顺序：先按字符扫描确认全部落在字母表或尾部 '=' 上，再校验长度与 填充的对应关系。长度为 1（模 4 余 1）的不完整组无法产生任何完整 字节，按损坏输入拒绝；末组多余的低位（非规范编码的残留位）被丢弃， 与主流解码器行为一致。
#### `ByteHistogram`（类型）

```cpp
struct ByteHistogram final {
```

类型 `ByteHistogram`：职责与用法见下列公开成员。

#### `ByteHistogram::Counts`（字段）

```cpp
UInt64 Counts[256] = {}
```

每个字节值（0..255）出现的次数；下标即字节值。

#### `ByteHistogram::Total`（字段）

```cpp
UInt64 Total
```

参与统计的总字节数，恒等于 Counts 各元素之和。

#### `ByteHistogram::EntropyBitsPerByte`（方法）

```cpp
double EntropyBitsPerByte() const noexcept
```

按各字节出现频率计算香农熵，单位 bit/byte。

- 返回：0..8 之间的值；总字节数为 0 时返回 0，单一字节主导时也趋近 0。
- 说明：公式为 -Σ p·log2(p)，只对出现过的字节求和。空输入直接返回 0 而不做 除法，避免 0/0 产生 NaN；浮点误差可能让结果略微越过 8，出口处截断 到 [0, 8] 以符合"每字节最多 8 位"的物理含义。
#### `ByteHistogram::MostFrequent`（方法）

```cpp
UInt8 MostFrequent() const noexcept
```

返回出现次数最多的字节值。

- 返回：0..255；总字节数为 0 时返回 0。
- 说明：次数相同时取下标较小者，保证同一份数据每次得到相同结果（便于测试与日志比对）。
#### `ByteHistogram::MostFrequentRatio`（方法）

```cpp
double MostFrequentRatio() const noexcept
```

返回最高频字节所占的比例。

- 返回：0..1 之间的比值；总字节数为 0 时返回 0（不做除法）。
- 说明：该值接近 1 说明数据几乎由单一字节构成，是 RLE 最理想的输入。
#### `ByteHistogram::DistinctBytes`（方法）

```cpp
SizeType DistinctBytes() const noexcept
```

统计出现过的不同字节值个数。

- 返回：0..256；空输入返回 0。
- 说明：与熵配合判断数据规模：256 种字节均匀分布时该值为 256 且熵接近 8。
#### `ByteStatistics`（类型）

```cpp
class ByteStatistics final {
```

类型 `ByteStatistics`：职责与用法见下列公开成员。

#### `ByteStatistics::Analyze`（方法）

```cpp
static ByteHistogram Analyze(const UInt8* data, SizeType size) noexcept
```

扫描一段字节，统计频次分布。

- 参数 `data`：输入字节首地址；size 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 返回：填充完毕的直方图；空输入得到 Total 为 0 的全零结构。
- 说明：单趟扫描，O(size) 时间、常数空间；不改动输入。
#### `ByteStatistics::AverageRunLength`（方法）

```cpp
static double AverageRunLength(const UInt8* data, SizeType size) noexcept
```

计算平均游程长度（相邻相同字节算一段）。

- 参数 `data`：输入字节首地址；size 为 0 时可为 nullptr。
- 参数 `size`：输入字节数。
- 返回：size / 游程段数；空输入返回 0。
- 说明：该值大于 2 通常意味着 RLE 有收益：平均每段超过 2 字节时，重复段 （2 字节开销）比字面量（n + 1 字节）更省。返回值是实数，便于观察 "接近 3 但没到"这种临界数据。
## ASL/Compression/VarintBulkEncode.h

#### `VarintBulkEncode`（类型）

```cpp
class VarintBulkEncode final {
```

LEB128 变长整数的整批编解码。

- 说明：单值编码把"是否继续"的判定收进循环条件，常见 1 字节值只需一次写； 批量接口先按上界检查容量再写入，避免中途失败留下半截数据。
#### `VarintBulkEncode::VarintBulkEncode`（方法）

```cpp
VarintBulkEncode()
```

静态类，禁止实例化。

#### `VarintBulkEncode::EncodeOne`（方法）

```cpp
static SizeType EncodeOne(UInt64 value, Byte* output, SizeType capacity) noexcept
```

编码单个值。

- 参数 `value`：输入值。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：容量。
- 返回：写入字节数；容量不足返回 0。
#### `VarintBulkEncode::Encode`（方法）

```cpp
static SizeType Encode(const UInt64* values, SizeType count, Byte* output, SizeType capacity) noexcept
```

批量编码。

- 参数 `values`：值数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：容量。
- 返回：写入的总字节数；容量不足返回 0 且不写。
#### `VarintBulkEncode::Decode`（方法）

```cpp
static SizeType Decode(const Byte* input, SizeType count, UInt64* values, SizeType capacity) noexcept
```

批量解码。

- 参数 `input`：输入缓冲。
- 参数 `count`：输入字节数。
- 参数 `values`：输出值数组。
- 参数 `capacity`：输出容量（元素个数）。
- 返回：解码出的元素个数；数据被截断时返回已解码个数。
#### `VarintBulkEncode::SizeOf`（方法）

```cpp
static SizeType SizeOf(UInt64 value) noexcept
```

单值编码所需字节数。

- 参数 `value`：输入值。
- 返回：1-10。
## ASL/Compression/VarintG8iu.h

#### `VarintG8iu`（类型）

```cpp
class VarintG8iu final {
```

Varint-G8IU 编解码器。

#### `VarintG8iu::BlockSize`（字段）

```cpp
static constexpr UInt32 BlockSize = 8
```

块内整数数量。

#### `VarintG8iu::VarintG8iu`（方法）

```cpp
VarintG8iu()
```

构造 `VarintG8iu`：按参数初始化实例。

#### `VarintG8iu::Encode`（方法）

```cpp
static bool Encode(const std::vector<UInt32>& values, std::vector<UInt8>& output)
```

编码整数序列。

- 参数 `values`：待编码值，每个不超过 2^28-1。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：全部值可编码时返回 true。
#### `VarintG8iu::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, SizeType valueCount, std::vector<UInt32>& values)
```

解码指定数量的整数。

- 参数 `data`：编码字节。
- 参数 `size`：字节数。
- 参数 `valueCount`：期望值数量。
- 参数 `values`：输出（覆盖旧内容）。
- 返回：结构合法且恰好消耗全部输入时返回 true。
#### `VarintG8iu::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& data, SizeType valueCount, std::vector<UInt32>& values)
```

解码指定数量的整数（vector 版本）。

- 参数 `data`：编码字节。
- 参数 `valueCount`：期望值数量。
- 参数 `values`：输出（覆盖旧内容）。
- 返回：结构合法且恰好消耗全部输入时返回 true。