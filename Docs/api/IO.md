# ASL API 参考 · IO

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 88 |
| 类型 / 别名 | 252 |
| 方法 / 函数 | 1236 |
| 字段 | 144 |
| 枚举值 | 122 |
| 符号总数 | 1754 |
| 已文档化 | 1754 |

## 头文件

- `ASL/IO/AtomicFile.h`
- `ASL/IO/AtomicTempPath.h`
- `ASL/IO/BufferViewKernels.h`
- `ASL/IO/ByteSizeAlign.h`
- `ASL/IO/Directory.h`
- `ASL/IO/DirectoryDepth.h`
- `ASL/IO/ExtensionLookup.h`
- `ASL/IO/File.h`
- `ASL/IO/FileEnums.h`
- `ASL/IO/FileExtIs.h`
- `ASL/IO/FileExtensionLower.h`
- `ASL/IO/FileLock.h`
- `ASL/IO/FileNameOnly.h`
- `ASL/IO/FileNameStem.h`
- `ASL/IO/FileSizeFormat.h`
- `ASL/IO/FileSystem.h`
- `ASL/IO/FileSystemInfo.h`
- `ASL/IO/FileSystemWatcher.h`
- `ASL/IO/IO.h`
- `ASL/IO/LineAccumulator.h`
- `ASL/IO/LineEndingKernels.h`
- `ASL/IO/LineEndingNormalize.h`
- `ASL/IO/LineEndingStyle.h`
- `ASL/IO/LineFeedKernels.h`
- `ASL/IO/LinePrefix.h`
- `ASL/IO/LineTail.h`
- `ASL/IO/NumberedLines.h`
- `ASL/IO/ParentSegment.h`
- `ASL/IO/Path.h`
- `ASL/IO/PathCommonRoot.h`
- `ASL/IO/PathDepth.h`
- `ASL/IO/PathDepthLite.h`
- `ASL/IO/PathExtension.h`
- `ASL/IO/PathGlobOps.h`
- `ASL/IO/PathIsAbsoluteLite.h`
- `ASL/IO/PathLeaf.h`
- `ASL/IO/PathListSplitter.h`
- `ASL/IO/PathMatchKernels.h`
- `ASL/IO/PathNormalizeSlashes.h`
- `ASL/IO/PathRelativeTo.h`
- `ASL/IO/PathScanKernels.h`
- `ASL/IO/PathSegmentScan.h`
- `ASL/IO/PathSegments.h`
- `ASL/IO/PathSlashNorm.h`
- `ASL/IO/PathSplitKernels.h`
- `ASL/IO/PathStem.h`
- `ASL/IO/PathTemplate.h`
- `ASL/IO/RandomAccess.h`
- `ASL/IO/Readers.h`
- `ASL/IO/RecordFraming.h`
- `ASL/IO/Stream.h`
- `ASL/IO/StreamScanKernels.h`
- `ASL/IO/StreamScanPerfKernels.h`
- `ASL/IO/StripTrailingSlash.h`
- `ASL/IO/TempDirectory.h`
- `ASL/IO/TempNameGen.h`
- `ASL/IO/TextLineOps.h`
- `ASL/IO/TextReader.h`
- `ASL/IO/WildcardKernels.h`
- `ASL/IO/Compression/Compression.h`
- `ASL/IO/Compression/Deflate.h`
- `ASL/IO/Compression/DeltaCoding.h`
- `ASL/IO/Compression/GZip.h`
- `ASL/IO/Compression/Huffman.h`
- `ASL/IO/Compression/Lz4.h`
- `ASL/IO/Compression/Lz4Frame.h`
- `ASL/IO/Compression/Lzw.h`
- `ASL/IO/Compression/Rle.h`
- `ASL/IO/Compression/Snappy.h`
- `ASL/IO/Compression/Zip.h`
- `ASL/IO/Compression/ZipStream.h`
- `ASL/IO/Compression/ZipStreamReader.h`
- `ASL/IO/Enumeration/Enumeration.h`
- `ASL/IO/Enumeration/FileSystemEnumerable.h`
- `ASL/IO/Hashing/Checksums.h`
- `ASL/IO/Hashing/Crc32C.h`
- `ASL/IO/Hashing/Hashing.h`
- `ASL/IO/Hashing/NonCryptographicHashAlgorithm.h`
- `ASL/IO/Hashing/XxHash3.h`
- `ASL/IO/IsolatedStorage/IsolatedStorageFile.h`
- `ASL/IO/MemoryMappedFiles/MemoryMappedFile.h`
- `ASL/IO/MemoryMappedFiles/MemoryMappedFiles.h`
- `ASL/IO/Packaging/Package.h`
- `ASL/IO/Pipelines/Pipe.h`
- `ASL/IO/Pipelines/Pipelines.h`
- `ASL/IO/Pipes/PipeStream.h`
- `ASL/IO/Pipes/Pipes.h`
- `Extension/IO/Glob.h`

## ASL/IO/AtomicFile.h

#### `TempFile`（类型）

```cpp
class TempFile final {
```

RAII 临时文件：构造即创建，析构未提交即删除。

#### `TempFile::TempFile`（方法）

```cpp
TempFile() : TempFile(Path::GetTempPath(), String("xcl-"), String(".tmp"))
```

在系统临时目录创建一个临时文件。

#### `TempFile::TempFile`（方法）

```cpp
TempFile(const String& directory, const String& prefix = String("xcl-"), const String& suffix = String(".tmp"))
```

在指定目录创建临时文件（目录必须存在）。

- 参数 `directory`：目录。
- 参数 `prefix`：文件名前缀。
- 参数 `suffix`：文件名后缀。
#### `TempFile::~TempFile`（方法）

```cpp
~TempFile()
```

析构：未提交则删除临时文件。

#### `TempFile::TempFile`（方法）

```cpp
TempFile(const TempFile&)
```

禁止拷贝（唯一所有权）。

#### `TempFile::operator`（方法）

```cpp
TempFile& operator=(const TempFile&)
```

禁止拷贝赋值。

#### `TempFile::TempFile`（方法）

```cpp
TempFile(TempFile&& other) noexcept : path_(std::move(other.path_)) , valid_(other.valid_) , committed_(other.committed_)
```

移动构造。

- 参数 `other`：源对象。
#### `TempFile::operator`（方法）

```cpp
TempFile& operator=(TempFile&& other) noexcept
```

移动赋值。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `TempFile::PathText`（方法）

```cpp
const String& PathText() const noexcept
```

临时文件路径。

- 返回：路径（无效时为空）。
#### `TempFile::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否成功创建且未提交。

- 返回：可用时 true。
#### `TempFile::Write`（方法）

```cpp
bool Write(const void* data, SizeType length)
```

全量写入字节（覆盖已有内容）。

- 参数 `data`：数据指针。
- 参数 `length`：字节数。
- 返回：成功时 true。
#### `TempFile::WriteText`（方法）

```cpp
bool WriteText(const String& text, bool withBom = false)
```

全量写入文本（UTF-8，可选 BOM）。

- 参数 `text`：文本。
- 参数 `withBom`：是否写入 UTF-8 BOM。
- 返回：成功时 true。
#### `TempFile::Commit`（方法）

```cpp
bool Commit(const String& destination)
```

把临时文件原子替换到目标路径（目标可已存在）。

- 参数 `destination`：目标路径。
- 返回：成功时 true；失败时临时文件保留，可继续重试或析构删除。
#### `TempFile::Discard`（方法）

```cpp
void Discard() noexcept
```

显式删除临时文件（幂等）。

#### `AtomicFile`（类型）

```cpp
class AtomicFile final {
```

原子写文件静态入口。

#### `AtomicFile::WriteAllBytes`（方法）

```cpp
static bool WriteAllBytes(const String& path, const void* data, SizeType length)
```

原子写入字节数组。

- 参数 `path`：目标路径（目录须存在）。
- 参数 `data`：数据指针。
- 参数 `length`：字节数。
- 返回：成功时 true。
#### `AtomicFile::WriteAllText`（方法）

```cpp
static bool WriteAllText(const String& path, const String& text, bool withBom = false)
```

原子写入文本（UTF-8，可选 BOM）。

- 参数 `path`：目标路径。
- 参数 `text`：文本。
- 参数 `withBom`：是否写 UTF-8 BOM。
- 返回：成功时 true。
## ASL/IO/AtomicTempPath.h

#### `AtomicTempPath`（类型）

```cpp
class AtomicTempPath final {
```

原子写入临时路径生成工具内核。

#### `AtomicTempPath::AtomicTempPath`（方法）

```cpp
AtomicTempPath()
```

静态类，禁止实例化。

#### `AtomicTempPath::ForTarget`（方法）

```cpp
static SizeType ForTarget(StringView target, String& temporary)
```

为目标路径生成同目录临时路径（追加 .tmp）。

- 参数 `target`：目标路径。
- 参数 `temporary`：输出临时路径（先清空）。
- 返回：输出字节数。
#### `AtomicTempPath::WithTag`（方法）

```cpp
static SizeType WithTag(StringView target, UInt64 tag, String& temporary)
```

生成带十六进制标记的唯一临时路径。

- 参数 `target`：目标路径。
- 参数 `tag`：标记值。
- 参数 `temporary`：输出临时路径（先清空）。
- 返回：输出字节数。
#### `AtomicTempPath::IsTempName`（方法）

```cpp
static bool IsTempName(StringView path) noexcept
```

判断路径是否以 .tmp 结尾。

- 参数 `path`：输入路径。
- 返回：是临时路径返回 true。
## ASL/IO/BufferViewKernels.h

#### `BufferViewKernels`（类型）

```cpp
class BufferViewKernels final {
```

字节缓冲扫描与区间复制内核内核。

#### `BufferViewKernels::BufferViewKernels`（方法）

```cpp
BufferViewKernels()
```

静态类，禁止实例化。

#### `BufferViewKernels::FindByte`（方法）

```cpp
static SizeType FindByte(const UInt8* data, SizeType length, UInt8 needle) noexcept
```

查找首个匹配字节。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `needle`：目标字节。
- 返回：下标，未找到返回 length。
#### `BufferViewKernels::FindSequence`（方法）

```cpp
static SizeType FindSequence(const UInt8* data, SizeType length, const UInt8* needle, SizeType needleLength) noexcept
```

查找字节子序列。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `needle`：目标序列。
- 参数 `needleLength`：目标长度。
- 返回：起始下标，未找到返回 length。
#### `BufferViewKernels::CountByte`（方法）

```cpp
static SizeType CountByte(const UInt8* data, SizeType length, UInt8 needle) noexcept
```

统计目标字节出现次数。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `needle`：目标字节。
- 返回：出现次数。
#### `BufferViewKernels::CopyRange`（方法）

```cpp
static SizeType CopyRange(const UInt8* source, SizeType start, SizeType length, UInt8* output, SizeType capacity) noexcept
```

安全复制字节区间。

- 参数 `source`：源数组。
- 参数 `start`：起始下标。
- 参数 `length`：复制长度。
- 参数 `output`：目标数组。
- 参数 `capacity`：目标容量。
- 返回：实际复制字节数，越界返回 0。
#### `BufferViewKernels::Mix64`（方法）

```cpp
static UInt64 Mix64(UInt64 value) noexcept
```

Murmur3 64 位雪崩混合（无分支、无随机访问）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `BufferViewKernels::Mix32`（方法）

```cpp
static UInt64 Mix32(UInt32 value) noexcept
```

32 位整数扩位混合（低位分辨率友好）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `BufferViewKernels::CombineHash`（方法）

```cpp
static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
```

顺序敏感哈希组合（黄金比例混合）。

- 参数 `seed`：已有哈希。
- 参数 `value`：待混入的值。
- 返回：组合后的哈希。
#### `BufferViewKernels::HashBytesLite`（方法）

```cpp
static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
```

短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：可选种子。
- 返回：64 位指纹；空输入返回种子混合值。
#### `BufferViewKernels::HashStringLite`（方法）

```cpp
static UInt64 HashStringLite(const char* text) noexcept
```

以空字符结尾字符串的快速指纹。

- 参数 `text`：输入 C 字符串，可为 nullptr。
- 返回：64 位指纹。
## ASL/IO/ByteSizeAlign.h

#### `ByteSizeAlign`（类型）

```cpp
class ByteSizeAlign final {
```

字节对齐向上取整工具。

#### `ByteSizeAlign::ByteSizeAlign`（方法）

```cpp
ByteSizeAlign()
```

静态类，禁止实例化。

#### `ByteSizeAlign::Align`（方法）

```cpp
static SizeType Align(SizeType size, SizeType alignment)
```

将字节数向上对齐到指定边界。

- 参数 `size`：原始字节数。
- 参数 `alignment`：对齐边界，需大于 0。
- 返回：对齐后的字节数；alignment 为 0 时返回原值。
#### `ByteSizeAlign::ExtractBits`（方法）

```cpp
static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
```

从 64 位字中提取任意位段；width 为 0 返回 0。

- 参数 `value`：源字。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：提取的位段值。
#### `ByteSizeAlign::InsertBits`（方法）

```cpp
static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
```

把位段写入目标字的指定位置（先清零再写入）。

- 参数 `target`：目标字。
- 参数 `field`：待写入位段。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：更新后的字。
#### `ByteSizeAlign::BitLength`（方法）

```cpp
static SizeType BitLength(UInt64 value) noexcept
```

整数最高置位位置加一（0 返回 0）。

- 参数 `value`：输入无符号整数。
- 返回：有效二进制位数。
#### `ByteSizeAlign::RoundUpPow2`（方法）

```cpp
static UInt64 RoundUpPow2(UInt64 value) noexcept
```

向上取整到 2 的幂（不超过 2 的 63 次方）。

- 参数 `value`：输入整数。
- 返回：不小于输入的最小 2 的幂。
#### `ByteSizeAlign::AlignDown`（方法）

```cpp
static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
```

按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。

- 参数 `value`：输入值。
- 参数 `alignment`：对齐粒度。
- 返回：对齐后的值。
## ASL/IO/Directory.h

#### `Directory`（类型）

```cpp
class Directory final {
```

类型 `Directory`：职责与用法见下列公开成员。

#### `Directory::Exists`（方法）

```cpp
static bool Exists(const String& path) noexcept
```

提供 `Exists` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Directory::CreateDirectory`（方法）

```cpp
static bool CreateDirectory(const String& path)
```

递归创建；已存在或创建成功返回 true

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Directory::Delete`（方法）

```cpp
static bool Delete(const String& path, bool recursive = false)
```

删除目录；recursive 为 true 时先清空内容

- 参数 `path`：文件或路径字符串。
- 参数 `recursive`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Directory::GetFiles`（方法）

```cpp
static bool GetFiles(const String& path, const String& pattern, Collections::List<String>& output)
```

当前目录下匹配 pattern 的文件（不递归）

#### `Directory::GetFiles`（方法）

```cpp
static Collections::List<String> GetFiles(const String& path, const String& pattern)
```

获取 `GetFiles` 对应的值；只读，不改变对象状态。

- 参数 `path`：文件或路径字符串。
- 参数 `pattern`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Directory::GetDirectories`（方法）

```cpp
static bool GetDirectories(const String& path, const String& pattern, Collections::List<String>& output)
```

当前目录下的子目录（不递归）

#### `Directory::GetDirectories`（方法）

```cpp
static Collections::List<String> GetDirectories(const String& path, const String& pattern)
```

获取 `GetDirectories` 对应的值；只读，不改变对象状态。

- 参数 `path`：文件或路径字符串。
- 参数 `pattern`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Directory::EnumerateFiles`（方法）

```cpp
static void EnumerateFiles(const String& path, const String& pattern, bool recursive, Collections::List<String>& output)
```

递归枚举（深度优先，先文件后子目录）

## ASL/IO/DirectoryDepth.h

#### `DirectoryDepth`（类型）

```cpp
class DirectoryDepth final {
```

路径层级深度工具内核。

#### `DirectoryDepth::DirectoryDepth`（方法）

```cpp
DirectoryDepth()
```

静态类，禁止实例化。

#### `DirectoryDepth::Of`（方法）

```cpp
static SizeType Of(StringView path) noexcept
```

统计路径目录层级数（忽略根斜杠，尾部斜杠计一层）。

- 参数 `path`：输入路径。
- 返回：层级数。
#### `DirectoryDepth::IsWithin`（方法）

```cpp
static bool IsWithin(StringView base, StringView path) noexcept
```

逐段判断 path 是否位于 base 目录内。

- 参数 `base`：基准目录。
- 参数 `path`：待查路径。
- 返回：位于其内返回 true。
#### `DirectoryDepth::HammingDistance`（方法）

```cpp
static SizeType HammingDistance(UInt64 left, UInt64 right) noexcept
```

两个 64 位字的汉明距离（SWAR 位计数）。

- 参数 `left`：左侧字。
- 参数 `right`：右侧字。
- 返回：不同位的个数。
#### `DirectoryDepth::JaccardBits`（方法）

```cpp
static double JaccardBits(UInt64 left, UInt64 right) noexcept
```

两个位集的 Jaccard 相似度（交集除以并集）。

- 参数 `left`：左侧位集。
- 参数 `right`：右侧位集。
- 返回：0 到 1 的相似度。
#### `DirectoryDepth::BoundedLevenshteinLite`（方法）

```cpp
static SizeType BoundedLevenshteinLite(const char* first, SizeType firstLength, const char* second, SizeType secondLength, SizeType limit) noexcept
```

带上限截断的编辑距离（第二串不超过 64 字符，超过上限返回 limit + 1）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度，须不大于 64。
- 参数 `limit`：距离上限。
- 返回：编辑距离；超过上限或未支持长度返回 limit + 1。
#### `DirectoryDepth::ApproxSimilarity`（方法）

```cpp
static double ApproxSimilarity(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

基于字节直方图的近似相似度（允许精度损失，线性时间）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：0 到 1 的相似度。
#### `DirectoryDepth::CommonPrefixLength`（方法）

```cpp
static SizeType CommonPrefixLength(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

公共前缀长度（每次比较 8 字节块的快速路径）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：公共前缀字符数。
## ASL/IO/ExtensionLookup.h

#### `ExtensionLookup`（类型）

```cpp
class ExtensionLookup final {
```

按扩展名做粗粒度分类（大小写不敏感）。

- 说明：先定位最后一个 '.'，再按长度分派到固定字符串比较； 分类结果用于选择读取策略，避免反复做字符串比较。
#### `ExtensionLookup::Category`（类型）

```cpp
enum class Category {
```

文件类别。

#### `ExtensionLookup::Unknown`（枚举值）

```cpp
Unknown = 0
```

未知。

#### `ExtensionLookup::Text`（枚举值）

```cpp
Text
```

纯文本。

#### `ExtensionLookup::StructuredText`（枚举值）

```cpp
StructuredText
```

结构化文本（JSON/XML/INI 等）。

#### `ExtensionLookup::SourceCode`（枚举值）

```cpp
SourceCode
```

源码。

#### `ExtensionLookup::Image`（枚举值）

```cpp
Image
```

图像。

#### `ExtensionLookup::Audio`（枚举值）

```cpp
Audio
```

音频。

#### `ExtensionLookup::Video`（枚举值）

```cpp
Video
```

视频。

#### `ExtensionLookup::Archive`（枚举值）

```cpp
Archive
```

归档/压缩。

#### `ExtensionLookup::Binary`（枚举值）

```cpp
Binary
```

可执行/目标文件。

#### `ExtensionLookup::ExtensionLookup`（方法）

```cpp
ExtensionLookup()
```

静态类，禁止实例化。

#### `ExtensionLookup::Classify`（方法）

```cpp
static Category Classify(const char* path, SizeType length) noexcept
```

分类路径的扩展名。

- 参数 `path`：路径或文件名。
- 参数 `length`：长度。
- 返回：类别。
#### `ExtensionLookup::CategoryName`（方法）

```cpp
static const char* CategoryName(Category category) noexcept
```

取类别的短名。

- 参数 `category`：类别。
- 返回：静态字符串。
#### `ExtensionLookup::PrefixSum`（方法）

```cpp
static void PrefixSum(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀和扫描：output[i] 为 data[0..i] 之和。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值；length 为 0 时不动作。
#### `ExtensionLookup::DiffArray`（方法）

```cpp
static void DiffArray(const Int32* data, SizeType length, Int32* output) noexcept
```

一阶差分：output[0] = data[0]，其余为 data[i] - data[i-1]。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `ExtensionLookup::RunningMax`（方法）

```cpp
static void RunningMax(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最大值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `ExtensionLookup::RunningMin`（方法）

```cpp
static void RunningMin(const Int32* data, SizeType length, Int32* output) noexcept
```

前缀最小值扫描。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：无返回值。
#### `ExtensionLookup::RangeSumPrefix`（方法）

```cpp
static Int32 RangeSumPrefix(const Int32* prefix, SizeType length, SizeType from, SizeType to) noexcept
```

由前缀和数组求闭区间 [from, to] 的元素和。

- 参数 `prefix`：前缀和数组。
- 参数 `length`：数组长度。
- 参数 `from`：起始下标。
- 参数 `to`：结束下标（含）。
- 返回：区间和；参数越界返回 0。
## ASL/IO/File.h

#### `File`（类型）

```cpp
class File final {
```

类型 `File`：职责与用法见下列公开成员。

#### `File::Exists`（方法）

```cpp
static bool Exists(const String& path) noexcept
```

提供 `Exists` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::GetLength`（方法）

```cpp
static Int64 GetLength(const String& path) noexcept
```

文件字节数；不存在或失败返回 -1

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::GetLastWriteTimeUtc`（方法）

```cpp
static Time::DateTime GetLastWriteTimeUtc(const String& path) noexcept
```

获取 `GetLastWriteTimeUtc` 对应的值；只读，不改变对象状态。

- 参数 `path`：文件或路径字符串。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `File::GetCreationTimeUtc`（方法）

```cpp
static Time::DateTime GetCreationTimeUtc(const String& path) noexcept
```

获取 `GetCreationTimeUtc` 对应的值；只读，不改变对象状态。

- 参数 `path`：文件或路径字符串。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `File::Delete`（方法）

```cpp
static bool Delete(const String& path) noexcept
```

移除 `Delete` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::Copy`（方法）

```cpp
static bool Copy(const String& source, const String& destination, bool overwrite = false) noexcept
```

提供 `Copy` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `overwrite`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::Move`（方法）

```cpp
static bool Move(const String& source, const String& destination, bool overwrite = false) noexcept
```

提供 `Move` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `overwrite`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::ReadAllBytes`（方法）

```cpp
static bool ReadAllBytes(const String& path, Collections::List<Byte>& output)
```

执行 `ReadAllBytes` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::ReadAllBytes`（方法）

```cpp
static Collections::List<Byte> ReadAllBytes(const String& path)
```

读取整个文件；失败返回空数组

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::ReadAllText`（方法）

```cpp
static bool ReadAllText(const String& path, String& output)
```

读取文本（自动识别 UTF-8 / UTF-16 BOM），输出始终是 UTF-8

- 参数 `path`：文件或路径字符串。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::ReadAllText`（方法）

```cpp
static String ReadAllText(const String& path)
```

执行 `ReadAllText` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::ReadAllLines`（方法）

```cpp
static bool ReadAllLines(const String& path, Collections::List<String>& lines)
```

按行拆分（去掉行尾的 \r）

- 参数 `path`：文件或路径字符串。
- 参数 `lines`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::WriteAllBytes`（方法）

```cpp
static bool WriteAllBytes(const String& path, const void* data, SizeType length)
```

执行 `WriteAllBytes` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::WriteAllBytes`（方法）

```cpp
static bool WriteAllBytes(const String& path, const Collections::List<Byte>& data)
```

执行 `WriteAllBytes` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::WriteAllText`（方法）

```cpp
static bool WriteAllText(const String& path, const String& text, bool withBom = false)
```

执行 `WriteAllText` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `withBom`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `File::WriteAllLines`（方法）

```cpp
static bool WriteAllLines(const String& path, const Collections::List<String>& lines, const char* lineEnding = "\n")
```

函数 `WriteAllLines`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 参数 `lines`：输入参数 `lines`。
- 参数 `lineEnding`：输入参数 `lineEnding`。
- 返回：操作结果。
#### `File::AppendAllText`（方法）

```cpp
static bool AppendAllText(const String& path, const String& text)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `path`：文件或路径字符串。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/FileEnums.h

#### `FileAccess`（类型）

```cpp
enum class FileAccess : UInt8 {
```

对应 System.IO.FileAccess：对文件的读写访问权限。

#### `Read`（枚举值）

```cpp
Read = 1
```

枚举值 `Read`。

#### `Write`（枚举值）

```cpp
Write = 2
```

枚举值 `Write`。

#### `ReadWrite`（枚举值）

```cpp
ReadWrite = 3
```

枚举值 `ReadWrite`。

#### `FileMode`（类型）

```cpp
enum class FileMode : UInt8 {
```

对应 System.IO.FileMode：操作系统应如何打开或创建文件。

#### `CreateNew`（枚举值）

```cpp
CreateNew = 1
```

枚举值 `CreateNew`。

#### `Create`（枚举值）

```cpp
Create = 2
```

枚举值 `Create`。

#### `Open`（枚举值）

```cpp
Open = 3
```

枚举值 `Open`。

#### `OpenOrCreate`（枚举值）

```cpp
OpenOrCreate = 4
```

枚举值 `OpenOrCreate`。

#### `Truncate`（枚举值）

```cpp
Truncate = 5
```

枚举值 `Truncate`。

#### `Append`（枚举值）

```cpp
Append = 6
```

枚举值 `Append`。

#### `FileShare`（类型）

```cpp
enum class FileShare : UInt8 {
```

对应 System.IO.FileShare：其它句柄可对同一文件执行的操作。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Read`（枚举值）

```cpp
Read = 1
```

枚举值 `Read`。

#### `Write`（枚举值）

```cpp
Write = 2
```

枚举值 `Write`。

#### `ReadWrite`（枚举值）

```cpp
ReadWrite = 3
```

枚举值 `ReadWrite`。

#### `Delete`（枚举值）

```cpp
Delete = 4
```

枚举值 `Delete`。

#### `Inheritable`（枚举值）

```cpp
Inheritable = 16
```

枚举值 `Inheritable`。

#### `FileOptions`（类型）

```cpp
enum class FileOptions : UInt32 {
```

对应 System.IO.FileOptions：创建 FileStream 时的附加标志（可按位组合）。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `WriteThrough`（枚举值）

```cpp
WriteThrough = 0x80000000u
```

枚举值 `WriteThrough`。

#### `Asynchronous`（枚举值）

```cpp
Asynchronous = 0x40000000u
```

枚举值 `Asynchronous`。

#### `RandomAccess`（枚举值）

```cpp
RandomAccess = 0x10000000u
```

枚举值 `RandomAccess`。

#### `DeleteOnClose`（枚举值）

```cpp
DeleteOnClose = 0x04000000u
```

枚举值 `DeleteOnClose`。

#### `SequentialScan`（枚举值）

```cpp
SequentialScan = 0x08000000u
```

枚举值 `SequentialScan`。

#### `Encrypted`（枚举值）

```cpp
Encrypted = 0x00004000u
```

枚举值 `Encrypted`。

#### `SearchOption`（类型）

```cpp
enum class SearchOption : UInt8 {
```

对应 System.IO.SearchOption：目录枚举是否递归进入子目录。

#### `TopDirectoryOnly`（枚举值）

```cpp
TopDirectoryOnly = 0
```

枚举值 `TopDirectoryOnly`。

#### `AllDirectories`（枚举值）

```cpp
AllDirectories = 1
```

枚举值 `AllDirectories`。

#### `operator`（方法）

```cpp
constexpr FileOptions operator|(FileOptions left, FileOptions right) noexcept
```

按位或组合两个 FileOptions。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：组合后的选项。
#### `HasFlag`（方法）

```cpp
constexpr bool HasFlag(FileOptions value, FileOptions flag) noexcept
```

判断 FileOptions 中是否包含指定标志。

- 参数 `value`：待检测选项。
- 参数 `flag`：目标标志。
- 返回：包含时返回 true。
#### `FileStreamOptions`（类型）

```cpp
struct FileStreamOptions {
```

对应 System.IO.FileStreamOptions：打开 FileStream 时的选项集合。

#### `FileStreamOptions::Mode`（字段）

```cpp
FileMode Mode = FileMode::Open
```

保存 `Mode` 的状态；类型与取值范围见声明。

#### `FileStreamOptions::Access`（字段）

```cpp
FileAccess Access = FileAccess::Read
```

保存 `Access` 的状态；类型与取值范围见声明。

#### `FileStreamOptions::Share`（字段）

```cpp
FileShare Share = FileShare::Read
```

保存 `Share` 的状态；类型与取值范围见声明。

#### `FileStreamOptions::Options`（字段）

```cpp
FileOptions Options = FileOptions::None
```

保存 `Options` 的状态；类型与取值范围见声明。

#### `FileStreamOptions::BufferSize`（字段）

```cpp
Int32 BufferSize = 4096
```

保存 `BufferSize` 的状态；类型与取值范围见声明。

#### `FileStreamOptions::PreallocationSize`（字段）

```cpp
Int64 PreallocationSize
```

保存 `PreallocationSize` 的状态；类型与取值范围见声明。

## ASL/IO/FileExtIs.h

#### `FileExtIs`（类型）

```cpp
class FileExtIs final {
```

扩展名大小写不敏感匹配工具。

#### `FileExtIs::FileExtIs`（方法）

```cpp
FileExtIs()
```

静态类，禁止实例化。

#### `FileExtIs::Match`（方法）

```cpp
static bool Match(StringView path, StringView extension)
```

判断路径扩展名是否与给定扩展名一致（忽略大小写与前导点）。

- 参数 `path`：输入路径。
- 参数 `extension`：目标扩展名，可带前导点。
- 返回：匹配返回 true。
#### `FileExtIs::FixedFromDouble`（方法）

```cpp
static Int32 FixedFromDouble(double value) noexcept
```

把浮点数转为 Q16.16 定点数（截断，损失小数精度）。

- 参数 `value`：浮点值。
- 返回：定点表示。
#### `FileExtIs::FixedToDouble`（方法）

```cpp
static double FixedToDouble(Int32 value) noexcept
```

把 Q16.16 定点数转为浮点数。

- 参数 `value`：定点表示。
- 返回：浮点值。
#### `FileExtIs::FixedMul`（方法）

```cpp
static Int32 FixedMul(Int32 left, Int32 right) noexcept
```

Q16.16 定点乘法（64 位中间量，末端四舍五入）。

- 参数 `left`：左侧定点数。
- 参数 `right`：右侧定点数。
- 返回：乘积定点数。
#### `FileExtIs::FixedDiv`（方法）

```cpp
static Int32 FixedDiv(Int32 left, Int32 right) noexcept
```

Q16.16 定点除法；除数为 0 返回 0。

- 参数 `left`：被除数。
- 参数 `right`：除数。
- 返回：商的定点数。
#### `FileExtIs::FixedSqrt`（方法）

```cpp
static Int32 FixedSqrt(Int32 value) noexcept
```

Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。

- 参数 `value`：非负定点数。
- 返回：平方根定点数；负数返回 0。
## ASL/IO/FileExtensionLower.h

#### `FileExtensionLower`（类型）

```cpp
class FileExtensionLower final {
```

小写扩展名提取工具。

#### `FileExtensionLower::FileExtensionLower`（方法）

```cpp
FileExtensionLower()
```

静态类，禁止实例化。

#### `FileExtensionLower::Extract`（方法）

```cpp
static bool Extract(StringView path, String& extension)
```

提取小写扩展名。

- 参数 `path`：文件路径。
- 参数 `extension`：输出扩展名（不含点，小写）。
- 返回：存在非空扩展名返回 true。
## ASL/IO/FileLock.h

#### `FileLock`（类型）

```cpp
class FileLock final {
```

进程间文件锁。

#### `FileLock::Mode`（类型）

```cpp
enum class Mode : UInt8 {
```

锁模式。

#### `FileLock::Shared`（枚举值）

```cpp
Shared
```

共享锁（多个读者可同时持有）。

#### `FileLock::Exclusive`（枚举值）

```cpp
Exclusive
```

独占锁（写者）。

#### `FileLock::FileLock`（方法）

```cpp
FileLock()
```

构造未持有的锁。

#### `FileLock::~FileLock`（方法）

```cpp
~FileLock()
```

析构时自动解锁并关闭。

#### `FileLock::FileLock`（方法）

```cpp
FileLock(const FileLock&)
```

禁止拷贝。

#### `FileLock::operator`（方法）

```cpp
FileLock& operator=(const FileLock&)
```

禁止拷贝赋值。

#### `FileLock::FileLock`（方法）

```cpp
FileLock(FileLock&& other) noexcept
```

移动构造（转移持有权）。

- 参数 `other`：源对象。
#### `FileLock::operator`（方法）

```cpp
FileLock& operator=(FileLock&& other) noexcept
```

移动赋值（先释放自身）。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `FileLock::TryAcquire`（方法）

```cpp
static bool TryAcquire(const String& path, Mode mode, FileLock& lock, bool createIfMissing = true) noexcept
```

尝试非阻塞加锁。

- 参数 `path`：路径。
- 参数 `mode`：锁模式。
- 参数 `lock`：输出锁对象。
- 参数 `createIfMissing`：文件不存在时是否创建。
- 返回：拿到锁时 true。
#### `FileLock::Acquire`（方法）

```cpp
static bool Acquire(const String& path, Mode mode, FileLock& lock, bool createIfMissing = true) noexcept
```

阻塞加锁（可能长时间等待）。

- 参数 `path`：路径。
- 参数 `mode`：锁模式。
- 参数 `lock`：输出锁对象。
- 参数 `createIfMissing`：文件不存在时是否创建。
- 返回：拿到锁时 true（打开失败时为 false）。
#### `FileLock::IsHeld`（方法）

```cpp
bool IsHeld() const noexcept
```

是否持有锁。

- 返回：持有时 true。
#### `FileLock::Release`（方法）

```cpp
bool Release() noexcept
```

释放锁并关闭文件（幂等）。

- 返回：原本持有锁并成功释放时 true。
## ASL/IO/FileNameOnly.h

#### `FileNameOnly`（类型）

```cpp
class FileNameOnly final {
```

路径末段文件名提取工具。

#### `FileNameOnly::FileNameOnly`（方法）

```cpp
FileNameOnly()
```

静态类，禁止实例化。

#### `FileNameOnly::Extract`（方法）

```cpp
static SizeType Extract(StringView path, String& output)
```

提取路径最后一段（含扩展名），忽略末尾分隔符。

- 参数 `path`：输入路径。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/FileNameStem.h

#### `FileNameStem`（类型）

```cpp
class FileNameStem final {
```

文件名主干提取工具。

#### `FileNameStem::FileNameStem`（方法）

```cpp
FileNameStem()
```

静态类，禁止实例化。

#### `FileNameStem::Extract`（方法）

```cpp
static SizeType Extract(StringView path, String& output)
```

提取路径末段中去掉最后一个扩展名后的主干。

- 参数 `path`：输入路径。
- 参数 `output`：输出主干（先清空）。
- 返回：输出字节数。
## ASL/IO/FileSizeFormat.h

#### `FileSizeFormat`（类型）

```cpp
class FileSizeFormat final {
```

文件大小可读格式化工具内核。

#### `FileSizeFormat::FileSizeFormat`（方法）

```cpp
FileSizeFormat()
```

静态类，禁止实例化。

#### `FileSizeFormat::Format`（方法）

```cpp
static SizeType Format(UInt64 bytes, String& output)
```

按 1024 进制格式化为 B/KiB/MiB/GiB。

- 参数 `bytes`：字节数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/FileSystem.h

#### `GetLastSystemError`（方法）

```cpp
inline Int32 GetLastSystemError() noexcept
```

最近一次系统错误码

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemEntry`（类型）

```cpp
struct FileSystemEntry {
```

文件 / 目录的基本信息

#### `FileSystemEntry::exists`（字段）

```cpp
bool exists = false
```

保存 `exists` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::isDirectory`（字段）

```cpp
bool isDirectory = false
```

保存 `isDirectory` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::size`（字段）

```cpp
Int64 size
```

保存 `size` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::creationTimeUtc`（字段）

```cpp
Time::DateTime creationTimeUtc
```

保存 `creationTimeUtc` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::lastWriteTimeUtc`（字段）

```cpp
Time::DateTime lastWriteTimeUtc
```

保存 `lastWriteTimeUtc` 的状态；类型与取值范围见声明。

#### `FromFileTime`（方法）

```cpp
inline Time::DateTime FromFileTime(const FILETIME& fileTime) noexcept
```

FILETIME（1601-01-01 起，100ns）→ DateTime

- 参数 `fileTime`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FromUnixSeconds`（方法）

```cpp
inline Time::DateTime FromUnixSeconds(Int64 seconds) noexcept
```

time_t（秒）→ DateTime

- 参数 `seconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `QueryEntry`（方法）

```cpp
inline FileSystemEntry QueryEntry(const String& path) noexcept
```

查询路径信息；不存在时 exists == false

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MatchPattern`（方法）

```cpp
inline bool MatchPattern(const char* pattern, const char* text) noexcept
```

通配符匹配：支持 '*' 与 '?'，Windows 上忽略大小写

- 参数 `pattern`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/FileSystemInfo.h

#### `Enumeration::FileAttributes`（别名）

```cpp
using Enumeration::FileAttributes
```

别名 `Enumeration::FileAttributes`：等价于声明中的目标类型。

#### `DriveKind`（类型）

```cpp
enum class DriveKind : UInt8 {
```

类型 `DriveKind`：职责与用法见下列公开成员。

#### `Unknown`（枚举值）

```cpp
Unknown = 0
```

枚举值 `Unknown`。

#### `NoRootDirectory`（枚举值）

```cpp
NoRootDirectory = 1
```

枚举值 `NoRootDirectory`。

#### `Removable`（枚举值）

```cpp
Removable = 2
```

枚举值 `Removable`。

#### `Fixed`（枚举值）

```cpp
Fixed = 3
```

枚举值 `Fixed`。

#### `Network`（枚举值）

```cpp
Network = 4
```

枚举值 `Network`。

#### `CdRom`（枚举值）

```cpp
CdRom = 5
```

枚举值 `CdRom`。

#### `Ram`（枚举值）

```cpp
Ram = 6
```

枚举值 `Ram`。

#### `FileSystemInfo`（类型）

```cpp
class FileSystemInfo {
```

类型 `FileSystemInfo`：职责与用法见下列公开成员。

#### `FileSystemInfo::~FileSystemInfo`（方法）

```cpp
virtual ~FileSystemInfo()
```

提供 `~FileSystemInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::FileSystemInfo`（方法）

```cpp
FileSystemInfo(const FileSystemInfo&)
```

构造 `FileSystemInfo`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const FileSystemInfo&`。
#### `FileSystemInfo::operator`（方法）

```cpp
FileSystemInfo& operator=(const FileSystemInfo&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FileSystemInfo::FileSystemInfo`（方法）

```cpp
FileSystemInfo(FileSystemInfo&&) noexcept
```

构造 `FileSystemInfo`：按参数初始化实例。

- 参数 `arg1`：输入参数 `FileSystemInfo&&`。
#### `FileSystemInfo::operator`（方法）

```cpp
FileSystemInfo& operator=(FileSystemInfo&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FileSystemInfo::FullName`（方法）

```cpp
const String& FullName() const noexcept
```

提供 `FullName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::Name`（方法）

```cpp
String Name() const
```

最后一段名字（文件含扩展名，目录不含）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::Extension`（方法）

```cpp
String Extension() const
```

扩展名（含点）；目录返回空串

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::IsDirectory`（方法）

```cpp
virtual bool IsDirectory() const
```

判断 `IsDirectory` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemInfo::Exists`（方法）

```cpp
bool Exists() const noexcept
```

提供 `Exists` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::Length`（方法）

```cpp
Int64 Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `FileSystemInfo::CreationTimeUtc`（方法）

```cpp
Time::DateTime CreationTimeUtc() const noexcept
```

提供 `CreationTimeUtc` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::LastWriteTimeUtc`（方法）

```cpp
Time::DateTime LastWriteTimeUtc() const noexcept
```

提供 `LastWriteTimeUtc` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::Attributes`（方法）

```cpp
FileAttributes Attributes() const noexcept
```

提供 `Attributes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::Delete`（方法）

```cpp
bool Delete()
```

删除自身（目录必须为空，等价于 .NET 的 FileSystemInfo.Delete）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemInfo::Refresh`（方法）

```cpp
void Refresh() noexcept
```

元数据是即时查询的，Refresh 保留给 .NET 语义对齐

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileInfo`（类型）

```cpp
class FileInfo final : public FileSystemInfo {
```

类型 `FileInfo`：职责与用法见下列公开成员。

#### `FileInfo::FileInfo`（方法）

```cpp
explicit FileInfo(const String& path) : FileSystemInfo(path)
```

提供 `FileInfo` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileInfo::IsDirectory`（方法）

```cpp
bool IsDirectory() const override
```

判断 `IsDirectory` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileInfo::DirectoryName`（方法）

```cpp
String DirectoryName() const
```

所在目录（不存在的路径返回空串）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileInfo::CopyTo`（方法）

```cpp
FileInfo CopyTo(const String& destination, bool overwrite = false) const
```

提供 `CopyTo` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `overwrite`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileInfo::MoveTo`（方法）

```cpp
FileInfo MoveTo(const String& destination)
```

提供 `MoveTo` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileInfo::ReadAllText`（方法）

```cpp
String ReadAllText() const
```

执行 `ReadAllText` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileInfo::WriteAllText`（方法）

```cpp
bool WriteAllText(const String& text) const
```

执行 `WriteAllText` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileInfo::ReadAllBytes`（方法）

```cpp
Collections::List<Byte> ReadAllBytes() const
```

执行 `ReadAllBytes` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileInfo::WriteAllBytes`（方法）

```cpp
bool WriteAllBytes(const Collections::List<Byte>& data) const
```

执行 `WriteAllBytes` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryInfo`（类型）

```cpp
class DirectoryInfo final : public FileSystemInfo {
```

类型 `DirectoryInfo`：职责与用法见下列公开成员。

#### `DirectoryInfo::DirectoryInfo`（方法）

```cpp
explicit DirectoryInfo(const String& path) : FileSystemInfo(path)
```

提供 `DirectoryInfo` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryInfo::IsDirectory`（方法）

```cpp
bool IsDirectory() const override
```

判断 `IsDirectory` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DirectoryInfo::Create`（方法）

```cpp
bool Create() const
```

构造并返回 `Create` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryInfo::Delete`（方法）

```cpp
bool Delete(bool recursive = false) const
```

移除 `Delete` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `recursive`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryInfo::Parent`（方法）

```cpp
DirectoryInfo Parent() const
```

父目录；已经是根目录时返回空路径的 DirectoryInfo

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryInfo::GetFiles`（方法）

```cpp
Collections::List<FileInfo> GetFiles(const String& pattern = String("*")) const
```

获取 `GetFiles` 对应的值；只读，不改变对象状态。

- 参数 `pattern`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `DirectoryInfo::GetDirectories`（方法）

```cpp
Collections::List<DirectoryInfo> GetDirectories( const String& pattern = String("*")) const
```

函数 `GetDirectories`：按参数完成对应操作。

- 参数 `pattern`：输入参数 `pattern`。
- 返回：操作结果。
#### `DirectoryInfo::CreateSubdirectory`（方法）

```cpp
DirectoryInfo CreateSubdirectory(const String& name) const
```

构造并返回 `CreateSubdirectory` 描述的新实例或结果。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DirectoryInfo::MoveTo`（方法）

```cpp
DirectoryInfo MoveTo(const String& destination)
```

提供 `MoveTo` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveInfo`（类型）

```cpp
class DriveInfo {
```

类型 `DriveInfo`：职责与用法见下列公开成员。

#### `DriveInfo::DriveInfo`（方法）

```cpp
explicit DriveInfo(String name) : driveName(std::move(name))
```

提供 `DriveInfo` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveInfo::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveInfo::IsReady`（方法）

```cpp
bool IsReady() const noexcept
```

卷是否就绪（未插卡的可移动盘为 false）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveInfo::Type`（方法）

```cpp
DriveKind Type() const noexcept
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveInfo::TotalSize`（方法）

```cpp
Int64 TotalSize() const noexcept
```

提供 `TotalSize` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DriveInfo::AvailableFreeSpace`（方法）

```cpp
Int64 AvailableFreeSpace() const noexcept
```

提供 `AvailableFreeSpace` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveInfo::DriveFormat`（方法）

```cpp
String DriveFormat() const
```

文件系统格式（NTFS / ext4 …）；取不到返回空串

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DriveInfo::GetDrives`（方法）

```cpp
static Collections::List<DriveInfo> GetDrives()
```

枚举本机所有卷

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/FileSystemWatcher.h

#### `WatcherChangeTypes`（类型）

```cpp
enum class WatcherChangeTypes : Int32 {
```

变更类型（位标志，与 .NET 的 WatcherChangeTypes 对齐）

#### `Created`（枚举值）

```cpp
Created = 1
```

枚举值 `Created`。

#### `Deleted`（枚举值）

```cpp
Deleted = 2
```

枚举值 `Deleted`。

#### `Changed`（枚举值）

```cpp
Changed = 4
```

枚举值 `Changed`。

#### `Renamed`（枚举值）

```cpp
Renamed = 8
```

枚举值 `Renamed`。

#### `All`（枚举值）

```cpp
All = Created | Deleted | Changed | Renamed
```

枚举值 `All`。

#### `operator`（方法）

```cpp
constexpr WatcherChangeTypes operator|(WatcherChangeTypes left, WatcherChangeTypes right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `HasWatchFlag`（方法）

```cpp
constexpr bool HasWatchFlag(WatcherChangeTypes value, WatcherChangeTypes flag) noexcept
```

函数 `HasWatchFlag`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `flag`：输入参数 `flag`。
- 返回：操作结果。
#### `FileSystemWatcherEvent`（类型）

```cpp
struct FileSystemWatcherEvent {
```

一条变更通知

#### `FileSystemWatcherEvent::ChangeType`（字段）

```cpp
WatcherChangeTypes ChangeType = WatcherChangeTypes::Changed
```

保存 `ChangeType` 的状态；类型与取值范围见声明。

#### `FileSystemWatcher`（类型）

```cpp
class FileSystemWatcher {
```

类型 `FileSystemWatcher`：职责与用法见下列公开成员。

#### `FileSystemWatcher::FileSystemWatcher`（方法）

```cpp
explicit FileSystemWatcher(const String& path, const String& pathFilter = String("*.*"))
```

提供 `FileSystemWatcher` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 参数 `pathFilter`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::FileSystemWatcher`（方法）

```cpp
FileSystemWatcher(const FileSystemWatcher&)
```

构造 `FileSystemWatcher`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const FileSystemWatcher&`。
#### `FileSystemWatcher::operator`（方法）

```cpp
FileSystemWatcher& operator=(const FileSystemWatcher&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FileSystemWatcher::~FileSystemWatcher`（方法）

```cpp
~FileSystemWatcher()
```

提供 `~FileSystemWatcher` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::Path`（方法）

```cpp
const String& Path() const noexcept
```

提供 `Path` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::Filter`（方法）

```cpp
const String& Filter() const noexcept
```

提供 `Filter` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::IncludeSubdirectories`（方法）

```cpp
bool IncludeSubdirectories() const noexcept
```

提供 `IncludeSubdirectories` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::NotifyTypes`（方法）

```cpp
WatcherChangeTypes NotifyTypes() const noexcept
```

提供 `NotifyTypes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::SetFilter`（方法）

```cpp
void SetFilter(const String& value)
```

设置 `SetFilter` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::SetIncludeSubdirectories`（方法）

```cpp
void SetIncludeSubdirectories(bool value)
```

设置 `SetIncludeSubdirectories` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::SetNotifyTypes`（方法）

```cpp
void SetNotifyTypes(WatcherChangeTypes value)
```

设置 `SetNotifyTypes` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::SetEnableRaisingEvents`（方法）

```cpp
void SetEnableRaisingEvents(bool enabled)
```

开始/停止监视（对应 EnableRaisingEvents）

- 参数 `enabled`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::EnableRaisingEvents`（方法）

```cpp
bool EnableRaisingEvents() const noexcept
```

提供 `EnableRaisingEvents` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher::WaitForChange`（方法）

```cpp
bool WaitForChange(FileSystemWatcherEvent& event, Int32 millisecondsTimeout = -1)
```

等待一条变更；超时返回 false

#### `FileSystemWatcher::PendingCount`（方法）

```cpp
SizeType PendingCount() const
```

已排队但尚未取走的条数

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToWidePath`（方法）

```cpp
inline std::wstring ToWidePath(const String& text)
```

执行 `ToWidePath` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FromWidePath`（方法）

```cpp
inline String FromWidePath(const wchar_t* text, SizeType characters)
```

从输入构造或解析出 `FromWidePath` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `characters`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemWatcher`（方法）

```cpp
inline FileSystemWatcher::FileSystemWatcher(const String& path, const String& pathFilter) : directory(path) , filter(pathFilter)
```

函数 `FileSystemWatcher`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 参数 `pathFilter`：输入参数 `pathFilter`。
- 返回：操作结果。
#### `~FileSystemWatcher`（方法）

```cpp
inline FileSystemWatcher::~FileSystemWatcher()
```

函数 `~FileSystemWatcher`：按参数完成对应操作。

- 返回：操作结果。
#### `SetEnableRaisingEvents`（方法）

```cpp
inline void FileSystemWatcher::SetEnableRaisingEvents(bool enabled)
```

函数 `SetEnableRaisingEvents`：按参数完成对应操作。

- 参数 `enabled`：输入参数 `enabled`。
- 返回：操作结果。
#### `WorkerLoop`（方法）

```cpp
inline void FileSystemWatcher::WorkerLoop()
```

函数 `WorkerLoop`：按参数完成对应操作。

- 返回：操作结果。
#### `WaitForChange`（方法）

```cpp
inline bool FileSystemWatcher::WaitForChange(FileSystemWatcherEvent& event, Int32 millisecondsTimeout)
```

函数 `WaitForChange`：按参数完成对应操作。

- 参数 `event`：输入参数 `event`。
- 参数 `millisecondsTimeout`：输入参数 `millisecondsTimeout`。
- 返回：操作结果。
#### `PendingCount`（方法）

```cpp
inline SizeType FileSystemWatcher::PendingCount() const
```

函数 `PendingCount`：按参数完成对应操作。

- 返回：操作结果。
#### `FileSystemWatcher`（方法）

```cpp
inline FileSystemWatcher::FileSystemWatcher(const String& path, const String& pathFilter) : directory(path) , filter(pathFilter)
```

函数 `FileSystemWatcher`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 参数 `pathFilter`：输入参数 `pathFilter`。
- 返回：操作结果。
#### `~FileSystemWatcher`（方法）

```cpp
inline FileSystemWatcher::~FileSystemWatcher()
```

函数 `~FileSystemWatcher`：按参数完成对应操作。

- 返回：操作结果。
#### `SetEnableRaisingEvents`（方法）

```cpp
inline void FileSystemWatcher::SetEnableRaisingEvents(bool enabled)
```

函数 `SetEnableRaisingEvents`：按参数完成对应操作。

- 参数 `enabled`：输入参数 `enabled`。
- 返回：操作结果。
#### `WorkerLoop`（方法）

```cpp
inline void FileSystemWatcher::WorkerLoop()
```

函数 `WorkerLoop`：按参数完成对应操作。

- 返回：操作结果。
#### `WaitForChange`（方法）

```cpp
inline bool FileSystemWatcher::WaitForChange(FileSystemWatcherEvent& event, Int32 millisecondsTimeout)
```

函数 `WaitForChange`：按参数完成对应操作。

- 参数 `event`：输入参数 `event`。
- 参数 `millisecondsTimeout`：输入参数 `millisecondsTimeout`。
- 返回：操作结果。
#### `PendingCount`（方法）

```cpp
inline SizeType FileSystemWatcher::PendingCount() const
```

函数 `PendingCount`：按参数完成对应操作。

- 返回：操作结果。
## ASL/IO/IO.h

#### `ByteSizeFormat`（类型）

```cpp
class ByteSizeFormat final {
```

字节数量与人类可读单位的互转工具。

#### `ByteSizeFormat::ByteSizeFormat`（方法）

```cpp
ByteSizeFormat()
```

静态类，禁止实例化。

#### `ByteSizeFormat::Format`（方法）

```cpp
static SizeType Format(UInt64 bytes, String& output)
```

把字节数格式化为 B/KB/MB/GB/TB 文本（保留一位小数）。

- 参数 `bytes`：字节数。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `ByteSizeFormat::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt64& output) noexcept
```

解析带可选单位的字节量文本。

- 参数 `text`：如 "512"、"1.5 KB"、"2 MiB"。
- 参数 `output`：成功时写入字节数；失败保持不变。
- 返回：合法且无溢出返回 true。
#### `ByteSizeFormat::ParseUnit`（方法）

```cpp
static bool ParseUnit(StringView unit, UInt64& scale) noexcept
```

解析字节单位后缀并给出 1024 进制倍率。

- 参数 `unit`：单位文本（忽略大小写与末尾 i）。
- 参数 `scale`：成功时写入倍率。
- 返回：识别成功返回 true；空串视为 B。
#### `FileNameSanitize`（类型）

```cpp
class FileNameSanitize final {
```

跨平台文件名净化工具（不作文件系统存在性检查）。

#### `FileNameSanitize::FileNameSanitize`（方法）

```cpp
FileNameSanitize()
```

静态类，禁止实例化。

#### `FileNameSanitize::Sanitize`（方法）

```cpp
static SizeType Sanitize(StringView name, String& output, bool windows = true, SizeType maxLength = 255)
```

净化文件名或单段路径。

- 参数 `name`：原始名称。
- 参数 `output`：输出字符串（先清空）。
- 参数 `windows`：是否额外替换 Windows 禁用字符并规避保留名。
- 参数 `maxLength`：最大字节数；0 表示不限制。
- 返回：输出字节数。
#### `FileNameSanitize::IsReserved`（方法）

```cpp
static bool IsReserved(StringView name) noexcept
```

判断名称是否为 Windows 保留设备名（大小写不敏感，忽略扩展名）。

- 参数 `name`：文件名。
- 返回：属于 CON/PRN/AUX/NUL/COM1-9/LPT1-9 返回 true。
#### `PathNormalize`（类型）

```cpp
class PathNormalize final {
```

POSIX 风格词法路径规范化与组成部分提取工具。

#### `PathNormalize::PathNormalize`（方法）

```cpp
PathNormalize()
```

静态类，禁止实例化。

#### `PathNormalize::IsAbsolute`（方法）

```cpp
static bool IsAbsolute(StringView path) noexcept
```

判断路径是否以分隔符开头（绝对路径）。

- 参数 `path`：路径文本。
- 返回：以 '/' 或 '\\' 开头返回 true。
#### `PathNormalize::Normalize`（方法）

```cpp
static SizeType Normalize(StringView path, String& output)
```

规范化路径文本（'\\' 视为分隔符，输出统一用 '/'）。

- 参数 `path`：原始路径。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `PathNormalize::FileName`（方法）

```cpp
static StringView FileName(StringView path) noexcept
```

提取最后一个分隔符之后的文件名词。

- 参数 `path`：路径文本。
- 返回：文件名视图；尾部为分隔符或空路径时为空。
#### `PathNormalize::Extension`（方法）

```cpp
static StringView Extension(StringView path) noexcept
```

提取文件名最后一个点开始的扩展名（含点）。

- 参数 `path`：路径文本。
- 返回：扩展名视图；无扩展名或以点开头的隐藏文件返回空。
#### `PathTree`（类型）

```cpp
class PathTree final {
```

路径层级、父路径与祖先关系词法工具。

#### `PathTree::PathTree`（方法）

```cpp
PathTree()
```

静态类，禁止实例化。

#### `PathTree::Depth`（方法）

```cpp
static SizeType Depth(StringView path) noexcept
```

统计路径中的有效段数（忽略分隔符与点段）。

- 参数 `path`：路径文本。
- 返回：段数；根路径返回 0。
#### `PathTree::Parent`（方法）

```cpp
static SizeType Parent(StringView path, String& output)
```

提取父路径（词法，不检查文件系统）。

- 参数 `path`：路径文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：父路径字节数；根路径返回 "/"，无父段返回 "."。
#### `PathTree::CommonAncestor`（方法）

```cpp
static SizeType CommonAncestor(StringView left, StringView right, String& output)
```

计算两条路径的最长公共祖先段。

- 参数 `left`：第一条路径。
- 参数 `right`：第二条路径。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：祖先路径字节数；无公共段返回 "/" 或 "."。
#### `PathTree::IsWithin`（方法）

```cpp
static bool IsWithin(StringView ancestor, StringView path) noexcept
```

判断 path 是否在 ancestor 之下（按完整段匹配）。

- 参数 `ancestor`：祖先路径。
- 参数 `path`：待检查路径。
- 返回：path 的段序列以 ancestor 开头返回 true；根祖先匹配任意路径。
#### `FileNameHash`（类型）

```cpp
class FileNameHash final {
```

文件名的稳定哈希与等价判定。

- 说明：目录索引常需要"文件名 → 桶"的映射；这里把 ASCII 大写折叠为小写后 做 FNV-1a，保证大小写不同的同名文件命中同一个桶。
#### `FileNameHash::FileNameHash`（方法）

```cpp
FileNameHash()
```

静态类，禁止实例化。

#### `FileNameHash::Hash`（方法）

```cpp
static UInt64 Hash(StringView name, bool ignoreCase = true) noexcept
```

计算文件名哈希。

- 参数 `name`：文件名。
- 参数 `ignoreCase`：是否忽略 ASCII 大小写。
- 返回：64 位哈希。
#### `FileNameHash::Equals`（方法）

```cpp
static bool Equals(StringView left, StringView right, bool ignoreCase = true) noexcept
```

比较两个文件名（可选忽略大小写）。

- 参数 `left`：左文件名。
- 参数 `right`：右文件名。
- 参数 `ignoreCase`：是否忽略大小写。
- 返回：相同返回 true。
#### `FileNameHash::Bucket`（方法）

```cpp
static SizeType Bucket(StringView name, SizeType bucketCount) noexcept
```

映射到桶下标。

- 参数 `name`：文件名。
- 参数 `bucketCount`：桶数（2 的幂）。
- 返回：桶下标。
#### `FileNameHash::Extension`（方法）

```cpp
static StringView Extension(StringView name) noexcept
```

取扩展名（含点，大小写保留）。

- 参数 `name`：文件名。
- 返回：扩展名视图；无扩展名返回空视图。
#### `PathCompare`（类型）

```cpp
class PathCompare final {
```

路径比较（大小写不敏感、分隔符归一）。

- 说明：Windows 路径常见反斜杠与正斜杠混用、盘符大小写不一； 比较时把 '\\' 视为 '/'、字母折叠为小写，避免先规范化再比较的分配。
#### `PathCompare::PathCompare`（方法）

```cpp
PathCompare()
```

静态类，禁止实例化。

#### `PathCompare::Equals`（方法）

```cpp
static bool Equals(StringView left, StringView right) noexcept
```

比较两个路径是否等价。

- 参数 `left`：左路径。
- 参数 `right`：右路径。
- 返回：等价返回 true。
#### `PathCompare::Hash`（方法）

```cpp
static UInt64 Hash(StringView path) noexcept
```

路径哈希（与 Equals 一致的等价类）。

- 参数 `path`：路径。
- 返回：64 位哈希。
#### `PathCompare::Compare`（方法）

```cpp
static int Compare(StringView left, StringView right) noexcept
```

比较两个路径的字典序（按归一化字符）。

- 参数 `left`：左路径。
- 参数 `right`：右路径。
- 返回：左小返回 -1，相等返回 0，左大返回 1。
## ASL/IO/LineAccumulator.h

#### `LineAccumulator`（类型）

```cpp
class LineAccumulator final {
```

分块输入行累加器。

#### `LineAccumulator::LineAccumulator`（方法）

```cpp
LineAccumulator()
```

构造空累加器。

#### `LineAccumulator::Feed`（方法）

```cpp
SizeType Feed(StringView chunk, Collections::List<String>& lines)
```

喂入一段字节，提取其中完整行。

- 参数 `chunk`：输入字节。
- 参数 `lines`：输出行列表（先清空，不含换行符）。
- 返回：输出完整行数。
#### `LineAccumulator::Flush`（方法）

```cpp
bool Flush(String& last)
```

取出尚未换行的残留文本。

- 参数 `last`：输出残留文本（先清空）。
- 返回：残留非空返回 true。
#### `LineAccumulator::HasPending`（方法）

```cpp
bool HasPending() const noexcept
```

是否存在未完成行。

- 返回：有残留返回 true。
#### `LineAccumulator::Reset`（方法）

```cpp
void Reset() noexcept
```

清空状态。

## ASL/IO/LineEndingKernels.h

#### `LineEndingKernels`（类型）

```cpp
class LineEndingKernels final {
```

换行风格检测与转换内核工具。

#### `LineEndingKernels::LineEndingKernels`（方法）

```cpp
LineEndingKernels()
```

静态类，禁止实例化。

#### `LineEndingKernels::Detect`（方法）

```cpp
static UInt8 Detect(StringView text) noexcept
```

检测文本换行风格。

- 参数 `text`：输入文本。
- 返回：0 无换行、1 LF、2 CRLF、3 CR；多风格时 CRLF 优先。
#### `LineEndingKernels::ToLf`（方法）

```cpp
static SizeType ToLf(StringView text, String& output)
```

把所有换行统一为 LF。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LineEndingKernels::ToCrlf`（方法）

```cpp
static SizeType ToCrlf(StringView text, String& output)
```

把所有换行统一为 CRLF。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LineEndingKernels::CountBreaks`（方法）

```cpp
static SizeType CountBreaks(StringView text) noexcept
```

统计换行中断序列数量。

- 参数 `text`：输入文本。
- 返回：换行数量。
#### `LineEndingKernels::HasMixedEndings`（方法）

```cpp
static bool HasMixedEndings(StringView text) noexcept
```

判断文本是否混用多种换行风格。

- 参数 `text`：输入文本。
- 返回：混用返回 true。
## ASL/IO/LineEndingNormalize.h

#### `LineEndingNormalize`（类型）

```cpp
class LineEndingNormalize final {
```

换行风格归一化工具。

#### `LineEndingNormalize::LineEndingNormalize`（方法）

```cpp
LineEndingNormalize()
```

静态类，禁止实例化。

#### `LineEndingNormalize::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

将 CRLF 与裸 CR 统一转换为 LF。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/LineEndingStyle.h

#### `LineEndingCounts`（类型）

```cpp
struct LineEndingCounts {
```

行尾计数。

#### `LineEndingCounts::Lf`（字段）

```cpp
SizeType Lf
```

单独 LF 数量。

#### `LineEndingCounts::Crlf`（字段）

```cpp
SizeType Crlf
```

CRLF 数量。

#### `LineEndingCounts::Cr`（字段）

```cpp
SizeType Cr
```

单独 CR 数量。

#### `LineEndingStyle`（类型）

```cpp
class LineEndingStyle final {
```

行尾风格检测工具。

#### `LineEndingStyle::LineEndingStyle`（方法）

```cpp
LineEndingStyle()
```

静态类，禁止实例化。

#### `LineEndingStyle::Detect`（方法）

```cpp
static void Detect(StringView text, LineEndingCounts& counts, String& dominant)
```

统计行尾并给出主导风格。

- 参数 `text`：输入文本。
- 参数 `counts`：输出计数（先清零）。
- 参数 `dominant`：输出 "lf"、"crlf"、"cr" 或 "none"。
## ASL/IO/LineFeedKernels.h

#### `LineFeedKernels`（类型）

```cpp
class LineFeedKernels final {
```

换行风格统一与统计内核内核。

#### `LineFeedKernels::LineFeedKernels`（方法）

```cpp
LineFeedKernels()
```

静态类，禁止实例化。

#### `LineFeedKernels::ToLf`（方法）

```cpp
static SizeType ToLf(StringView text, String& output)
```

将 CRLF 与 CR 统一转换为 LF。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LineFeedKernels::ToCrLf`（方法）

```cpp
static SizeType ToCrLf(StringView text, String& output)
```

将孤立 LF 或 CR 统一转换为 CRLF。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `LineFeedKernels::CountStyles`（方法）

```cpp
static void CountStyles(StringView text, SizeType& crlf, SizeType& lf, SizeType& cr)
```

分别统计 CRLF、LF 与 CR 换行数量。

- 参数 `text`：输入文本。
- 参数 `crlf`：输出 CRLF 数。
- 参数 `lf`：输出孤立 LF 数。
- 参数 `cr`：输出孤立 CR 数。
- 返回：无返回值。
## ASL/IO/LinePrefix.h

#### `LinePrefix`（类型）

```cpp
class LinePrefix final {
```

行前缀添加工具。

#### `LinePrefix::LinePrefix`（方法）

```cpp
LinePrefix()
```

静态类，禁止实例化。

#### `LinePrefix::Apply`（方法）

```cpp
static SizeType Apply(StringView text, StringView prefix, String& output)
```

给每行文本加前缀。

- 参数 `text`：输入文本。
- 参数 `prefix`：前缀。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/LineTail.h

#### `LineTail`（类型）

```cpp
class LineTail final {
```

流式行尾追踪器：在任意切分的数据块上增量识别以 '\n' 或 "\r\n" 分隔的行， 仅保留最近 `capacity` 行（不含行尾换行符），并统计累计出现的行数。 末尾不带换行的残缺行同样计为一行，并在 `Lines` 中返回。

- 说明：所有对外方法均非线程安全。 大块输入按「查找换行符 + 整段追加」处理，不逐字符拷贝。 `capacity` 为 0 时不保留任何行，但 `TotalLinesSeen` 仍持续计数。
#### `LineTail::LineTail`（方法）

```cpp
explicit LineTail(SizeType capacity) : capacity(capacity) , finishedCount(0)
```

构造一个最多保留 行的追踪器。

- 参数 `capacity`：保留窗口大小；0 表示不保留任何行但仍统计行数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LineTail::Feed`（方法）

```cpp
void Feed(StringView chunk)
```

喂入一块数据；切分位置任意，可跨块拼接行内容与 CRLF。

- 参数 `chunk`：输入数据视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LineTail::Lines`（方法）

```cpp
Collections::List<String> Lines() const
```

返回最近 `capacity` 行，按时间先后排列，且不含行尾换行符。

- 返回：行的列表；`capacity` 为 0 或无输入时为空。
#### `LineTail::TotalLinesSeen`（方法）

```cpp
SizeType TotalLinesSeen() const noexcept
```

返回累计收尾的行数，外加当前残缺行（若非空）所代表的一条。

- 返回：累计行数。
#### `LineTail::Clear`（方法）

```cpp
void Clear() noexcept
```

清空保留的行、残缺行与累计计数，使对象回到初始状态。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/NumberedLines.h

#### `NumberedLines`（类型）

```cpp
class NumberedLines final {
```

行号前缀格式化工具。

#### `NumberedLines::NumberedLines`（方法）

```cpp
NumberedLines()
```

静态类，禁止实例化。

#### `NumberedLines::CountLines`（方法）

```cpp
static SizeType CountLines(StringView text) noexcept
```

统计文本行数。

- 参数 `text`：输入文本。
- 返回：行数。
#### `NumberedLines::LineNumberWidth`（方法）

```cpp
static SizeType LineNumberWidth(SizeType lineCount) noexcept
```

返回给定最大行号的十进制位数。

- 参数 `lineCount`：行数。
- 返回：位数（至少 1）。
#### `NumberedLines::FormatLine`（方法）

```cpp
static SizeType FormatLine(UInt32 lineNumber, StringView content, SizeType width, String& output)
```

格式化单行行号前缀。

- 参数 `lineNumber`：行号。
- 参数 `content`：行内容。
- 参数 `width`：行号最小宽度。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `NumberedLines::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output, SizeType startLine = 1, SizeType width = 0)
```

为多行文本添加行号前缀。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 参数 `startLine`：起始行号。
- 参数 `width`：行号最小宽度，0 表示自动。
- 返回：输出字节数。
## ASL/IO/ParentSegment.h

#### `ParentSegment`（类型）

```cpp
class ParentSegment final {
```

父路径提取工具。

#### `ParentSegment::ParentSegment`（方法）

```cpp
ParentSegment()
```

静态类，禁止实例化。

#### `ParentSegment::Extract`（方法）

```cpp
static bool Extract(StringView path, String& output)
```

提取去除最后一段后的父路径，保留原有分隔符。

- 参数 `path`：输入路径。
- 参数 `output`：输出父路径（先清空）。
- 返回：存在父路径返回 true，根段或无分隔符返回 false。
## ASL/IO/Path.h

#### `NativePath`（别名）

```cpp
using NativePath = std::wstring
```

别名 `NativePath`：等价于声明中的目标类型。

#### `Utf8ToWide`（方法）

```cpp
inline std::wstring Utf8ToWide(const char* text, SizeType length)
```

UTF-8 → UTF-16；失败返回空串

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WideToUtf8`（方法）

```cpp
inline String WideToUtf8(const wchar_t* text, SizeType length)
```

UTF-16 → UTF-8

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToNativePath`（方法）

```cpp
inline NativePath ToNativePath(const String& path)
```

执行 `ToNativePath` 定义的操作；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FromNativePath`（方法）

```cpp
inline String FromNativePath(const std::wstring& path)
```

从输入构造或解析出 `FromNativePath` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NativePath`（别名）

```cpp
using NativePath = std::string
```

别名 `NativePath`：等价于声明中的目标类型。

#### `ToNativePath`（方法）

```cpp
inline NativePath ToNativePath(const String& path)
```

执行 `ToNativePath` 定义的操作；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FromNativePath`（方法）

```cpp
inline String FromNativePath(const NativePath& path)
```

从输入构造或解析出 `FromNativePath` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path`（类型）

```cpp
class Path final {
```

类型 `Path`：职责与用法见下列公开成员。

#### `Path::DirectorySeparator`（方法）

```cpp
static constexpr char DirectorySeparator() noexcept
```

平台首选分隔符

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::AltDirectorySeparator`（方法）

```cpp
static constexpr char AltDirectorySeparator() noexcept
```

提供 `AltDirectorySeparator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::VolumeSeparator`（方法）

```cpp
static constexpr char VolumeSeparator() noexcept
```

提供 `VolumeSeparator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::IsSeparator`（方法）

```cpp
static constexpr bool IsSeparator(char character) noexcept
```

是否为路径分隔符（Windows 同时接受两种）

- 参数 `character`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::Combine`（方法）

```cpp
static String Combine(const String& left, const String& right)
```

拼接两段路径；第二段是绝对路径时直接返回第二段

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::Combine`（方法）

```cpp
static String Combine(const String& first, const String& second, const String& third)
```

把另一个对象的内容合并进当前对象；冲突处理见实现。

- 参数 `first`：其类型与用途由方法签名决定。
- 参数 `second`：其类型与用途由方法签名决定。
- 参数 `third`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::GetFileName`（方法）

```cpp
static String GetFileName(const String& path)
```

最后一个分隔符之后的部分

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::GetFileName`（方法）

```cpp
static String GetFileName(const char* data, SizeType length)
```

取文件名部分（指针 + 长度，直接切片，只分配结果）。

- 参数 `data`：路径起始位置。
- 参数 `length`：路径长度。
- 返回：文件名；路径以分隔符结尾时为空串。
#### `Path::GetFileName`（方法）

```cpp
static String GetFileName(const char* path)
```

取文件名部分（C 字符串版，不构造输入串）。

- 参数 `path`：路径。
- 返回：文件名。
#### `Path::GetFileName`（方法）

```cpp
static String GetFileName(StringView path)
```

GetFileName（视图版，零拷贝）。

- 参数 `path`：路径视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::GetDirectoryName`（方法）

```cpp
static String GetDirectoryName(const String& path)
```

去掉文件名后的目录；没有目录部分时返回空串

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::GetDirectoryName`（方法）

```cpp
static String GetDirectoryName(const char* data, SizeType length)
```

取目录部分（指针 + 长度，直接切片）。

- 参数 `data`：路径起始位置。
- 参数 `length`：路径长度。
- 返回：目录；没有目录部分时返回空串。
#### `Path::GetDirectoryName`（方法）

```cpp
static String GetDirectoryName(const char* path)
```

取目录部分（C 字符串版）。

- 参数 `path`：路径。
- 返回：目录。
#### `Path::GetDirectoryName`（方法）

```cpp
static String GetDirectoryName(StringView path)
```

GetDirectoryName（视图版，零拷贝）。

- 参数 `path`：路径视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::GetExtension`（方法）

```cpp
static String GetExtension(const String& path)
```

扩展名（含前导点）；没有扩展名返回空串

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::GetExtension`（方法）

```cpp
static String GetExtension(const char* data, SizeType length)
```

取扩展名（指针 + 长度；不再先切出文件名再切扩展名）。

- 参数 `data`：路径起始位置。
- 参数 `length`：路径长度。
- 返回：扩展名（含点号）；没有时返回空串。
#### `Path::GetExtension`（方法）

```cpp
static String GetExtension(const char* path)
```

取扩展名（C 字符串版）。

- 参数 `path`：路径。
- 返回：扩展名。
#### `Path::GetExtension`（方法）

```cpp
static String GetExtension(StringView path)
```

GetExtension（视图版，零拷贝）。

- 参数 `path`：路径视图。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Path::HasExtension`（方法）

```cpp
static bool HasExtension(const String& path)
```

判断当前对象是否具有 `HasExtension` 描述的特征或成员。

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::HasExtension`（方法）

```cpp
static bool HasExtension(const char* data, SizeType length) noexcept
```

是否带扩展名（指针版，不分配任何缓冲区）。

- 参数 `data`：路径起始位置。
- 参数 `length`：路径长度。
- 返回：带扩展名时为 true。
#### `Path::HasExtension`（方法）

```cpp
static bool HasExtension(const char* path) noexcept
```

是否带扩展名（C 字符串版，零分配）。

- 参数 `path`：路径。
- 返回：带扩展名时为 true。
#### `Path::HasExtension`（方法）

```cpp
static bool HasExtension(StringView path) noexcept
```

是否带扩展名（视图版，零分配）。

- 参数 `path`：路径视图。
- 返回：带扩展名时为 true。
#### `Path::GetFileNameWithoutExtension`（方法）

```cpp
static String GetFileNameWithoutExtension(const String& path)
```

不含扩展名的文件名

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::GetFileNameWithoutExtension`（方法）

```cpp
static String GetFileNameWithoutExtension(const char* data, SizeType length)
```

取不含扩展名的文件名（指针 + 长度，一次扫描）。

- 参数 `data`：路径起始位置。
- 参数 `length`：路径长度。
- 返回：文件名（无扩展名）。
#### `Path::GetFileNameWithoutExtension`（方法）

```cpp
static String GetFileNameWithoutExtension(const char* path)
```

取不含扩展名的文件名（C 字符串版）。

- 参数 `path`：路径。
- 返回：文件名（无扩展名）。
#### `Path::GetFileNameWithoutExtension`（方法）

```cpp
static String GetFileNameWithoutExtension(StringView path)
```

取不含扩展名的文件名（视图版，零拷贝）。

- 参数 `path`：路径视图。
- 返回：文件名（无扩展名）。
#### `Path::ChangeExtension`（方法）

```cpp
static String ChangeExtension(const String& path, const String& extension)
```

替换扩展名；extension 需自带点号，可为空串（表示去掉扩展名）

- 参数 `path`：文件或路径字符串。
- 参数 `extension`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::GetPathRoot`（方法）

```cpp
static String GetPathRoot(const String& path)
```

路径根：Windows 返回 "C:\" 或 "\\"，POSIX 返回 "/"；相对路径返回空串

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::IsPathRooted`（方法）

```cpp
static bool IsPathRooted(const String& path)
```

判断 `IsPathRooted` 描述的条件是否成立。

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::IsAbsolute`（方法）

```cpp
static bool IsAbsolute(const String& path)
```

判断 `IsAbsolute` 描述的条件是否成立。

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::Normalize`（方法）

```cpp
static String Normalize(const String& path)
```

消掉 "." 与 ".."，合并重复分隔符；保留根与结尾分隔符

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::GetFullPath`（方法）

```cpp
static String GetFullPath(const String& path)
```

转为绝对路径（基于当前工作目录），并规整化

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::GetTempPath`（方法）

```cpp
static String GetTempPath()
```

系统临时目录（带结尾分隔符）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::GetTempFileName`（方法）

```cpp
static String GetTempFileName()
```

生成一个不存在的临时文件路径（不创建文件）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::GetCurrentDirectory`（方法）

```cpp
static String GetCurrentDirectory()
```

当前工作目录

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Path::SetCurrentDirectory`（方法）

```cpp
static bool SetCurrentDirectory(const String& path)
```

切换工作目录

- 参数 `path`：文件或路径字符串。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GetCurrentDirectory`（方法）

```cpp
inline String Path::GetCurrentDirectory()
```

函数 `GetCurrentDirectory`：按参数完成对应操作。

- 返回：操作结果。
#### `SetCurrentDirectory`（方法）

```cpp
inline bool Path::SetCurrentDirectory(const String& path)
```

函数 `SetCurrentDirectory`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
#### `GetTempPath`（方法）

```cpp
inline String Path::GetTempPath()
```

函数 `GetTempPath`：按参数完成对应操作。

- 返回：操作结果。
#### `GetTempFileName`（方法）

```cpp
inline String Path::GetTempFileName()
```

函数 `GetTempFileName`：按参数完成对应操作。

- 返回：操作结果。
#### `GetFullPath`（方法）

```cpp
inline String Path::GetFullPath(const String& path)
```

函数 `GetFullPath`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
## ASL/IO/PathCommonRoot.h

#### `PathCommonRoot`（类型）

```cpp
class PathCommonRoot final {
```

路径公共根提取工具。

#### `PathCommonRoot::PathCommonRoot`（方法）

```cpp
PathCommonRoot()
```

静态类，禁止实例化。

#### `PathCommonRoot::CommonRoot`（方法）

```cpp
static SizeType CommonRoot(StringView left, StringView right, String& output)
```

求两条路径的按段公共根。

- 参数 `left`：左路径。
- 参数 `right`：右路径。
- 参数 `output`：输出公共根（先清空）。
- 返回：输出字节数；无公共段返回 0。
## ASL/IO/PathDepth.h

#### `PathDepth`（类型）

```cpp
class PathDepth final {
```

路径层级深度工具。

#### `PathDepth::PathDepth`（方法）

```cpp
PathDepth()
```

静态类，禁止实例化。

#### `PathDepth::Count`（方法）

```cpp
static SizeType Count(StringView path)
```

统计路径中的有效层级数，忽略空段与单点段。

- 参数 `path`：路径文本，斜杠与反斜杠均视为分隔符。
- 返回：有效路径段个数。
## ASL/IO/PathDepthLite.h

#### `PathDepthLite`（类型）

```cpp
class PathDepthLite final {
```

统计路径分隔层级工具。

#### `PathDepthLite::PathDepthLite`（方法）

```cpp
PathDepthLite()
```

静态类，禁止实例化。

#### `PathDepthLite::Apply`（方法）

```cpp
static SizeType Apply(StringView path) noexcept
```

统计路径中的目录层级数（忽略首尾斜杠）。

- 参数 `path`：输入路径。
- 返回：层级数。
#### `PathDepthLite::IsRooted`（方法）

```cpp
static bool IsRooted(StringView path) noexcept
```

判定路径是否为根路径。

- 参数 `path`：输入路径。
- 返回：以分隔符开头返回 true。
#### `PathDepthLite::SeparatorCount`（方法）

```cpp
static SizeType SeparatorCount(StringView path) noexcept
```

统计路径分隔符个数。

- 参数 `path`：输入路径。
- 返回：分隔符数量。
#### `PathDepthLite::Parent`（方法）

```cpp
static StringView Parent(StringView path) noexcept
```

取父目录视图（零拷贝，不含末尾分隔符）。

- 参数 `path`：输入路径。
- 返回：父目录视图。
## ASL/IO/PathExtension.h

#### `PathExtension`（类型）

```cpp
class PathExtension final {
```

路径扩展名提取工具。

#### `PathExtension::PathExtension`（方法）

```cpp
PathExtension()
```

静态类，禁止实例化。

#### `PathExtension::Extract`（方法）

```cpp
static bool Extract(StringView path, String& output)
```

提取路径末段最后一个点之后的扩展名（不含点），忽略点文件。

- 参数 `path`：输入路径。
- 参数 `output`：输出扩展名（先清空）。
- 返回：存在非空扩展名返回 true。
## ASL/IO/PathGlobOps.h

#### `PathGlobOps`（类型）

```cpp
class PathGlobOps final {
```

路径 glob 星号方括号匹配工具。

#### `PathGlobOps::PathGlobOps`（方法）

```cpp
PathGlobOps()
```

静态类，禁止实例化。

#### `PathGlobOps::MatchBracket`（方法）

```cpp
static bool MatchBracket(StringView pattern, SizeType& p, char ch, bool& matched) noexcept
```

解析字符类 [...] 并返回是否命中；p 指向 [ 之后。

- 参数 `pattern`：完整模式。
- 参数 `p`：当前下标（读取后前移过 ]）。
- 参数 `ch`：待匹配字符。
- 参数 `matched`：输出是否命中。
- 返回：字符类闭合返回 true。
#### `PathGlobOps::Match`（方法）

```cpp
static bool Match(StringView pattern, StringView text) noexcept
```

路径通配符匹配：* 不跨 /，** 跨目录，? 单字符，[abc] 字符类。

- 参数 `pattern`：模式。
- 参数 `text`：路径。
- 返回：匹配返回 true。
#### `PathGlobOps::HasWildcard`（方法）

```cpp
static bool HasWildcard(StringView pattern) noexcept
```

判断模式是否含通配符。

- 参数 `pattern`：模式。
- 返回：含 * ? [ 返回 true。
## ASL/IO/PathIsAbsoluteLite.h

#### `PathIsAbsoluteLite`（类型）

```cpp
class PathIsAbsoluteLite final {
```

绝对路径判定工具。

#### `PathIsAbsoluteLite::PathIsAbsoluteLite`（方法）

```cpp
PathIsAbsoluteLite()
```

静态类，禁止实例化。

#### `PathIsAbsoluteLite::IsAbsolute`（方法）

```cpp
static bool IsAbsolute(StringView path)
```

判断路径是否以分隔符或盘符加分隔符开头。

- 参数 `path`：输入路径。
- 返回：为绝对路径返回 true。
## ASL/IO/PathLeaf.h

#### `PathLeaf`（类型）

```cpp
class PathLeaf final {
```

提取路径最后一段工具。

#### `PathLeaf::PathLeaf`（方法）

```cpp
PathLeaf()
```

静态类，禁止实例化。

#### `PathLeaf::Apply`（方法）

```cpp
static StringView Apply(StringView path) noexcept
```

提取路径最后一段（零拷贝视图）。

- 参数 `path`：输入路径。
- 返回：结果视图。
#### `PathLeaf::HasExtension`（方法）

```cpp
static bool HasExtension(StringView path) noexcept
```

判定最后一段是否含扩展名。

- 参数 `path`：输入路径。
- 返回：含点号且不在首位返回 true。
## ASL/IO/PathListSplitter.h

#### `PathListSplitter`（类型）

```cpp
class PathListSplitter final {
```

PATH 风格路径列表拆分工具。

#### `PathListSplitter::PathListSplitter`（方法）

```cpp
PathListSplitter()
```

静态类，禁止实例化。

#### `PathListSplitter::Split`（方法）

```cpp
static SizeType Split(StringView text, bool windowsSeparator, Collections::List<String>& entries)
```

拆分 PATH 列表为路径段列表。

- 参数 `text`：路径列表文本。
- 参数 `windowsSeparator`：true 用分号分隔，false 用冒号分隔。
- 参数 `entries`：输出段列表（先清空）。
- 返回：段数量。
#### `PathListSplitter::Count`（方法）

```cpp
static SizeType Count(StringView text, bool windowsSeparator) noexcept
```

统计非空路径段数量。

- 参数 `text`：路径列表文本。
- 参数 `windowsSeparator`：是否使用分号。
- 返回：非空段数量。
#### `PathListSplitter::Contains`（方法）

```cpp
static bool Contains(StringView text, StringView entry, bool windowsSeparator) noexcept
```

判断路径列表是否包含指定段。

- 参数 `text`：路径列表文本。
- 参数 `entry`：目标路径段。
- 参数 `windowsSeparator`：是否使用分号。
- 返回：包含返回 true。
#### `PathListSplitter::Join`（方法）

```cpp
static SizeType Join(const StringView* entries, SizeType count, bool windowsSeparator, String& output)
```

拼接路径段为 PATH 列表文本。

- 参数 `entries`：路径段数组。
- 参数 `count`：段数量。
- 参数 `windowsSeparator`：是否使用分号。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/PathMatchKernels.h

#### `PathMatchKernels`（类型）

```cpp
class PathMatchKernels final {
```

通配符与路径匹配内核工具。

#### `PathMatchKernels::PathMatchKernels`（方法）

```cpp
PathMatchKernels()
```

静态类，禁止实例化。

#### `PathMatchKernels::GlobMatch`（方法）

```cpp
static bool GlobMatch(StringView pattern, StringView text) noexcept
```

通配符匹配，支持 '*'（任意序列）与 '?'（单字符）。

- 参数 `pattern`：模式串。
- 参数 `text`：目标文本。
- 返回：匹配返回 true。
#### `PathMatchKernels::MatchesExtension`（方法）

```cpp
static bool MatchesExtension(StringView path, StringView extension) noexcept
```

判断路径扩展名是否匹配（忽略大小写与前导点）。

- 参数 `path`：输入路径。
- 参数 `extension`：目标扩展名，可带前导点。
- 返回：匹配返回 true。
#### `PathMatchKernels::IsHidden`（方法）

```cpp
static bool IsHidden(StringView name) noexcept
```

判断末段名称是否为隐藏文件（以点开头且长度大于 1）。

- 参数 `name`：文件或路径名。
- 返回：隐藏返回 true。
#### `PathMatchKernels::StemLength`（方法）

```cpp
static SizeType StemLength(StringView path) noexcept
```

返回末段文件名去掉扩展名后的长度。

- 参数 `path`：输入路径。
- 返回：主干长度。
#### `PathMatchKernels::NormalizeSeparators`（方法）

```cpp
static SizeType NormalizeSeparators(StringView path, String& output)
```

把反斜杠统一为正斜杠并折叠重复分隔符。

- 参数 `path`：输入路径。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/PathNormalizeSlashes.h

#### `PathNormalizeSlashes`（类型）

```cpp
class PathNormalizeSlashes final {
```

路径分隔符归一化工具。

#### `PathNormalizeSlashes::PathNormalizeSlashes`（方法）

```cpp
PathNormalizeSlashes()
```

静态类，禁止实例化。

#### `PathNormalizeSlashes::Apply`（方法）

```cpp
static SizeType Apply(StringView path, String& output)
```

把反斜杠统一为正斜杠并折叠重复分隔符。

- 参数 `path`：输入路径。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/PathRelativeTo.h

#### `PathRelativeTo`（类型）

```cpp
class PathRelativeTo final {
```

相对路径计算工具内核。

#### `PathRelativeTo::PathRelativeTo`（方法）

```cpp
PathRelativeTo()
```

静态类，禁止实例化。

#### `PathRelativeTo::Compute`（方法）

```cpp
static bool Compute(StringView base, StringView target, String& output)
```

计算 target 相对于基础目录 base 的相对路径。

- 参数 `base`：基础目录。
- 参数 `target`：目标路径。
- 参数 `output`：输出相对路径（先清空）。
- 返回：参数有效且均能分段返回 true，相同路径输出 .。
## ASL/IO/PathScanKernels.h

#### `PathScanKernels`（类型）

```cpp
class PathScanKernels final {
```

路径扫描内核工具。

#### `PathScanKernels::PathScanKernels`（方法）

```cpp
PathScanKernels()
```

静态类，禁止实例化。

#### `PathScanKernels::FindExtension`（方法）

```cpp
static StringView FindExtension(StringView path) noexcept
```

提取扩展名（不含点），点文件不算扩展名。

- 参数 `path`：输入路径。
- 返回：扩展名视图；不存在返回空视图。
#### `PathScanKernels::BaseName`（方法）

```cpp
static StringView BaseName(StringView path) noexcept
```

提取路径末段名称（忽略末尾分隔符）。

- 参数 `path`：输入路径。
- 返回：末段视图。
#### `PathScanKernels::DirName`（方法）

```cpp
static StringView DirName(StringView path) noexcept
```

提取目录部分（不含最后一段与分隔符）。

- 参数 `path`：输入路径。
- 返回：目录视图；无分隔符返回空视图。
#### `PathScanKernels::Join`（方法）

```cpp
static SizeType Join(StringView left, StringView right, String& output)
```

拼接两段路径，自动补一个正斜杠。

- 参数 `left`：左段。
- 参数 `right`：右段。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `PathScanKernels::HasTrailingSeparator`（方法）

```cpp
static bool HasTrailingSeparator(StringView path) noexcept
```

判断路径是否以分隔符结尾。

- 参数 `path`：输入路径。
- 返回：以分隔符结尾返回 true。
## ASL/IO/PathSegmentScan.h

#### `PathSegmentScan`（类型）

```cpp
class PathSegmentScan final {
```

路径段扫描（归一化重复分隔符与 . / ..）。

- 说明：输出为段偏移数组，调用方可以据此原地折叠路径； ".." 段通过弹出上一个普通段处理，整个过程不分配内存。
#### `PathSegmentScan::Segment`（类型）

```cpp
struct Segment {
```

段位置。

#### `PathSegmentScan::Segment::Offset`（字段）

```cpp
SizeType Offset
```

段起始偏移。

#### `PathSegmentScan::Segment::Length`（字段）

```cpp
SizeType Length
```

段长度。

#### `PathSegmentScan::PathSegmentScan`（方法）

```cpp
PathSegmentScan()
```

静态类，禁止实例化。

#### `PathSegmentScan::Scan`（方法）

```cpp
static SizeType Scan(const char* path, SizeType length, Segment* segments, SizeType capacity) noexcept
```

扫描路径中的有效段（跳过空段与 "."，处理 ".."）。

- 参数 `path`：路径文本。
- 参数 `length`：长度。
- 参数 `segments`：输出段数组。
- 参数 `capacity`：数组容量。
- 返回：有效段个数。
#### `PathSegmentScan::Depth`（方法）

```cpp
static SizeType Depth(const char* path, SizeType length) noexcept
```

统计路径分段深度（等价于 Scan 的段数）。

- 参数 `path`：路径文本。
- 参数 `length`：长度。
- 返回：深度。
#### `PathSegmentScan::HasParentReference`（方法）

```cpp
static bool HasParentReference(const char* path, SizeType length) noexcept
```

判断路径是否包含父目录跳转。

- 参数 `path`：路径文本。
- 参数 `length`：长度。
- 返回：含有 ".." 段返回 true。
## ASL/IO/PathSegments.h

#### `PathSegments`（类型）

```cpp
class PathSegments final {
```

路径分段工具。

#### `PathSegments::PathSegments`（方法）

```cpp
PathSegments()
```

静态类，禁止实例化。

#### `PathSegments::Split`（方法）

```cpp
static SizeType Split(StringView path, Collections::List<String>& segments)
```

提取路径中的非空非点段。

- 参数 `path`：路径视图。
- 参数 `segments`：输出段列表（先清空）。
- 返回：段数量。
## ASL/IO/PathSlashNorm.h

#### `PathSlashNorm`（类型）

```cpp
class PathSlashNorm final {
```

统一路径分隔符工具。

#### `PathSlashNorm::PathSlashNorm`（方法）

```cpp
PathSlashNorm()
```

静态类，禁止实例化。

#### `PathSlashNorm::Normalize`（方法）

```cpp
static void Normalize(String& path) noexcept
```

把路径中的反斜杠原地替换为正斜杠。

- 参数 `path`：待修改路径。
- 返回：无返回值。
#### `PathSlashNorm::CopyNormalized`（方法）

```cpp
static String CopyNormalized(StringView path) noexcept
```

返回统一为正向斜杠的新路径。

- 参数 `path`：输入路径。
- 返回：归一化后的字符串。
#### `PathSlashNorm::CountSlashes`（方法）

```cpp
static SizeType CountSlashes(StringView path) noexcept
```

统计任意方向分隔符个数。

- 参数 `path`：输入路径。
- 返回：分隔符个数。
#### `PathSlashNorm::HasBackslash`（方法）

```cpp
static bool HasBackslash(StringView path) noexcept
```

判定路径是否含反斜杠。

- 参数 `path`：输入路径。
- 返回：存在反斜杠返回 true。
## ASL/IO/PathSplitKernels.h

#### `PathSplitKernels`（类型）

```cpp
class PathSplitKernels final {
```

路径目录名与扩展名拆分内核内核。

#### `PathSplitKernels::PathSplitKernels`（方法）

```cpp
PathSplitKernels()
```

静态类，禁止实例化。

#### `PathSplitKernels::SplitNameExt`（方法）

```cpp
static void SplitNameExt(StringView path, StringView& stem, StringView& ext) noexcept
```

拆分末尾文件名的主干与扩展名。

- 参数 `path`：输入路径。
- 参数 `stem`：输出主干视图。
- 参数 `ext`：输出扩展名视图（含点）。
- 返回：无返回值。
#### `PathSplitKernels::SplitDirFile`（方法）

```cpp
static void SplitDirFile(StringView path, StringView& dir, StringView& file) noexcept
```

按最后一个斜杠拆分目录与文件名。

- 参数 `path`：输入路径。
- 参数 `dir`：输出目录视图（含斜杠或为空）。
- 参数 `file`：输出文件名视图。
- 返回：无返回值。
#### `PathSplitKernels::HasTrailingSlash`（方法）

```cpp
static bool HasTrailingSlash(StringView path) noexcept
```

判断是否以斜杠结尾。

- 参数 `path`：输入路径。
- 返回：以斜杠结尾返回 true。
## ASL/IO/PathStem.h

#### `PathStem`（类型）

```cpp
class PathStem final {
```

提取最后一段去扩展名工具。

#### `PathStem::PathStem`（方法）

```cpp
PathStem()
```

静态类，禁止实例化。

#### `PathStem::Apply`（方法）

```cpp
static StringView Apply(StringView path) noexcept
```

提取最后一段去扩展名（零拷贝视图）。

- 参数 `path`：输入路径。
- 返回：结果视图。
#### `PathStem::HasExtension`（方法）

```cpp
static bool HasExtension(StringView path) noexcept
```

判定最后一段是否含扩展名。

- 参数 `path`：输入路径。
- 返回：含点号且不在首位返回 true。
## ASL/IO/PathTemplate.h

#### `PathTemplate`（类型）

```cpp
class PathTemplate final {
```

路径段模板（反向匹配 + 正向填充）。

#### `PathTemplate::PathTemplate`（方法）

```cpp
PathTemplate()
```

构造空（无效）模板。

#### `PathTemplate::PathTemplate`（方法）

```cpp
explicit PathTemplate(const String& pattern)
```

按模板文本构造；非法模板抛 ArgumentException。

- 参数 `pattern`：模板文本。
#### `PathTemplate::TryParse`（方法）

```cpp
static bool TryParse(const String& pattern, PathTemplate& result)
```

尝试解析模板。

- 参数 `pattern`：模板文本。
- 参数 `result`：输出模板；失败时重置为空模板。
- 返回：合法时 true。
#### `PathTemplate::Parse`（方法）

```cpp
static PathTemplate Parse(const String& pattern)
```

解析模板，失败抛 ArgumentException。

- 参数 `pattern`：模板文本。
- 返回：模板对象。
#### `PathTemplate::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

模板是否合法可用。

- 返回：可用时 true。
#### `PathTemplate::Pattern`（方法）

```cpp
const String& Pattern() const noexcept
```

原始模板文本。

- 返回：模板文本。
#### `PathTemplate::SegmentCount`（方法）

```cpp
SizeType SegmentCount() const noexcept
```

模板段数（空段不计）。

- 返回：段数。
#### `PathTemplate::HasCatchAll`（方法）

```cpp
bool HasCatchAll() const noexcept
```

是否含 catch-all 段。

- 返回：含 {name*} 时 true。
#### `PathTemplate::ParameterNames`（方法）

```cpp
Collections::List<String> ParameterNames() const
```

列出全部参数名（按出现顺序）。

- 返回：参数名列表。
#### `PathTemplate::TryMatch`（方法）

```cpp
bool TryMatch(const String& path, Collections::Dictionary<String, String>& values) const
```

用模板匹配实际路径并抽取参数。

- 参数 `path`：实际路径（可带 query）。
- 参数 `values`：输出参数字典；仅在成功时被清空并重写。
- 返回：匹配成功时 true。
#### `PathTemplate::IsMatch`（方法）

```cpp
bool IsMatch(const String& path) const
```

仅判断是否匹配（不抽取参数）。

- 参数 `path`：实际路径。
- 返回：匹配成功时 true。
#### `PathTemplate::TryExpand`（方法）

```cpp
bool TryExpand(const Collections::Dictionary<String, String>& values, String& result) const
```

用参数填充模板，生成路径。

- 参数 `values`：参数字典。
- 参数 `result`：输出路径。
- 返回：参数齐全且模板不含 '*' 通配段时 true。
## ASL/IO/RandomAccess.h

#### `handle`（字段）

```cpp
void* handle = nullptr
```

字段 `handle`：保存所属类型的状态。

#### `handle`（字段）

```cpp
int handle = -1
```

字段 `handle`：保存所属类型的状态。

#### `RandomAccess`（字段）

```cpp
friend class RandomAccess
```

字段 `RandomAccess`：保存所属类型的状态。

#### `SafeFileHandle`（方法）

```cpp
explicit SafeFileHandle(void* native) noexcept : handle(native)
```

函数 `SafeFileHandle`：按参数完成对应操作。

- 参数 `native`：输入参数 `native`。
- 返回：操作结果。
#### `SafeFileHandle`（方法）

```cpp
explicit SafeFileHandle(int native) noexcept : handle(native)
```

函数 `SafeFileHandle`：按参数完成对应操作。

- 参数 `native`：输入参数 `native`。
- 返回：操作结果。
#### `SafeFileHandle`（方法）

```cpp
SafeFileHandle() noexcept
```

提供 `SafeFileHandle` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `~SafeFileHandle`（方法）

```cpp
~SafeFileHandle()
```

析构时关闭句柄

#### `SafeFileHandle`（方法）

```cpp
SafeFileHandle(SafeFileHandle&& other) noexcept : handle(other.handle)
```

提供 `SafeFileHandle` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `operator`（方法）

```cpp
SafeFileHandle& operator=(SafeFileHandle&& other) noexcept
```

提供 `operator=` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SafeFileHandle`（方法）

```cpp
SafeFileHandle(const SafeFileHandle&)
```

禁用拷贝构造：句柄所有权唯一，避免重复关闭。

#### `operator`（方法）

```cpp
SafeFileHandle& operator=(const SafeFileHandle&)
```

禁用拷贝赋值：句柄所有权唯一，避免重复关闭。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsInvalid`（方法）

```cpp
bool IsInvalid() const noexcept
```

句柄是否无效（对应 SafeFileHandle.IsInvalid）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsClosed`（方法）

```cpp
bool IsClosed() const noexcept
```

句柄是否已关闭（对应 SafeFileHandle.IsClosed）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

句柄是否可用

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Close`（方法）

```cpp
void Close() noexcept
```

关闭句柄（幂等）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Open`（方法）

```cpp
static SafeFileHandle Open(StringView path, FileMode mode = FileMode::OpenOrCreate, FileAccess access = FileAccess::ReadWrite, FileShare share = FileShare::Read)
```

按路径打开句柄（对应 File.OpenHandle）

- 参数 `path`：文件路径（UTF-8）。
- 参数 `mode`：打开方式。
- 参数 `access`：读写权限。
- 参数 `share`：共享模式。
- 返回：失败时返回无效句柄，可用 IsInvalid() 判定。
#### `RandomAccess`（类型）

```cpp
class RandomAccess {
```

类型 `RandomAccess`：职责与用法见下列公开成员。

#### `RandomAccess::RandomAccess`（方法）

```cpp
RandomAccess()
```

提供 `RandomAccess` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomAccess::OpenHandle`（方法）

```cpp
static SafeFileHandle OpenHandle(StringView path, FileMode mode = FileMode::OpenOrCreate, FileAccess access = FileAccess::ReadWrite, FileShare share = FileShare::Read)
```

按路径打开句柄（对应 File.OpenHandle）

- 参数 `path`：文件或路径字符串。
- 参数 `mode`：其类型与用途由方法签名决定。
- 参数 `access`：其类型与用途由方法签名决定。
- 参数 `share`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomAccess::Read`（方法）

```cpp
static Int64 Read(SafeFileHandle& file, Collections::Span<Byte> destination, Int64 fileOffset)
```

从指定偏移读取到缓冲区，返回实际读取字节数

- 参数 `file`：文件句柄。
- 参数 `destination`：目标缓冲区。
- 参数 `fileOffset`：文件内字节偏移。
- 返回：失败返回 -1，到达文件尾返回 0。
#### `RandomAccess::Read`（方法）

```cpp
static Int64 Read(SafeFileHandle& file, void* destination, SizeType capacity, Int64 fileOffset)
```

从指定偏移读取到裸缓冲区

- 参数 `file`：其类型与用途由方法签名决定。
- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `capacity`：容量上限。
- 参数 `fileOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomAccess::Read`（方法）

```cpp
static Int64 Read(SafeFileHandle& file, Collections::Span<Collections::Span<Byte>> buffers, Int64 fileOffset)
```

分散读取：按序填满多个缓冲区（对应 IReadOnlyList<Memory<byte>> 重载）

- 参数 `file`：其类型与用途由方法签名决定。
- 参数 `buffers`：其类型与用途由方法签名决定。
- 参数 `fileOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomAccess::Write`（方法）

```cpp
static Int64 Write(SafeFileHandle& file, Collections::Span<const Byte> source, Int64 fileOffset)
```

从指定偏移写入数据，返回实际写入字节数

- 参数 `file`：文件句柄。
- 参数 `source`：源数据。
- 参数 `fileOffset`：文件内字节偏移。
- 返回：失败返回 -1。
#### `RandomAccess::Write`（方法）

```cpp
static Int64 Write(SafeFileHandle& file, const void* source, SizeType length, Int64 fileOffset)
```

从指定偏移写入裸缓冲区

- 参数 `file`：其类型与用途由方法签名决定。
- 参数 `source`：源对象或源数据。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `fileOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomAccess::Write`（方法）

```cpp
static Int64 Write(SafeFileHandle& file, Collections::Span<Collections::Span<const Byte>> buffers, Int64 fileOffset)
```

聚集写入：按序写出多个缓冲区

- 参数 `file`：其类型与用途由方法签名决定。
- 参数 `buffers`：其类型与用途由方法签名决定。
- 参数 `fileOffset`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomAccess::GetLength`（方法）

```cpp
static Int64 GetLength(SafeFileHandle& file)
```

获取文件长度（对应 RandomAccess.GetLength）

- 参数 `file`：其类型与用途由方法签名决定。
- 返回：失败返回 -1。
#### `RandomAccess::SetLength`（方法）

```cpp
static bool SetLength(SafeFileHandle& file, Int64 length)
```

设置文件长度（对应 RandomAccess.SetLength）

- 参数 `file`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RandomAccess::FlushToDisk`（方法）

```cpp
static bool FlushToDisk(SafeFileHandle& file)
```

把文件缓冲刷到磁盘（对应 RandomAccess.FlushToDisk）

- 参数 `file`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/Readers.h

#### `Write7BitEncodedInt`（方法）

```cpp
inline void Write7BitEncodedInt(Stream& stream, UInt64 value)
```

7 位编码长度（LEB128）：每字节低 7 位有效，最高位表示"还有后续"

- 参数 `stream`：目标流。必须已打开且可写；写入字节数不足时抛 IOException。
- 参数 `value`：待写入的非负整数（长度或计数），允许为 0（占 1 字节）；最大 2^64-1，占 1~10 字节。
- 说明：供 `BinaryWriter::Write(const String&)` 写长度前缀使用， 与 .NET 的 7BitEncodedInt 线格式兼容（只是位宽扩到 64）。 不做缓冲，逐字节调用 `Stream::Write`，因此不适合极高频的小写入。
#### `Read7BitEncodedInt`（方法）

```cpp
inline UInt64 Read7BitEncodedInt(Stream& stream)
```

读取 7 位编码长度（LEB128），与 `Write7BitEncodedInt` 对称。

- 参数 `stream`：来源流。必须已打开且可读。
- 返回：解码出的无符号整数；单字节 `0x00` 解码为 0。
- 说明：失败条件：流提前结束抛 `EndOfStreamException`；连续续延字节超过 9 个 （位移过 63 位，属于损坏数据）抛 `InvalidData` 类异常。 不校验最短编码形式，因此非规范但可解析的编码也会被接受。
#### `ReadExactOrThrow`（方法）

```cpp
inline void ReadExactOrThrow(Stream& stream, void* destination, SizeType count)
```

读满 count 字节，不足则抛 EndOfStream

- 参数 `stream`：来源流，必须可读。
- 参数 `destination`：接收缓冲区，至少可写 字节；不可为空（count 为 0 时不做检查）。
- 参数 `count`：期望读取的字节数；为 0 时直接返回，不触碰流也不校验缓冲区。
- 说明：用于"定长记录必须完整"的场景；若允许截断请直接用 `Stream::ReadExactly` 取返回值。
#### `ReadScalar`（方法）

```cpp
inline T ReadScalar(Stream& stream)
```

按原始字节读取一个标量（小端，不做字节序转换）。

- 参数 `stream`：来源流，必须可读。
- 返回：读到的 值；先零初始化再按 `sizeof(T)` 字节填充。
- 说明：要求 可平凡复制且无填充敏感语义；跨平台通信时 依赖双方同为小端。剩余字节不足 `sizeof(T)` 时抛 `EndOfStreamException`。
#### `WriteScalar`（方法）

```cpp
inline void WriteScalar(Stream& stream, T value)
```

按原始内存布局写出一个标量（小端，不做字节序转换）。

- 参数 `stream`：目标流，必须可写。
- 参数 `value`：待写出的值，按值传递；`sizeof(T)` 字节被原样复制。
- 说明：底层写入少于 `sizeof(T)` 字节时抛 `IOException`，不会静默截断。
#### `BinaryReader`（类型）

```cpp
class BinaryReader {
```

类型 `BinaryReader`：职责与用法见下列公开成员。

#### `BinaryReader::BinaryReader`（方法）

```cpp
explicit BinaryReader(Stream& input, bool keepOpen = true) : stream(&input) , leaveOpen(keepOpen)
```

在已有流上构造读取器（对应 .NET 的 BinaryReader(Stream)）。

- 参数 `input`：底层输入流，必须以引用方式在读取器生命周期内保持有效。
- 参数 `keepOpen`：为 true（默认）表示调用方保留流的所有权；仅为语义标注，本类不会关闭流。
- 说明：非拥有型包装：不解缓冲、不校验 `CanRead`，读到不可读的流由底层流自行报错。
#### `BinaryReader::BinaryReader`（方法）

```cpp
BinaryReader(const BinaryReader&)
```

构造 `BinaryReader`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BinaryReader&`。
#### `BinaryReader::operator`（方法）

```cpp
BinaryReader& operator=(const BinaryReader&)
```

拷贝赋值已删除：读取器持有流位置，复制会产生两个互相干扰的读游标。

#### `BinaryReader::BaseStream`（方法）

```cpp
Stream& BaseStream() noexcept
```

取回构造时传入的底层流，便于混用 `Stream` 接口或读取位置信息。

- 返回：底层流的引用，始终有效（与读取器同生命周期）。
#### `BinaryReader::LeaveOpen`（方法）

```cpp
bool LeaveOpen() const noexcept
```

查询构造参数 `keepOpen` 的取值。

- 返回：为 true 表示调用方保留底层流；本类自身从不关闭流，故该值只作语义提示。
#### `BinaryReader::EndOfStream`（方法）

```cpp
bool EndOfStream()
```

是否已到末尾（会尝试读 1 字节并回退；不可定位的流返回 false）

- 返回：已无字节可读时为 true；不可定位的流恒为 false；回退失败被忽略。
- 说明：探测需要 `CanSeek` 且一次额外的读 + 定位，代价高于普通读取； 循环里逐条判断会影响性能，且对"恰好读完"的流会多一次空读。
#### `BinaryReader::ReadBoolean`（方法）

```cpp
bool ReadBoolean()
```

读取 1 字节布尔值（.NET 线格式：`0` 为 false，非 0 为 true）。

- 返回：字节非 0 时为 true。
#### `BinaryReader::ReadByte`（方法）

```cpp
Byte ReadByte()
```

读取 1 个无符号字节。

- 返回：0~255 的字节值。
#### `BinaryReader::ReadSByte`（方法）

```cpp
Int8 ReadSByte()
```

读取 1 个有符号字节（按位重解释，不做数值范围校验）。

- 返回：-128~127 的字节值。
#### `BinaryReader::ReadInt16`（方法）

```cpp
Int16 ReadInt16()
```

读取 2 字节小端有符号整数。

- 返回：-32768~32767 的值；不足 2 字节时抛 EndOfStream。
#### `BinaryReader::ReadUInt16`（方法）

```cpp
UInt16 ReadUInt16()
```

读取 2 字节小端无符号整数。

- 返回：0~65535 的值；不足 2 字节时抛 EndOfStream。
#### `BinaryReader::ReadInt32`（方法）

```cpp
Int32 ReadInt32()
```

读取 4 字节小端有符号整数。

- 返回：读到的 32 位值；不足 4 字节时抛 EndOfStream。
#### `BinaryReader::ReadUInt32`（方法）

```cpp
UInt32 ReadUInt32()
```

读取 4 字节小端无符号整数。

- 返回：读到的 32 位值；不足 4 字节时抛 EndOfStream。
#### `BinaryReader::ReadInt64`（方法）

```cpp
Int64 ReadInt64()
```

读取 8 字节小端有符号整数。

- 返回：读到的 64 位值；不足 8 字节时抛 EndOfStream。
#### `BinaryReader::ReadUInt64`（方法）

```cpp
UInt64 ReadUInt64()
```

读取 8 字节小端无符号整数（常与 `ReadString` 的长度前缀配套使用）。

- 返回：读到的 64 位值；不足 8 字节时抛 EndOfStream。
#### `BinaryReader::ReadSingle`（方法）

```cpp
float ReadSingle()
```

读取 4 字节 IEEE-754 单精度浮点（小端）。

- 返回：读到的 float；不做 NaN/Inf 检查。
#### `BinaryReader::ReadDouble`（方法）

```cpp
double ReadDouble()
```

读取 8 字节 IEEE-754 双精度浮点（小端）。

- 返回：读到的 double；不做 NaN/Inf 检查。
#### `BinaryReader::ReadBytes`（方法）

```cpp
Collections::List<Byte> ReadBytes(SizeType count)
```

读取至多 字节，返回新分配的列表。

- 参数 `count`：期望读取的字节数；为 0 时返回空列表。
- 返回：长度等于实际读到的字节数；流提前结束时会短于 ，但不抛异常。
- 说明：先按 一次扩容再收缩，因此大 会 短暂占用相应内存，随后按真实长度截断（类似 .NET 的 ReadBytes 语义）。
#### `BinaryReader::ReadBytes`（方法）

```cpp
SizeType ReadBytes(Byte* buffer, SizeType count)
```

读到调用方提供的缓冲区；返回实际读取的字节数

- 参数 `buffer`：目标缓冲区，至少可写 字节；为 nullptr 时直接返回 0。
- 参数 `count`：最多读取的字节数；为 0 时返回 0，不触碰流。
- 返回：实际读到的字节数（0 ~ ）；流提前结束时小于 ，不抛异常。
#### `BinaryReader::Skip`（方法）

```cpp
void Skip(SizeType count)
```

向后跳过指定字节数（用于越过定长头部或保留字段）。

- 参数 `count`：要跳过的字节数；为 0 时立即返回。
- 说明：不使用 Seek，而是按 256 字节一块实际读出丢弃，因此对不可定位的流（网络、压缩） 同样有效；代价是 O(n) 的真实读取。数据提前结束时抛 `EndOfStreamException`。
#### `BinaryReader::ReadString`（方法）

```cpp
String ReadString()
```

读取带 7 位长度前缀的 UTF-8 字符串（对应 .NET 的 ReadString）。

- 返回：解码后的字符串；长度前缀为 0 时返回空串。
- 说明：长度前缀计的是**字节数**而非字符数。不校验 UTF-8 合法性，也不拒绝内嵌 '\0'， 因此可原样还原任意字节序列；前缀与实际字节不匹配时抛 `EndOfStreamException`。 前缀过大（损坏数据）会先按前缀分配内存，请勿把不可信流直接交给本方法。
#### `BinaryReader::ReadString`（方法）

```cpp
String ReadString(SizeType length)
```

读固定长度字符串（没有长度前缀）

- 参数 `length`：要读取的字符数（此处 1 字符 = 1 字节）；为 0 时返回空串。
- 返回：长度恰为 的字符串；字节不足时抛 `EndOfStreamException`。
- 说明：用于已知宽度的定长字段（如 SQL 结果集、固定头记录）；不校验 UTF-8，尾部 '\0' 会原样保留。
#### `BinaryReader::ReadChar`（方法）

```cpp
char ReadChar()
```

读取单个字节并当作字符返回（单字节编码语义，不处理多字节 UTF-8 序列）。

- 返回：该字节对应的 char；高位字节会按符号重解释。
#### `BinaryReader::ReadChars`（方法）

```cpp
String ReadChars(SizeType count)
```

读取 个字符（定长、无长度前缀）。

- 参数 `count`：字符（字节）个数。
- 返回：等价于 `ReadString(SizeType)` 的结果。
#### `BinaryReader::PeekChar`（方法）

```cpp
Int32 PeekChar()
```

下一个字节（不前进）；到末尾返回 -1

- 返回：下一字节的 0~255 值；流不可定位或已到末尾时返回 -1。
- 说明：需要 `CanSeek`；实现为"读 1 字节再回退"，对不可定位流一律返回 -1 而不是报错。
#### `BinaryWriter`（类型）

```cpp
class BinaryWriter {
```

类型 `BinaryWriter`：职责与用法见下列公开成员。

#### `BinaryWriter::BinaryWriter`（方法）

```cpp
explicit BinaryWriter(Stream& output, bool keepOpen = true) : stream(&output) , leaveOpen(keepOpen)
```

在已有流上构造写入器（对应 .NET 的 BinaryWriter(Stream)）。

- 参数 `output`：底层输出流，必须可写，且须在写入器生命周期内保持有效。
- 参数 `keepOpen`：为 true（默认）表示不接管流的刷新；为 false 时析构会自动 `Flush`。
- 说明：非拥有型包装：任何 `Write` 都直接落到流上，本类不额外缓冲。
#### `BinaryWriter::~BinaryWriter`（方法）

```cpp
~BinaryWriter()
```

leaveOpen = false 时，析构会冲刷底层流（与 .NET 的 Dispose 语义一致）

- 说明：冲刷失败被忽略（析构中无法抛出）；需要感知错误请在析构前显式调用 `Flush`。
#### `BinaryWriter::BinaryWriter`（方法）

```cpp
BinaryWriter(const BinaryWriter&)
```

构造 `BinaryWriter`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const BinaryWriter&`。
#### `BinaryWriter::operator`（方法）

```cpp
BinaryWriter& operator=(const BinaryWriter&)
```

拷贝赋值已删除：多个写入器共享同一流位置会让输出交错。

#### `BinaryWriter::BaseStream`（方法）

```cpp
Stream& BaseStream() noexcept
```

取回构造时传入的底层流，便于混用 `Stream` 接口或查询写入位置。

- 返回：底层流的引用，始终有效（与写入器同生命周期）。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(bool value)
```

写入 1 字节布尔值（true 写 `0x01`，false 写 `0x00`）。

- 参数 `value`：要写入的布尔值。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(Byte value)
```

写入 1 个无符号字节，不添加长度或类型前缀。

- 参数 `value`：要写入的字节。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(Int8 value)
```

写入 1 个有符号字节（按位写出，与 `Write(Byte)` 的线格式相同）。

- 参数 `value`：要写入的字节值。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(Int16 value)
```

写入 2 字节小端有符号整数（对应 .NET 的 BinaryWriter.Write(short)）。

- 参数 `value`：任意 16 位整数，被截断为低 2 字节写出。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(UInt16 value)
```

写入 2 字节小端无符号整数。

- 参数 `value`：任意 16 位无符号整数。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(Int32 value)
```

写入 4 字节小端有符号整数。

- 参数 `value`：任意 32 位整数。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(UInt32 value)
```

写入 4 字节小端无符号整数。

- 参数 `value`：任意 32 位无符号整数。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(Int64 value)
```

写入 8 字节小端有符号整数。

- 参数 `value`：任意 64 位整数。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(UInt64 value)
```

写入 8 字节小端无符号整数。

- 参数 `value`：任意 64 位无符号整数。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(float value)
```

写入 4 字节 IEEE-754 单精度浮点（小端）。

- 参数 `value`：要写入的 float；NaN/Inf 按位原样写出。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(double value)
```

写入 8 字节 IEEE-754 双精度浮点（小端）。

- 参数 `value`：要写入的 double；NaN/Inf 按位原样写出。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(const void* buffer, SizeType count)
```

写入一段原始字节（无长度前缀，调用方需自行约定长度）。

- 参数 `buffer`：源缓冲区；为 nullptr 时直接返回。
- 参数 `count`：要写入的字节数；为 0 时直接返回。
- 说明：底层写入不足 字节时抛 `IOException`。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(Collections::Span<const Byte> buffer)
```

写入一个只读字节区间的全部内容（`Span` 语法糖，便于直接写切片）。

- 参数 `buffer`：源区间；空区间为无操作。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(const String& value)
```

7 位长度前缀 + UTF-8 内容

- 参数 `value`：要写入的字符串；空串写出单字节 `0x00` 的长度前缀。
- 说明：前缀记录的是 UTF-8 **字节数**（`Length()`），与本类 `BinaryReader::ReadString()` 严格对称；若 `String` 内部含 '\0' 或非 UTF-8 字节，也会被原样写出并原样读回。
#### `BinaryWriter::Write`（方法）

```cpp
void Write(char value)
```

写入单个字符（按 1 字节写出，与 `Write(Byte)` 相同）。

- 参数 `value`：要写入的字符；超出 1 字节的码位会被截断。
#### `BinaryWriter::Flush`（方法）

```cpp
void Flush()
```

冲刷底层流，把缓冲中的字节推给设备或网络。

- 说明：本类自身无缓冲，等价于直接调用 `Stream::Flush`；失败由底层流决定是否抛出。
#### `StringReader`（类型）

```cpp
class StringReader final : public TextReaderBase<TString, StringReader<TString>> {
```

类型 `StringReader`：职责与用法见下列公开成员。

#### `StringReader::CharType`（别名）

```cpp
using CharType = Implementation::StringCharacter<TString>
```

别名 `CharType`：等价于声明中的目标类型。

#### `StringReader::ReaderBase`（别名）

```cpp
using ReaderBase = TextReaderBase<TString, StringReader<TString>>
```

别名 `ReaderBase`：等价于声明中的目标类型。

#### `StringReader::ReaderBase::Read`（别名）

```cpp
using ReaderBase::Read; // 批量读 private:
```

别名 `ReaderBase::Read`：等价于声明中的目标类型。

#### `StringReader::text`（字段）

```cpp
TString text
```

源文本的私有副本；持有所有权以确保 `view` 不会悬空。

#### `StringReader::view`（字段）

```cpp
std::basic_string_view<CharType> view
```

指向 `text` 的只读视图，所有读取都基于它做下标运算。

#### `StringReader::position`（字段）

```cpp
SizeType position
```

当前读取位置（以字符单元计），取值 0 ~ `view.size()`。

#### `StringReader::StringReader`（方法）

```cpp
explicit StringReader(const TString& source) : text(source) , view(Implementation::ViewOf(text))
```

以一个字符串的快照构造读取器（对应 .NET 的 StringReader）。

- 参数 `source`：源文本；按值拷贝进内部，调用方之后修改原串不影响读取。
- 说明：拷贝换来了零悬空风险与可重入的多次读取；对于大文本可以用 `std::string_view` 版模板参数避免复制，但需自行保证源数据存活。
#### `StringReader::Read`（方法）

```cpp
Int32 Read()
```

读一个字符单元；末尾返回 -1

- 返回：当前字符的码元值；已到末尾时为 -1（因此无法与"码元值恰好为 -1"区分，需配合 `EndOfText`）。
- 说明：`CharType` 为 `char` 时返回 0~255；为 `wchar_t` 时按无符号扩展返回码元值。
#### `StringReader::Peek`（方法）

```cpp
Int32 Peek()
```

查看下一个字符单元，不移动读取位置。

- 返回：下一字符的码元值；已到末尾时为 -1。
#### `StringReader::ReadBlock`（方法）

```cpp
TString ReadBlock(SizeType count)
```

读固定数量的字符单元

- 参数 `count`：期望读取的字符数；超过剩余长度时按剩余长度返回。
- 返回：长度为 `min(count, 剩余)` 的字符串；剩余为 0 时返回空串，不返回 null、不抛异常。
#### `StringReader::EndOfText`（方法）

```cpp
bool EndOfText() const noexcept
```

是否已读到文本末尾。

- 返回：读取位置到达长度时为 true；刚读完最后一个字符后即为 true。
#### `StringReader::Close`（方法）

```cpp
void Close()
```

关闭读取器：把位置直接移到末尾，后续读取一律返回 -1 / 空串。

- 说明：对应 .NET 的 Close；不释放源文本（所有权在对象内部，随析构回收），可再次读写 `EndOfText`。
#### `StringWriter`（类型）

```cpp
class StringWriter final : public TextWriterBase<TString, StringWriter<TString>> {
```

类型 `StringWriter`：职责与用法见下列公开成员。

#### `StringWriter::CharType`（别名）

```cpp
using CharType = Implementation::StringCharacter<TString>
```

别名 `CharType`：等价于声明中的目标类型。

#### `StringWriter::WriterBase`（别名）

```cpp
using WriterBase = TextWriterBase<TString, StringWriter<TString>>
```

别名 `WriterBase`：等价于声明中的目标类型。

#### `StringWriter::WriterBase::Write`（别名）

```cpp
using WriterBase::Write; // Write(TString) 与 Write(CharType) 并存 using WriterBase::WriteLine; // WriteLine() 与 WriteLine(TString)
```

别名 `WriterBase::Write`：等价于声明中的目标类型。

#### `StringWriter::Write`（方法）

```cpp
void Write(CharType value)
```

追加一个字符（对应 .NET 的 StringWriter.Write(char)）。

- 参数 `value`：要追加的字符单元，不做换行或编码转换。
#### `StringWriter::ToString`（方法）

```cpp
TString ToString() const
```

取当前累积内容的快照。

- 返回：按 `TString` 类型构造的字符串；尚未写入任何内容时为空串。
- 说明：返回副本，调用方持有后不受后续 `Write` 影响；不清空缓冲区。
#### `StringWriter::Clear`（方法）

```cpp
void Clear()
```

清空累积内容，保留已分配容量以便复用同一写入器。

#### `StringWriter::Flush`（方法）

```cpp
void Flush()
```

空实现：内存缓冲没有下游设备，无需冲刷（保留以匹配 TextWriter 接口）。

#### `StringWriter::Close`（方法）

```cpp
void Close()
```

空实现：不释放缓冲区，之后仍可继续写入或取值。

#### `BufferedStream`（类型）

```cpp
class BufferedStream final : public Stream {
```

类型 `BufferedStream`：职责与用法见下列公开成员。

#### `BufferedStream::Stream::Seek`（别名）

```cpp
using Stream::Seek
```

别名 `Stream::Seek`：等价于声明中的目标类型。

#### `BufferedStream::BufferedStream`（方法）

```cpp
explicit BufferedStream(Stream& underlying, SizeType bufferSizeInBytes = 4096, bool keepOpen = true) : inner(&underlying) , leaveOpen(keepOpen) , readPosition(0) , bufferSize(bufferSizeInBytes == 0 ? 4096 : bufferSizeInBytes)
```

在已有流外包一层读写缓冲（对应 .NET 的 BufferedStream）。

- 参数 `underlying`：被包装的流，必须以引用方式在缓冲流生命周期内保持有效。
- 参数 `bufferSizeInBytes`：单块缓冲大小（字节），默认 4096；传 0 会被归一为 4096 而不是禁用缓冲。
- 参数 `keepOpen`：为 true（默认）表示调用方保留底层流所有权；为 false 时析构会先冲刷写缓冲。
- 说明：适合"很多次小读写"的场景：单次小于块大小的读写被合并，大块读写则直接透传底层流。 本类不是线程安全的；缓冲会延迟写入，需要立即可见时必须显式 `Flush`。
#### `BufferedStream::~BufferedStream`（方法）

```cpp
~BufferedStream() override
```

析构：`keepOpen` 为 false 时冲刷写缓冲，避免尾部数据丢失。

- 说明：冲刷失败被忽略；`keepOpen` 为 true 时未冲刷的字节仍留在缓冲里并随之丢弃。
#### `BufferedStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

是否可读：完全取决于底层流的 `CanRead`，本类不做额外限制。

- 返回：底层流可读时为 true。
#### `BufferedStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

是否可写：完全取决于底层流的 `CanWrite`。

- 返回：底层流可写时为 true。
#### `BufferedStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

是否可定位：与底层流一致；缓冲层不会让不可定位的流变得可定位。

- 返回：底层流可定位时为 true。
#### `BufferedStream::Position`（方法）

```cpp
Int64 Position() const override
```

当前逻辑位置，已扣掉读缓冲中尚未消费的字节。

- 返回：下一次读写将发生的逻辑位置；底层流不可定位时行为由底层决定（通常抛异常）。
- 说明：写缓冲中的字节尚未落到下层，因此该值不含未冲刷的写入偏移。
#### `BufferedStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 position) override
```

把逻辑位置移到指定值，先冲刷写缓冲并丢弃读缓冲。

- 参数 `position`：目标绝对位置（字节），语义由底层流解释。
- 返回：底层定位成功时为 true；冲刷失败或底层拒绝时为 false。
#### `BufferedStream::Length`（方法）

```cpp
Int64 Length() const override
```

总长度，直接透传底层流。

- 返回：底层流报告的长度（字节）；不可定位的流由底层决定行为。
#### `BufferedStream::Read`（方法）

```cpp
Int64 Read(void* destination, SizeType capacity) override
```

读取数据，优先消费读缓冲，不足时才向底层流补块。

- 参数 `destination`：目标缓冲区，至少可写 字节。
- 参数 `capacity`：最多读取的字节数；为 0 时返回 0。
- 返回：实际读到的字节数；流结束返回 0；底层出错返回 -1。
- 说明：当请求量不小于块大小时绕过缓冲直接读底层流（避免大块数据多一次拷贝）， 否则最多返回一个缓冲块的内容——即可能少于 ， 上层需按"短读合法"处理（与 .NET Stream.Read 一致）。
#### `BufferedStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

写入数据，小于块大小的写入先攒进写缓冲，大块写入直接透传。

- 参数 `buffer`：源缓冲区，至少含 字节。
- 参数 `length`：要写入的字节数；为 0 时返回 0。
- 返回：受理的字节数（缓冲模式即 ）；冲刷失败或底层出错返回 -1。
- 说明：返回值只表示"已受理"，不等于"已落盘"：要确认数据到达底层必须调用 `Flush`。 缓冲装不下时会先整体冲刷再追加，因此写入顺序有保证。
#### `BufferedStream::Flush`（方法）

```cpp
bool Flush() override
```

先冲刷写缓冲，再冲刷底层流。

- 返回：两步都成功时为 true；任一步失败为 false。
#### `BufferedStream::Seek`（方法）

```cpp
Int64 Seek(Int64 offset, int origin) override
```

以"冲刷 + 丢弃缓冲"的方式定位，保证后续读写看到正确位置。

- 参数 `offset`：相对 的偏移（字节，可为负）。
- 参数 `origin`：定位基准，取值同 `Stream::Seek`（0 起始 / 1 当前 / 2 末尾）。
- 返回：定位后的新绝对位置；冲刷失败或底层拒绝时为 -1。
- 说明：与 `SetPosition` 的差别只在委托给底层的接口不同；两者都会清空读缓冲。
## ASL/IO/RecordFraming.h

#### `FrameWriter`（类型）

```cpp
class FrameWriter {
```

类型 `FrameWriter`：职责与用法见下列公开成员。

#### `FrameWriter::FrameWriter`（方法）

```cpp
explicit FrameWriter(Stream& destination, bool includeCrc32C = false) noexcept : stream(destination), withCrc32C(includeCrc32C)
```

构造 `FrameWriter`：按参数初始化实例。

- 参数 `destination`：输入参数 `destination`。
- 参数 `includeCrc32C`：输入参数 `includeCrc32C`。
#### `FrameWriter::WriteFrame`（方法）

```cpp
bool WriteFrame(Collections::Span<const Byte> payload)
```

函数 `WriteFrame`：按参数完成对应操作。

- 参数 `payload`：输入参数 `payload`。
- 返回：操作结果。
#### `FrameWriter::WriteFrame`（方法）

```cpp
bool WriteFrame(const Collections::List<Byte>& payload)
```

函数 `WriteFrame`：按参数完成对应操作。

- 参数 `payload`：输入参数 `payload`。
- 返回：操作结果。
#### `FrameReader`（类型）

```cpp
class FrameReader {
```

类型 `FrameReader`：职责与用法见下列公开成员。

#### `FrameReader::FrameReader`（方法）

```cpp
explicit FrameReader(Stream& source, bool expectCrc32C = false, UInt32 maximumFrameLength = 64u * 1024u * 1024u) noexcept : stream(source), withCrc32C(expectCrc32C), maxFrameLength(maximumFrameLength)
```

构造 `FrameReader`：按参数初始化实例。

- 参数 `source`：输入参数 `source`。
- 参数 `expectCrc32C`：输入参数 `expectCrc32C`。
- 参数 `maximumFrameLength`：输入参数 `maximumFrameLength`。
#### `FrameReader::ReadFrame`（方法）

```cpp
bool ReadFrame(Collections::List<Byte>& payload)
```

函数 `ReadFrame`：按参数完成对应操作。

- 参数 `payload`：输入参数 `payload`。
- 返回：操作结果。
## ASL/IO/Stream.h

#### `StreamError`（字段）

```cpp
inline constexpr Int64 StreamError = -1
```

流操作结果的约定值

#### `StreamEnd`（字段）

```cpp
inline constexpr Int64 StreamEnd
```

读取或定位到达末尾的返回值：`Read` 返回它表示"本轮没有可读字节"， `Seek` 不会返回它（末尾是合法位置 0）。

#### `SeekOrigin`（类型）

```cpp
enum class SeekOrigin : Int32 {
```

对应 System.IO.SeekOrigin：定位基准点。

#### `Begin`（枚举值）

```cpp
Begin = 0
```

枚举值 `Begin`。

#### `Current`（枚举值）

```cpp
Current = 1
```

枚举值 `Current`。

#### `End`（枚举值）

```cpp
End = 2
```

枚举值 `End`。

#### `ToNativeSeekOrigin`（方法）

```cpp
inline int ToNativeSeekOrigin(SeekOrigin origin) noexcept
```

把 SeekOrigin 映射为 C 标准库的 SEEK_* 常量。

- 参数 `origin`：定位基准点。
- 返回：SEEK_SET / SEEK_CUR / SEEK_END；未知值按 SEEK_SET 处理。
#### `Stream`（类型）

```cpp
class Stream {
```

类型 `Stream`：职责与用法见下列公开成员。

#### `Stream::~Stream`（方法）

```cpp
virtual ~Stream()
```

虚析构：保证通过 `Stream&` 删除派生流时能正确释放底层资源。 析构本身不负责刷新缓冲，需要落盘的调用方应先显式 `Flush`。

#### `Stream::Null`（方法）

```cpp
static Stream& Null() noexcept
```

对应 Stream.Null：一个丢弃写入、读取立即返回 0 的共享空流。

- 返回：进程内唯一的空流实例。
- 说明：返回静态对象，禁止删除；多线程共享同一实例是安全的（无状态）。
#### `Stream::CanRead`（方法）

```cpp
virtual bool CanRead() const noexcept
```

查询流是否支持读取。调用 `Read` 前应据此判断，否则只写流会返回 StreamError。

- 返回：可读时返回 true；只写流、已关闭的流返回 false。
#### `Stream::CanWrite`（方法）

```cpp
virtual bool CanWrite() const noexcept
```

查询流是否支持写入。对只读流（例如以只读方式打开的文件）返回 false， 此时 `Write` 应返回 StreamError 而非部分写入。

- 返回：可写时返回 true。
#### `Stream::CanSeek`（方法）

```cpp
virtual bool CanSeek() const noexcept
```

查询流是否支持定位。为 false 时 `Position` / `Length` / `Seek` 的结果没有意义（通常返回 StreamError）。

- 返回：可定位时返回 true。
#### `Stream::Position`（方法）

```cpp
virtual Int64 Position() const
```

当前位置；不可定位时返回 -1

- 返回：从流起点算起的字节偏移；不可定位、已关闭或底层查询失败时返回 StreamError。
- 说明：对 `MemoryStream` 这是本类维护的独立游标，与内部缓冲长度无关。
#### `Stream::SetPosition`（方法）

```cpp
virtual bool SetPosition(Int64 position)
```

直接把读写下标搬到指定绝对位置，语义等同 `Seek(position, SeekOrigin::Begin)`。

- 参数 `position`：目标绝对偏移，单位为字节，必须为非负值。
- 返回：定位成功返回 true；位置为负、流不可定位或已关闭时返回 false。
- 说明：定位到末尾之后是允许的：`MemoryStream` 会立刻零填充扩展内部缓冲， `FileStream` 则等到真正写入时才延伸文件。两种实现都不会因为定位越界而截断已有数据。
#### `Stream::Length`（方法）

```cpp
virtual Int64 Length() const
```

总长度；不可知时返回 -1

- 返回：流的字节总长度；不可定位或已关闭时返回 StreamError。
- 说明：与 `Position` 不同，本调用不应改变读写下标（实现内部会自行复位）。
#### `Stream::Read`（方法）

```cpp
virtual Int64 Read(void* buffer, SizeType capacity)
```

读取最多 capacity 字节；返回实际读取数，0 表示末尾，-1 表示出错

- 参数 `buffer`：接收数据的目标缓冲，必须能容纳 字节；不可为空（长度大于 0 时）。
- 参数 `capacity`：本次最多读取的字节数；传 0 时直接返回 0，不触碰缓冲。
- 返回：大于 0 表示实际读到的字节数（可能小于 ，属正常情况）； `StreamEnd` 表示已到达末尾；`StreamError` 表示流不可读、已关闭或底层读失败。
- 说明：单次调用不保证读满，需要定长数据请用 `ReadExactly`。
#### `Stream::Write`（方法）

```cpp
virtual Int64 Write(const void* buffer, SizeType length)
```

写入 length 字节；返回实际写入数或 -1

- 参数 `buffer`：待写数据； 为 0 时可为空指针。
- 参数 `length`：要写入的字节数，0 表示空写（实现应视为成功）。
- 返回：实际写入的字节数；流不可写、已关闭或底层写失败时返回 `StreamError`。
- 说明：返回值小于 时表示只写入了部分数据，调用方需自行续写。
#### `Stream::Flush`（方法）

```cpp
virtual bool Flush()
```

把用户态缓冲刷到底层设备。`MemoryStream` 无需落盘，只校验流仍打开。

- 返回：刷新成功返回 true；流已关闭或底层 `fflush` 失败时返回 false。
- 说明：只保证到达操作系统，不保证到达磁盘介质（未调用 fsync 等同步接口）。
#### `Stream::Seek`（方法）

```cpp
virtual Int64 Seek(Int64 offset, int origin)
```

相对于当前位置移动；返回新的绝对位置（-1 表示失败）

- 参数 `offset`：相对 的字节偏移，可为负；结果位置不得为负。
- 参数 `origin`：定位基准：C 标准库的 `SEEK_SET` / `SEEK_CUR` / `SEEK_END`；其他值视为失败。
- 返回：定位后的绝对偏移；参数非法、不可定位、已关闭或底层定位失败时返回 `StreamError`。
- 说明：保留 `int` 形参是为了直接接受 `SEEK_*` 宏；类型安全版本见 `Seek(Int64, SeekOrigin)`。定位到末尾之后的语义与 `SetPosition` 一致。
#### `Stream::Read`（方法）

```cpp
Int64 Read(Collections::Span<Byte> destination)
```

按可写视图读取，等价于 `Read(destination.Data(), destination.Count())`， 免去手工传长度的重载包装。

- 参数 `destination`：接收数据的可写视图；空视图会得到 0 且不读任何字节。
- 返回：实际读取的字节数；末尾为 `StreamEnd`，出错为 `StreamError`。
#### `Stream::Write`（方法）

```cpp
Int64 Write(Collections::Span<const Byte> source)
```

按只读视图写入，等价于 `Write(source.Data(), source.Count())`。

- 参数 `source`：待写数据的只读视图；空视图会得到 0 且不写任何字节。
- 返回：实际写入的字节数；出错为 `StreamError`。
#### `Stream::ReadByte`（方法）

```cpp
int ReadByte()
```

读一个字节；末尾或出错返回 -1

- 返回：读到的字节值（0~255）；到达末尾或流不可读时返回 -1。
- 说明：无法区分"末尾"与"出错"；需要区分时改用 `Read` 检查返回值。
#### `Stream::WriteByte`（方法）

```cpp
bool WriteByte(Byte value)
```

写入单个字节，是逐字节构造输出（如二进制头、分隔符）的便捷入口。

- 参数 `value`：要写入的字节；高位被忽略，只写 1 字节。
- 返回：恰好写入 1 字节时返回 true；流不可写、已关闭或写失败时返回 false。
#### `Stream::ReadExactly`（方法）

```cpp
Int64 ReadExactly(void* buffer, SizeType length)
```

读满 length 字节；返回实际读取数（不足说明到达末尾或出错）

- 参数 `buffer`：接收缓冲，必须能容纳 字节。
- 参数 `length`：期望读取的字节数；0 时立即返回 0。
- 返回：实际读到的字节数，等于 表示读满；否则说明中途到达末尾或出错。
- 说明：内部循环直到读满或某次 `Read` 返回非正值，因此能应对"单次只返回一部分"的流； 不抛异常，调用方需自行比较返回值与期望值。
#### `Stream::ReadToEnd`（方法）

```cpp
Int64 ReadToEnd(Collections::List<Byte>& output, SizeType chunkSize = 64 * 1024)
```

读到末尾，结果追加到 output

- 参数 `output`：接收数据的容器；内容以追加方式写入，调用前已有的数据不会被清空。
- 参数 `chunkSize`：每轮尝试读取的字节数，默认 64 KiB；大于 64 KiB 时按 64 KiB 处理（受内部栈缓冲限制）。
- 返回：本次追加的字节总数；中途读取出错时返回 `StreamError`（此前已追加的数据保留）。
- 说明：从当前位置读到末尾，结束后位置停在末尾； 使用 64 KiB 的栈上缓冲，因此不要在深递归或线程栈很小的环境下传入超大 chunk。
#### `Stream::CopyTo`（方法）

```cpp
Int64 CopyTo(Stream& destination, SizeType bufferSize = 64 * 1024)
```

把本流剩余内容拷贝到 destination

- 参数 `destination`：目标流；其当前位置开始写入，调用方负责保证目标可写。
- 参数 `bufferSize`：中转缓冲字节数，默认 64 KiB；必须大于 0，传 0 会立即返回 0 且不拷贝任何数据。
- 返回：成功拷贝的字节总数；源读失败或目标写入不足（写回的字节数与读到的不同）时返回 `StreamError`。
- 说明：1. 从源流当前位置一直拷到末尾，源与目标的位置都会前移； 2. 目标只写入了部分数据时不会重试，直接以失败返回，已写入的部分留在目标流中； 3. 不检查源与目标是否为同一个流，自拷贝会一直读到末尾而无法满足写入，实际等于把内容重复追加。
#### `Stream::Seek`（方法）

```cpp
Int64 Seek(Int64 offset, SeekOrigin origin)
```

用类型安全的 SeekOrigin 定位（转发到 Seek(Int64, int)）。

- 参数 `offset`：相对偏移。
- 参数 `origin`：定位基准点。
- 返回：新的绝对位置；失败返回 StreamError。
#### `Stream::CanTimeout`（方法）

```cpp
virtual bool CanTimeout() const noexcept
```

对应 Stream.CanTimeout：流是否支持读写超时（默认不支持）。

- 返回：支持时返回 true。
#### `Stream::ReadTimeout`（方法）

```cpp
virtual Int32 ReadTimeout() const
```

对应 Stream.ReadTimeout：不支持超时时返回 -1。

- 返回：读超时（毫秒）或 -1。
#### `Stream::WriteTimeout`（方法）

```cpp
virtual Int32 WriteTimeout() const
```

对应 Stream.WriteTimeout：不支持超时时返回 -1。

- 返回：写超时（毫秒）或 -1。
#### `Stream::Close`（方法）

```cpp
virtual void Close()
```

对应 Stream.Close：关闭流（默认无额外动作，派生类可覆盖）。

#### `Stream::Dispose`（方法）

```cpp
void Dispose()
```

对应 Stream.Dispose：转发到 Close。

#### `Stream::ReadExactly`（方法）

```cpp
void ReadExactly(Collections::Span<Byte> destination)
```

对应 Stream.ReadExactly(Span<byte>)：读满整个视图，不足时抛 EndOfStreamException。

- 参数 `destination`：目标可写视图。
#### `Stream::ReadAtLeast`（方法）

```cpp
SizeType ReadAtLeast(Collections::Span<Byte> destination, SizeType minimumBytes, bool throwOnEndOfStream = true)
```

对应 Stream.ReadAtLeast：至少读满 minimumBytes，返回实际读取的字节数。

- 参数 `destination`：目标可写视图。
- 参数 `minimumBytes`：最少读取字节数。
- 参数 `throwOnEndOfStream`：提前到达末尾时是否抛 EndOfStreamException。
- 返回：实际读取的字节数。
#### `NullStream`（类型）

```cpp
class NullStream final : public Stream {
```

类型 `NullStream`：职责与用法见下列公开成员。

#### `NullStream::Stream::Seek`（别名）

```cpp
using Stream::Seek
```

别名 `Stream::Seek`：等价于声明中的目标类型。

#### `NullStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

恒定返回 true：空流可读，但任何读取都会立即得到末尾。

- 返回：总是 true。
- 说明：这是 `Stream::Null()` 与 .NET 一致的语义：可读可写，只是没有内容。
#### `NullStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

恒定返回 true：写入的数据被丢弃，并报告为全部写入成功。

- 返回：总是 true。
#### `NullStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

恒定返回 true：支持定位，但位置永远停在 0。

- 返回：总是 true。
#### `NullStream::Position`（方法）

```cpp
Int64 Position() const override
```

恒定返回 0：空流没有内容，读写下标也不会前进。

- 返回：总是 0。
#### `NullStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 position) override
```

接受任何非负位置，但由于流无状态，位置不会被记住，后续 `Position` 仍返回 0。

- 参数 `position`：目标位置，仅用于合法性判断。
- 返回：位置非负时返回 true；为负时返回 false。
#### `NullStream::Length`（方法）

```cpp
Int64 Length() const override
```

恒定返回 0：空流长度为零，与写入多少数据无关。

- 返回：总是 0。
#### `NullStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

丢弃读取请求，恒按"已到达末尾"返回，不会触碰目标缓冲。

- 参数 `buffer`：被忽略，可为 nullptr。
- 参数 `capacity`：被忽略，任何值都返回末尾。
- 返回：总是 `StreamEnd`。
#### `NullStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

丢弃写入内容，但按"全部写入成功"报告，便于把日志/诊断输出重定向到空流。

- 参数 `buffer`：被忽略，可为 nullptr。
- 参数 `length`：被忽略，原值作为写入字节数返回。
- 返回：总是等于 （把 SizeType 转成 Int64）。
#### `NullStream::Flush`（方法）

```cpp
bool Flush() override
```

空流没有缓冲需要刷新，恒报告成功。

- 返回：总是 true。
#### `NullStream::Seek`（方法）

```cpp
Int64 Seek(Int64 offset, int origin) override
```

忽略偏移与基准，恒返回位置 0；负偏移也不会失败，这是与 .NET Stream.Null 一致的宽容行为。

- 参数 `offset`：被忽略。
- 参数 `origin`：被忽略。
- 返回：总是 0。
#### `Null`（方法）

```cpp
inline Stream& Stream::Null() noexcept
```

返回进程内唯一的空流（函数内静态对象，C++11 起初始化线程安全）。 用于把"不需要输出"的分支统一成写入空流，省去到处判空。

- 返回：生命期与进程相同的 `NullStream` 引用；不要 delete，也不要保存指针后跨线程写入。
#### `MemoryStream`（类型）

```cpp
class MemoryStream final : public Stream {
```

类型 `MemoryStream`：职责与用法见下列公开成员。

#### `MemoryStream::Stream::ReadExactly`（别名）

```cpp
using Stream::ReadExactly
```

别名 `Stream::ReadExactly`：等价于声明中的目标类型。

#### `MemoryStream::Stream::Seek`（别名）

```cpp
using Stream::Seek
```

别名 `Stream::Seek`：等价于声明中的目标类型。

#### `MemoryStream::MemoryStream`（方法）

```cpp
MemoryStream() noexcept : position(0)
```

构造一个空的可读写内存流，长度为 0，未预分配容量。 适合"先往流里写，再取回字节"这种最常见的用法。

#### `MemoryStream::MemoryStream`（方法）

```cpp
explicit MemoryStream(SizeType capacity) : position(0)
```

构造空流并预留 字节容量，避免后续写入时反复扩容。

- 参数 `capacity`：预分配的字节数；只影响容量，`Length()` 仍为 0，读取会立即得到末尾。
- 说明：容量只是性能提示，写入超过它也只会触发扩容，不会失败。
#### `MemoryStream::MemoryStream`（方法）

```cpp
MemoryStream(const void* data, SizeType length) : position(0)
```

用一段已有数据初始化（拷贝进内部缓冲，位置停在 0）

- 参数 `data`：初始字节指针； 大于 0 时不可为 nullptr。
- 参数 `length`：初始字节数，成为新流的 `Length()`。
- 说明：数据被拷贝，调用方随后可自由释放原缓冲；流默认可写且内部缓冲可暴露。
#### `MemoryStream::MemoryStream`（方法）

```cpp
MemoryStream(Collections::Span<const Byte> initial, bool allowWrite = true, bool exposeBuffer = true) : position(0) , writable(allowWrite) , publiclyVisible(exposeBuffer)
```

用只读视图初始化，并指定写入权限与内部缓冲可见性。

- 参数 `initial`：初始字节（拷贝进内部缓冲）。
- 参数 `allowWrite`：是否允许写入；false 时 Write 抛 NotSupportedException。
- 参数 `exposeBuffer`：是否允许 GetBuffer / TryGetBuffer 暴露内部缓冲。
- 说明：典型的"解包只读数据"用法是 `allowWrite = false`：既能保证原始字节不被改写， 又保留定位与读取能力。
#### `MemoryStream::MemoryStream`（方法）

```cpp
MemoryStream(const void* data, SizeType length, bool allowWrite, bool exposeBuffer) : MemoryStream(Collections::Span<const Byte>( static_cast<const Byte*>(data), length), allowWrite, exposeBuffer)
```

用一段数据初始化，并指定写入权限与内部缓冲可见性。

- 参数 `data`：初始字节指针； 大于 0 时不可为 nullptr。
- 参数 `length`：初始字节数。
- 参数 `allowWrite`：是否允许写入；false 时 `Write` / `SetLength` 会抛异常。
- 参数 `exposeBuffer`：是否允许 `GetBuffer` / `TryGetBuffer` 暴露内部缓冲。
- 说明：转发到视图重载，数据同样被拷贝一份，不与调用方共享存储。
#### `MemoryStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

流未关闭时恒为 true；内存流只要打开就允许读取，与是否可写无关。

- 返回：打开状态下返回 true，`Close` 之后返回 false。
#### `MemoryStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

同时要求流处于打开状态且构造时允许写入。

- 返回：打开且 `writable` 为真时返回 true。
#### `MemoryStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

流未关闭时恒为 true：内存流永远支持定位，包括只读内存流。

- 返回：打开状态下返回 true。
#### `MemoryStream::Position`（方法）

```cpp
Int64 Position() const override
```

取得当前读写下标。

- 返回：从数据起点算起的字节偏移，可能大于 `Length()`（定位到末尾之后的情形）。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 newPosition) override
```

把读写下标移到绝对位置；若越过当前长度，缓冲会被零填充扩展到该位置。

- 参数 `newPosition`：目标绝对偏移，单位字节；负值视为非法。
- 返回：定位成功返回 true； 为负时返回 false。
- 说明：与 `FileStream` 不同，这里不要求目标可写；但越过末尾时仍会把缓冲零填充扩展， 也就是说只读流（`allowWrite = false`）同样会因为定位而变长——只读只约束 `Write` / `SetLength` / `Clear`。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::Length`（方法）

```cpp
Int64 Length() const override
```

取得当前数据长度（不是容量）。

- 返回：已写入的字节数，即内部容器的 `Count()`。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::Read`（方法）

```cpp
Int64 Read(void* destination, SizeType capacity) override
```

从当前位置读取最多 字节，读多少由剩余数据决定。

- 参数 `destination`：目标缓冲，必须能容纳 字节；长度为 0 时可为 nullptr。
- 参数 `capacity`：最多读取的字节数。
- 返回：实际读取的字节数（不会超过剩余数据量）；位置已到末尾或 为 0 时返回 `StreamEnd`。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::Write`（方法）

```cpp
Int64 Write(const void* source, SizeType length) override
```

在当前位置写入数据；越过末尾时缓冲以 0 补齐，因此支持"打洞"式写入。

- 参数 `source`：待写数据； 为 0 时可为 nullptr。
- 参数 `length`：要写入的字节数，写入后位置前移相同字节数。
- 返回：总是返回 （转换为 Int64）：内存写入不会只写一部分。
- 异常 `Runtime::NotSupportedException`：流以 `allowWrite = false` 构造。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::Flush`（方法）

```cpp
bool Flush() override
```

内存流没有底层缓冲，刷新只做打开状态校验。

- 返回：流打开时返回 true。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::Seek`（方法）

```cpp
Int64 Seek(Int64 offset, int origin) override
```

按 C 标准库的基准点定位，与 `FileStream::Seek` 行为对齐（包括非法基准的处理差异）。

- 参数 `offset`：相对 的偏移，可为负。
- 参数 `origin`：基准点，必须是 `SEEK_SET` / `SEEK_CUR` / `SEEK_END`。
- 返回：定位后的绝对偏移；基准非法或计算结果为负时返回 `StreamError`。
- 说明：定位越过末尾会把缓冲零填充扩展到新位置（即使只是想读到末尾之后再看长度）。 类型安全版本见 `Seek(Int64, SeekOrigin)`。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::GetBuffer`（方法）

```cpp
const Collections::List<Byte>& GetBuffer() const
```

对应 MemoryStream.GetBuffer：返回内部缓冲的只读引用。

- 返回：内部字节列表。
- 说明：publiclyVisible=false 时抛 UnauthorizedAccessException。
#### `MemoryStream::GetBuffer`（方法）

```cpp
Collections::List<Byte>& GetBuffer()
```

对应 MemoryStream.GetBuffer 的可写形态：返回内部缓冲引用。

- 返回：内部字节列表。
- 说明：publiclyVisible=false 时抛 UnauthorizedAccessException。
#### `MemoryStream::AsSpan`（方法）

```cpp
Collections::Span<const Byte> AsSpan() const noexcept
```

以只读视图暴露整个缓冲（长度 = `Length()`），零拷贝，适合把内存流内容 直接交给解析函数或哈希计算。

- 返回：指向内部缓冲的常量视图；流关闭后依然可用，但视图随缓冲重新分配而失效。
- 说明：与 `GetBuffer` 不同，本方法不检查 `publiclyVisible`，也不抛异常； 视图不反映 `Position`，始终覆盖全部数据。
#### `MemoryStream::ToArray`（方法）

```cpp
Collections::List<Byte> ToArray() const
```

返回内部数据的完整副本（长度 = `Length()`），流本身不被改动

- 返回：一份独立的字节容器；修改它不会影响流，流的 `Position` 也保持原值。
- 说明：每次调用都会整份拷贝，O(n) 且额外占一份内存；只需读取请用 `AsSpan()`， 确需"搬走并清空"请再显式调用 `Clear()`。
#### `MemoryStream::SetLength`（方法）

```cpp
void SetLength(SizeType length)
```

把流的长度改成指定值：变长时以 0 填充尾部，变短时截断， 若当前读写下标超出新长度则一并回退到新末尾。

- 参数 `length`：目标长度（字节）；小于当前长度的部分是丢弃，不会保留在容量之外。
- 异常 `Runtime::NotSupportedException`：流以 `allowWrite = false` 构造。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::Clear`（方法）

```cpp
void Clear()
```

清空全部数据并把读写下标复位到 0，用于复用同一个流反复写。

- 说明：容量（`Capacity()`）不会被释放，因此复用比新建更省分配。
- 异常 `Runtime::NotSupportedException`：流以 `allowWrite = false` 构造。
- 异常 `Runtime::ObjectDisposedException`：流已关闭。
#### `MemoryStream::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

对应 MemoryStream.Capacity：内部缓冲当前容量。

- 返回：已分配的字节容量。
#### `MemoryStream::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType value)
```

对应 MemoryStream.Capacity 的写入口；新容量不能小于当前长度。

- 参数 `value`：期望的最小容量。
#### `MemoryStream::TryGetBuffer`（方法）

```cpp
bool TryGetBuffer(Collections::ArraySegment<Byte>& segment) noexcept
```

对应 MemoryStream.TryGetBuffer：仅在缓冲可暴露时返回内部区间。

- 参数 `segment`：输出的数组区间；失败时置为空区间。
- 返回：成功返回 true。
#### `MemoryStream::WriteTo`（方法）

```cpp
void WriteTo(Stream& destination)
```

对应 MemoryStream.WriteTo：把整个缓冲写入目标流，不受当前 Position 影响。

- 参数 `destination`：目标流。
#### `MemoryStream::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

流是否仍处于打开状态。

- 返回：打开时返回 true。
#### `MemoryStream::Close`（方法）

```cpp
void Close() override
```

对应 MemoryStream.Close：关闭后读写与定位操作抛 ObjectDisposedException。

#### `FileStream`（类型）

```cpp
class FileStream final : public Stream {
```

类型 `FileStream`：职责与用法见下列公开成员。

#### `FileStream::Stream::Seek`（别名）

```cpp
using Stream::Seek
```

别名 `Stream::Seek`：等价于声明中的目标类型。

#### `FileStream::FileStream`（方法）

```cpp
FileStream() noexcept : stream(nullptr) , readable(false) , writable(false)
```

构造一个未打开的流：句柄为空，读写均不可用。 适合先声明成员、稍后按配置调用 `Open` 的场景。

#### `FileStream::FileStream`（方法）

```cpp
FileStream(const String& path, const char* mode) : stream(nullptr) , readable(false) , writable(false)
```

mode 与 fopen 一致："rb" / "wb" / "ab" / "r+b" ...

- 参数 `path`：文件路径，可含中文；Windows 上经宽字符 API 打开，因此不受 ANSI 代码页限制。
- 参数 `mode`：fopen 风格的模式串，需包含 'b' 以避免文本模式换行转换；不可为 nullptr。
- 说明：打开失败不抛异常，构造出的对象处于"未打开"状态，需用 `IsOpen` 检查； 读写权限由模式串字符推断，因此 "r+b" 这类模式会同时具备读与写。
#### `FileStream::~FileStream`（方法）

```cpp
~FileStream() override
```

析构时自动关闭文件，确保句柄不会泄漏；关闭动作等价于调用 `Close`。

#### `FileStream::FileStream`（方法）

```cpp
FileStream(const FileStream&)
```

构造 `FileStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const FileStream&`。
#### `FileStream::operator`（方法）

```cpp
FileStream& operator=(const FileStream&)
```

禁止拷贝赋值：文件句柄是独占资源，复制语义会造成双重关闭。

#### `FileStream::Open`（方法）

```cpp
bool Open(const String& path, const char* mode)
```

以指定模式打开文件，是 `FileStream` 唯一的初始化入口。

- 参数 `path`：文件路径；相对路径按进程当前工作目录解析。
- 参数 `mode`：fopen 模式串（"rb" / "wb" / "ab" / "r+b" 等）；"wb" 会截断已有文件。
- 返回：打开成功返回 true；路径非法、权限不足、目录不存在或模式串无效时返回 false。
- 说明：1. 打开前会先关闭当前句柄，因此对已打开的对象重复调用是安全的； 2. 失败时对象保持未打开状态（`IsOpen` 为 false），不会留下半初始化句柄； 3. 权限标志由模式串推断，推理结果写回 `readable` / `writable`。
#### `FileStream::Close`（方法）

```cpp
void Close() noexcept override
```

关闭文件并清空读写标志；未打开时调用是空操作，因此可以安全重复调用。

- 说明：不检查 `fclose` 的返回值，也不负责刷新——需要确保数据落盘的调用方应先 `Flush`。 关闭后所有读写与定位操作都会以 `StreamError` 失败。
#### `FileStream::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断文件当前是否处于打开状态。

- 返回：句柄非空时返回 true；默认构造或已关闭时返回 false。
#### `FileStream::Native`（方法）

```cpp
std::FILE* Native() const noexcept
```

暴露底层 `FILE*`，用于调用本类未包装的 C 库功能（如 `fileno`、`setvbuf`）。

- 返回：当前句柄；未打开时为 nullptr。调用方不得对其调用 `fclose`，否则会与析构重复关闭。
#### `FileStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

文件已打开且模式串包含 'r' 或 '+' 时允许读取。

- 返回：可读返回 true；未打开或仅写模式返回 false。
#### `FileStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

文件已打开且模式串包含 'w' / 'a' / '+' 时允许写入。

- 返回：可写返回 true；未打开或只读模式返回 false。
#### `FileStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

文件已打开即可定位：普通文件恒为可定位，管道/设备文件则由底层实现决定成败。

- 返回：句柄非空时返回 true。
#### `FileStream::Position`（方法）

```cpp
Int64 Position() const override
```

取得当前文件位置。

- 返回：从文件起点算起的字节偏移；未打开或 `ftell` 失败时返回 `StreamError`。
- 说明：对文本模式打开的文件，偏移是"不透明值"，只能用于回退到同一位置，不宜做算术。
#### `FileStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 position) override
```

把文件位置设到绝对偏移，等价于 `Seek(position, SEEK_SET)`。

- 参数 `position`：目标绝对偏移；必须非负，且受底层 `long` 宽度限制。
- 返回：定位成功返回 true；偏移为负、未打开或 `fseek` 失败时返回 false。
- 说明：允许定位到文件末尾之后，后续写入会在该处扩展文件，形成稀疏空洞。
#### `FileStream::Length`（方法）

```cpp
Int64 Length() const override
```

取得文件总长度。

- 返回：文件字节数；未打开或任意一步定位失败时返回 `StreamError`。
- 说明：实现会"记下当前位置 → 定位到末尾 → 取长度 → 复位"，因此不是线程安全的， 也不适合与其他线程共用一个 `FILE*` 的场景。
#### `FileStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

从文件当前位置读取最多 字节。

- 参数 `buffer`：接收缓冲，必须能容纳 字节；容量为 0 时可为 nullptr。
- 参数 `capacity`：最多读取的字节数。
- 返回：实际读取的字节数；文件末尾返回 `StreamEnd`；流不可读或 `ferror` 置位时返回 `StreamError`。
- 说明：返回值小于 时既可能是到达末尾，也可能是短读，需要定长请用 `ReadExactly`。
#### `FileStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

从文件当前位置写入 字节。

- 参数 `buffer`：待写数据； 为 0 时可为 nullptr。
- 参数 `length`：要写入的字节数。
- 返回：实际写入的字节数（可能因磁盘满等原因小于 ）；流不可写或已关闭时返回 `StreamError`。
- 说明：部分写入不会再试；错误状态留在 `FILE*` 上，可用 `Native()` 配合 `ferror` 排查。 追加模式（"a"）下写入始终发生在文件末尾，与当前位置无关。
#### `FileStream::Flush`（方法）

```cpp
bool Flush() override
```

把 C 库缓冲刷到操作系统。

- 返回：流已打开且 `fflush` 返回 0 时为 true；未打开或刷新失败时为 false。
- 说明：只保证到达内核，不保证落盘；需要持久化请自行配合 `fsync` / `FlushFileBuffers`。
#### `FileStream::Seek`（方法）

```cpp
Int64 Seek(Int64 offset, int origin) override
```

按 C 标准库基准点定位文件位置。

- 参数 `offset`：相对 的偏移，可为负；结果位置不得为负。
- 参数 `origin`：基准点，取 `SEEK_SET` / `SEEK_CUR` / `SEEK_END`。
- 返回：定位后的绝对偏移（由 `Position` 读出）；未打开、偏移超出 `long` 表示范围或 `fseek` 失败时返回 `StreamError`。
- 说明：内部把 Int64 偏移窄化为 `long`：在 Windows（LLP64）上 `long` 为 32 位， 因此大于约 2 GiB 的偏移无法可靠定位，超大文件请改用分段读取。
## ASL/IO/StreamScanKernels.h

#### `StreamScanKernels`（类型）

```cpp
class StreamScanKernels final {
```

字节流扫描内核工具。

#### `StreamScanKernels::StreamScanKernels`（方法）

```cpp
StreamScanKernels()
```

静态类，禁止实例化。

#### `StreamScanKernels::CountByte`（方法）

```cpp
static SizeType CountByte(const UInt8* data, SizeType length, UInt8 value) noexcept
```

统计指定字节出现次数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：目标字节。
- 返回：出现次数。
#### `StreamScanKernels::FindByte`（方法）

```cpp
static SizeType FindByte(const UInt8* data, SizeType length, UInt8 value) noexcept
```

查找字节首次出现位置。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：目标字节。
- 返回：下标；未找到返回 InvalidIndex。
#### `StreamScanKernels::FindSequence`（方法）

```cpp
static SizeType FindSequence(const UInt8* data, SizeType length, const UInt8* needle, SizeType needleLength) noexcept
```

查找字节序列首次出现位置。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `needle`：模式字节。
- 参数 `needleLength`：模式长度。
- 返回：下标；未找到返回 InvalidIndex。
#### `StreamScanKernels::SkipWhitespace`（方法）

```cpp
static SizeType SkipWhitespace(const UInt8* data, SizeType length, SizeType start) noexcept
```

从指定位置跳过 ASCII 空白。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `start`：起始下标。
- 返回：首个非空白下标。
#### `StreamScanKernels::ReadUInt32LE`（方法）

```cpp
static UInt32 ReadUInt32LE(const UInt8* data) noexcept
```

按小端序读取 32 位无符号整数。

- 参数 `data`：至少 4 字节输入。
- 返回：读取值。
## ASL/IO/StreamScanPerfKernels.h

#### `StreamScanPerfKernels`（类型）

```cpp
class StreamScanPerfKernels final {
```

流缓冲扫描与路径编码内核。

#### `StreamScanPerfKernels::StreamScanPerfKernels`（方法）

```cpp
StreamScanPerfKernels()
```

静态类，禁止实例化。

#### `StreamScanPerfKernels::StreamScanPerfKernelsCountByte`（方法）

```cpp
static SizeType StreamScanPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `StreamScanPerfKernels::StreamScanPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType StreamScanPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `StreamScanPerfKernels::StreamScanPerfKernelsParseUInt32`（方法）

```cpp
static bool StreamScanPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
## ASL/IO/StripTrailingSlash.h

#### `StripTrailingSlash`（类型）

```cpp
class StripTrailingSlash final {
```

去除末尾路径分隔符工具。

#### `StripTrailingSlash::StripTrailingSlash`（方法）

```cpp
StripTrailingSlash()
```

静态类，禁止实例化。

#### `StripTrailingSlash::Apply`（方法）

```cpp
static SizeType Apply(StringView path, String& output)
```

删除路径末尾多余的分隔符，保留根路径单字符。

- 参数 `path`：输入路径。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/TempDirectory.h

#### `TempDirectory`（类型）

```cpp
class TempDirectory final {
```

RAII 临时目录。

#### `TempDirectory::TempDirectory`（方法）

```cpp
TempDirectory() : TempDirectory(Path::GetTempPath(), String("xcl-"))
```

在系统临时目录创建唯一子目录。

#### `TempDirectory::TempDirectory`（方法）

```cpp
TempDirectory(const String& parent, const String& prefix)
```

在指定父目录创建唯一子目录。

- 参数 `parent`：父目录（必须已存在）。
- 参数 `prefix`：目录名前缀。
#### `TempDirectory::~TempDirectory`（方法）

```cpp
~TempDirectory()
```

析构：递归删除目录树。

#### `TempDirectory::TempDirectory`（方法）

```cpp
TempDirectory(const TempDirectory&)
```

禁止拷贝。

#### `TempDirectory::operator`（方法）

```cpp
TempDirectory& operator=(const TempDirectory&)
```

禁止拷贝赋值。

#### `TempDirectory::TempDirectory`（方法）

```cpp
TempDirectory(TempDirectory&& other) noexcept : path_(std::move(other.path_)) , valid_(other.valid_)
```

移动构造。

- 参数 `other`：源对象。
#### `TempDirectory::operator`（方法）

```cpp
TempDirectory& operator=(TempDirectory&& other) noexcept
```

移动赋值。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `TempDirectory::PathText`（方法）

```cpp
const String& PathText() const noexcept
```

目录路径。

- 返回：路径（无效时为空）。
#### `TempDirectory::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否成功创建且未被删除。

- 返回：可用时 true。
#### `TempDirectory::Combine`（方法）

```cpp
String Combine(const String& name) const
```

拼出目录内的子路径。

- 参数 `name`：相对名字。
- 返回：完整路径。
#### `TempDirectory::Discard`（方法）

```cpp
void Discard() noexcept
```

立即递归删除（幂等）。

## ASL/IO/TempNameGen.h

#### `TempNameGen`（类型）

```cpp
class TempNameGen final {
```

临时文件名生成与清洗工具。

#### `TempNameGen::TempNameGen`（方法）

```cpp
TempNameGen()
```

静态类，禁止实例化。

#### `TempNameGen::Build`（方法）

```cpp
static SizeType Build(UInt64 processId, UInt64 counter, UInt64 timestamp, String& output)
```

生成确定性的临时文件名。

- 参数 `processId`：进程号。
- 参数 `counter`：计数器。
- 参数 `timestamp`：时间戳。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `TempNameGen::BuildWithExtension`（方法）

```cpp
static SizeType BuildWithExtension(UInt64 processId, UInt64 counter, UInt64 timestamp, StringView extension, String& output)
```

生成带扩展名的临时文件名（扩展名可带或不带点）。

- 参数 `processId`：进程号。
- 参数 `counter`：计数器。
- 参数 `timestamp`：时间戳。
- 参数 `extension`：扩展名。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `TempNameGen::Sanitize`（方法）

```cpp
static SizeType Sanitize(StringView candidate, String& output)
```

把任意文本清洗为安全文件名字符。

- 参数 `candidate`：候选名称。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `TempNameGen::IsSafeName`（方法）

```cpp
static bool IsSafeName(StringView name) noexcept
```

判断名称是否不含路径分隔符且不是特殊目录名。

- 参数 `name`：候选名称。
- 返回：安全返回 true。
## ASL/IO/TextLineOps.h

#### `TextLineOps`（类型）

```cpp
class TextLineOps final {
```

行切分、公共前后缀与行号工具。

#### `TextLineOps::TextLineOps`（方法）

```cpp
TextLineOps()
```

静态类，禁止实例化。

#### `TextLineOps::SplitLines`（方法）

```cpp
static SizeType SplitLines(StringView text, StringView* lines, SizeType capacity)
```

按换行符切分文本（保留空行）。

- 参数 `text`：输入文本。
- 参数 `lines`：输出行数组。
- 参数 `capacity`：容量。
- 返回：行数，容量不足返回 0，空文本返回 0。
#### `TextLineOps::CommonPrefixLines`（方法）

```cpp
static SizeType CommonPrefixLines(StringView a, StringView b) noexcept
```

求两块文本公共行前缀行数。

- 参数 `a`：第一文本。
- 参数 `b`：第二文本。
- 返回：公共行数。
#### `TextLineOps::NumberLines`（方法）

```cpp
static SizeType NumberLines(StringView text, String& output)
```

给每行加 "1: " 形式前缀。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/IO/TextReader.h

#### `HasCharacterType`（类型）

```cpp
struct HasCharacterType : std::false_type {}
```

类型 `HasCharacterType`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType`（类型）

```cpp
struct HasCharacterType<TString, std::void_t<typename TString::CharacterType>> : std::true_type {}
```

类型 `HasCharacterType`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::StringCharacterImpl`（类型）

```cpp
struct StringCharacterImpl<TString, true> {
```

类型 `StringCharacterImpl`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::StringCharacterImpl::Type`（别名）

```cpp
using Type = typename TString::CharacterType
```

别名 `Type`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::StringCharacterImpl`（类型）

```cpp
struct StringCharacterImpl<TString, false> {
```

标准库字符串用 value_type

#### `HasCharacterType::HasCharacterType::StringCharacterImpl::Type`（别名）

```cpp
using Type = typename TString::value_type
```

别名 `Type`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::StringCharacter`（别名）

```cpp
using StringCharacter = typename StringCharacterImpl<TString>::Type
```

别名 `StringCharacter`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod`（类型）

```cpp
struct HasLengthMethod : std::false_type {}
```

类型 `HasLengthMethod`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::HasLengthMethod`（类型）

```cpp
struct HasLengthMethod<TString, std::void_t<decltype(std::declval<const TString&>().Length())>> : std::true_type
```

类型 `HasLengthMethod`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::HasLengthMethod::ViewOf`（方法）

```cpp
inline std::basic_string_view<StringCharacter<TString>> ViewOf( const TString& value) noexcept
```

函数 `ViewOf`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::HasLengthMethod::MakeString`（方法）

```cpp
inline TString MakeString( const std::basic_string<StringCharacter<TString>>& buffer)
```

用 (指针, 长度) 构造目标字符串类型

#### `HasCharacterType::HasCharacterType::HasLengthMethod::HasLengthMethod::AppendCodePoint`（方法）

```cpp
inline void AppendCodePoint(std::basic_string<CharT>& output, UInt32 codePoint)
```

把码点追加到字符缓冲区；窄串按 UTF-8 展开，双字节串按 UTF-16（含代理对）

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::HasLengthMethod::NewLineOf`（方法）

```cpp
inline const TString& NewLineOf()
```

行尾（Windows 为 CRLF，其余为 LF），按目标字符类型构造

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase`（类型）

```cpp
class TextReaderBase {
```

类型 `TextReaderBase`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::CharType`（别名）

```cpp
using CharType = Implementation::StringCharacter<TString>
```

别名 `CharType`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::TextReaderBase`（方法）

```cpp
TextReaderBase()
```

提供 `TextReaderBase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::TextReaderBase`（方法）

```cpp
TextReaderBase(const TextReaderBase&)
```

函数 `TextReaderBase`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const TextReaderBase&`。
- 返回：操作结果。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::operator`（方法）

```cpp
TextReaderBase& operator=(const TextReaderBase&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::Read`（方法）

```cpp
Int32 Read(CharType* buffer, Int32 index, Int32 count)
```

批量读；返回实际读到的字符单元数

- 参数 `buffer`：目标缓冲区。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::ReadLine`（方法）

```cpp
TString ReadLine()
```

读一行（不含行尾）；末尾且无内容时返回空串

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::ReadToEnd`（方法）

```cpp
TString ReadToEnd()
```

读到末尾

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextReaderBase::Close`（方法）

```cpp
void Close()
```

对应 .NET TextReader.Null 的廉价替身：读一个字符返回空串

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase`（类型）

```cpp
class TextWriterBase {
```

类型 `TextWriterBase`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::CharType`（别名）

```cpp
using CharType = Implementation::StringCharacter<TString>
```

别名 `CharType`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::TextWriterBase`（方法）

```cpp
TextWriterBase()
```

提供 `TextWriterBase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::TextWriterBase`（方法）

```cpp
TextWriterBase(const TextWriterBase&)
```

函数 `TextWriterBase`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const TextWriterBase&`。
- 返回：操作结果。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::operator`（方法）

```cpp
TextWriterBase& operator=(const TextWriterBase&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::NewLine`（方法）

```cpp
static const TString& NewLine()
```

行尾（Windows 上是 CRLF）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::Write`（方法）

```cpp
void Write(const TString& value)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::Write`（方法）

```cpp
void Write(Int64 value)
```

数字便捷重载：先格式化成 ASCII，再按字符写入

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::Write`（方法）

```cpp
void Write(double value)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::WriteLine`（方法）

```cpp
void WriteLine()
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::WriteLine`（方法）

```cpp
void WriteLine(const TString& value)
```

执行 `WriteLine` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::Flush`（方法）

```cpp
void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::TextWriterBase::Close`（方法）

```cpp
void Close()
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader`（类型）

```cpp
class StreamReader final : public TextReaderBase<TString, StreamReader<TString>> {
```

类型 `StreamReader`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::CharType`（别名）

```cpp
using CharType = Implementation::StringCharacter<TString>
```

别名 `CharType`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::ReaderBase`（别名）

```cpp
using ReaderBase = TextReaderBase<TString, StreamReader<TString>>
```

别名 `ReaderBase`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::ReaderBase::Read`（别名）

```cpp
using ReaderBase::Read; // 批量读重载（无参 Read 会被下面的定义遮蔽） Stream& BaseStream() noexcept
```

别名 `ReaderBase::Read`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::StreamReader`（方法）

```cpp
explicit StreamReader(Stream& source, bool leaveOpenStream = false) : stream(&source) , leaveOpen(leaveOpenStream)
```

提供 `StreamReader` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 参数 `leaveOpenStream`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::EndOfStream`（方法）

```cpp
bool EndOfStream()
```

提供 `EndOfStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::Peek`（方法）

```cpp
Int32 Peek()
```

提供 `Peek` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::Read`（方法）

```cpp
Int32 Read()
```

读一个字符单元；末尾返回 -1

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::ReadCodePoint`（方法）

```cpp
Int32 ReadCodePoint()
```

解码一个完整码点（与 TString 无关）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader::Close`（方法）

```cpp
void Close()
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter`（类型）

```cpp
class StreamWriter final : public TextWriterBase<TString, StreamWriter<TString>> {
```

类型 `StreamWriter`：职责与用法见下列公开成员。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter::CharType`（别名）

```cpp
using CharType = Implementation::StringCharacter<TString>
```

别名 `CharType`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter::WriterBase`（别名）

```cpp
using WriterBase = TextWriterBase<TString, StreamWriter<TString>>
```

别名 `WriterBase`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter::WriterBase::Write`（别名）

```cpp
using WriterBase::Write; // Write(TString) 与 Write(CharType) 并存 Stream& BaseStream() noexcept
```

别名 `WriterBase::Write`：等价于声明中的目标类型。

#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter::StreamWriter`（方法）

```cpp
explicit StreamWriter(Stream& destination, bool leaveOpenStream = false) : stream(&destination) , leaveOpen(leaveOpenStream)
```

提供 `StreamWriter` 相关的功能；具体语义见实现。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `leaveOpenStream`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter::Write`（方法）

```cpp
void Write(CharType value)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter::Flush`（方法）

```cpp
void Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter::Close`（方法）

```cpp
void Close()
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamReader`（方法）

```cpp
StreamReader(Stream&, bool) -> StreamReader<String>
```

函数 `StreamReader`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Stream&`。
- 参数 `bool`：输入参数 `bool`。
- 返回：操作结果。
#### `HasCharacterType::HasCharacterType::HasLengthMethod::StreamWriter`（方法）

```cpp
StreamWriter(Stream&, bool) -> StreamWriter<String>
```

函数 `StreamWriter`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Stream&`。
- 参数 `bool`：输入参数 `bool`。
- 返回：操作结果。
## ASL/IO/WildcardKernels.h

#### `WildcardKernels`（类型）

```cpp
class WildcardKernels final {
```

星号问号通配符匹配内核内核。

#### `WildcardKernels::WildcardKernels`（方法）

```cpp
WildcardKernels()
```

静态类，禁止实例化。

#### `WildcardKernels::Match`（方法）

```cpp
static bool Match(StringView pattern, StringView text) noexcept
```

匹配 *（任意串）与 ?（单字符）通配符。

- 参数 `pattern`：通配符模式。
- 参数 `text`：待匹配文本。
- 返回：匹配返回 true。
#### `WildcardKernels::FoldAscii`（方法）

```cpp
static char FoldAscii(char ch) noexcept
```

ASCII 字符转小写。

- 参数 `ch`：输入字符。
- 返回：小写字符。
#### `WildcardKernels::MatchIgnoreCase`（方法）

```cpp
static bool MatchIgnoreCase(StringView pattern, StringView text) noexcept
```

忽略 ASCII 大小写的通配符匹配。

- 参数 `pattern`：通配符模式。
- 参数 `text`：待匹配文本。
- 返回：匹配返回 true。
#### `WildcardKernels::HasWildcard`（方法）

```cpp
static bool HasWildcard(StringView pattern) noexcept
```

判断模式是否包含通配符。

- 参数 `pattern`：输入模式。
- 返回：包含 * 或 ? 返回 true。
## ASL/IO/Compression/Deflate.h

#### `CompressionLevel`（类型）

```cpp
enum class CompressionLevel : UInt8 {
```

System.IO.Compression.CompressionLevel 的对应枚举。

- 说明：数值沿用本文件历史定义（Optimal = 0、Fastest = 1、NoCompression = 2、 SmallestSize = 3），与 .NET 的枚举顺序不同。保留旧数值是为了不破坏已有的 强制转换与持久化数据；新代码请按名字使用，不要依赖具体数值。 与 `ASL::Compression::DeflateLevel` 的映射见 `Deflate::TranslateLevel`。
#### `Optimal`（枚举值）

```cpp
Optimal = 0
```

平衡：中等搜索深度 + 动态码表择优（默认）。

#### `Fastest`（枚举值）

```cpp
Fastest = 1
```

最快：浅搜索 + 固定码表。

#### `NoCompression`（枚举值）

```cpp
NoCompression = 2
```

不压缩，只做 stored 分块。

#### `SmallestSize`（枚举值）

```cpp
SmallestSize = 3
```

最小体积：深搜索 + 惰性匹配。

#### `CompressionMode`（类型）

```cpp
enum class CompressionMode : UInt8 {
```

流的方向：压缩还是解压。

#### `Decompress`（枚举值）

```cpp
Decompress = 0
```

从内层流读到的数据会被解压后交给调用方。

#### `Compress`（枚举值）

```cpp
Compress = 1
```

写入的数据会被压缩后转交给内层流。

#### `Deflate`（类型）

```cpp
class Deflate final {
```

DEFLATE 编解码的 IO 门面：异常语义 + .NET 风格枚举。

- 说明：真正的工作全部委托给 `ASL::Compression::Deflate`。本类只做三件事： 枚举翻译、把 bool+error 转成异常、补齐空输入这类 IO 侧约定。 定长缓冲解压（`DecompressTo`）没有在此暴露：IO 场景下调用方拿到的是 长度未知的流，先解到 List 再拷贝更符合 Stream 的语义。
#### `Deflate::TryDecompress`（方法）

```cpp
static bool TryDecompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
```

解压 DEFLATE 位流，失败返回 false（不抛异常）。

- 参数 `input`：位流起点；为 nullptr 或长度为 0 时直接返回 false。
- 参数 `inputSize`：位流字节数。
- 参数 `output`：输出容器；失败时被清空。
- 参数 `maxOutputSize`：允许的最大输出字节数，默认 256 MiB。
- 返回：解压成功返回 true。
- 说明：空输入返回 false 而不是"解出空结果"：一个零字节的流不是合法的 DEFLATE 流（至少要有一个块头 + 块结束符），把它当成功会让"文件被截断成 0 字节" 这类故障静默通过。 上限是防解压炸弹的闸门，默认值与 .NET 的 DeflateStream 常用上限对齐。
#### `Deflate::Decompress`（方法）

```cpp
static SizeType Decompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
```

解压 DEFLATE 位流，失败抛 InvalidDataException。

- 参数 `input`：位流起点。
- 参数 `inputSize`：位流字节数。
- 参数 `output`：输出容器；失败时被清空。
- 参数 `maxOutputSize`：允许的最大输出字节数。
- 返回：解压出的字节数。
- 说明：异常类型选 InvalidDataException 而不是 IoException：数据格式错误与 底层读写失败是两类问题，调用方通常只对后者做重试。
#### `Deflate::Compress`（方法）

```cpp
static void Compress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, CompressionLevel level = CompressionLevel::Optimal)
```

压缩为 DEFLATE 位流，失败抛 InvalidDataException。

- 参数 `input`：输入数据； 为 0 时可为 nullptr。
- 参数 `inputSize`：字节数。
- 参数 `output`：输出容器；成功时被覆写。
- 参数 `level`：压缩等级。
- 说明：空输入会产出一个合法的空块（2 字节），而不是空容器：gzip/zlib 容器 对"空负载"有自己的头部与校验，内层必须是完整流。 这里保留 void 返回是历史接口约定；真正的失败只有分配失败与参数非法， 无法通过返回值补救，抛异常是更诚实的表达。
#### `Deflate::TranslateLevel`（方法）

```cpp
static ::ASL::Compression::DeflateLevel TranslateLevel(CompressionLevel level) noexcept
```

把 IO 层等级翻译成本库的压缩等级。

- 参数 `level`：IO 层等级。
- 返回：对应的 `DeflateLevel`。
#### `DeflateStream`（类型）

```cpp
class DeflateStream : public Stream {
```

把 DEFLATE 编解码包装成 `Stream`，边读边解、边写边压。

- 说明：底层是 `ASL::Compression::DeflateEncoder` / `DeflateDecoder`，因此 内存占用与总量无关：写模式攒够一块（64 KiB）就压一块并立刻转交内层流； 读模式每次只从内层取 4 KiB，解出多少交付多少。 历史实现是"整段缓冲"（Flush 时一次性压缩、首次 Read 时一次性解压）， 处理大文件时峰值内存等于数据量，这里换成了真正的增量实现。 不接管内层流的生命周期。
#### `DeflateStream::DeflateStream`（方法）

```cpp
DeflateStream(Stream& innerStream, CompressionMode compressionMode, CompressionLevel compressionLevel = CompressionLevel::Optimal) : inner(&innerStream) , mode(compressionMode) , encoder(Deflate::TranslateLevel(compressionLevel), ::ASL::Compression::DeflateEncoder::DefaultBlockSize) , decoder(0) ...
```

绑定内层流并指定方向。

- 参数 `innerStream`：内层流，必须活得比本对象长。
- 参数 `compressionMode`：压缩或解压。
- 参数 `compressionLevel`：压缩等级，解压模式下忽略。
#### `DeflateStream::~DeflateStream`（方法）

```cpp
~DeflateStream() override
```

写模式下自动收尾；析构期间不传播异常。

#### `DeflateStream::DeflateStream`（方法）

```cpp
DeflateStream(const DeflateStream&)
```

构造 `DeflateStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DeflateStream&`。
#### `DeflateStream::operator`（方法）

```cpp
DeflateStream& operator=(const DeflateStream&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const DeflateStream&`。
- 返回：操作结果。
#### `DeflateStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

解压模式可读。

- 返回：构造时传入 Decompress 则为 true。
#### `DeflateStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

压缩模式可写。

- 返回：构造时传入 Compress 则为 true。
#### `DeflateStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

不支持随机定位。

- 返回：恒为 false。
#### `DeflateStream::Position`（方法）

```cpp
Int64 Position() const override
```

当前解压进度。

- 返回：解压模式下已交付的字节数；压缩模式返回 -1（无意义）。
#### `DeflateStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

不支持随机定位。

- 参数 `position`：忽略。
- 返回：恒为 false。
#### `DeflateStream::Length`（方法）

```cpp
Int64 Length() const override
```

总长度未知。

- 返回：恒为 -1。
- 说明：解压前无法知道原始长度（DEFLATE 流里没有长度字段），压缩模式下的长度 也要等收尾之后才能确定，因此统一返回 -1 而不是"猜一个"。
#### `DeflateStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

从解压结果里读一段数据。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：最多读取的字节数。
- 返回：实际读到的字节数；流结束返回 `StreamEnd`； 压缩模式下调用返回 `StreamError`。
- 说明：只在已解出的数据耗尽时才向内层流要下一批（4 KiB 压缩数据），因此峰值 内存是"4 KiB 压缩数据展开后的量"，而不是整个文件的原始大小。 内层读到结尾仍未见到 BFINAL 块时抛 InvalidDataException：截断的压缩流 不能当正常结束处理。
#### `DeflateStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

追加待压缩数据，凑满一块就立即压给内层流。

- 参数 `buffer`：源数据。
- 参数 `length`：字节数。
- 返回：已接受的字节数；解压模式或已收尾时返回 `StreamError`。
- 说明：不再像旧实现那样把全部输入攒到 Flush：块边界由编码器按 64 KiB 自动决定， 数据一到就压缩，内存与总量无关。写入失败（内层流拒绝）时返回 StreamError， 但已经进入编码器的字节无法撤回，与 .NET 的 DeflateStream 行为一致。
#### `DeflateStream::Flush`（方法）

```cpp
bool Flush() override
```

把缓冲中的数据压成一个非最终块并写出，再刷新内层流。

- 返回：恒为 true；内层流写失败时抛 IoException。
#### `DeflateStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

不支持随机定位。

- 参数 `offset`：忽略。
- 参数 `origin`：忽略。
- 返回：恒为 `StreamError`。
## ASL/IO/Compression/DeltaCoding.h

#### `IsValidFixedWidth`（方法）

```cpp
inline bool IsValidFixedWidth(UInt32 width) noexcept
```

宽度是否为受支持的定宽字节数（1/2/4/8）。

- 说明：只允许 2 的幂宽度，是为了与常见机器字长及已有二进制格式对齐； 宽度 3/5/6/7 既不与任何原生类型吻合，也会让 2^(8w) 的环绕掩码 变得不直观，故直接判非法，避免"看似能编、实则两端不一致"。
#### `FixedWidthMask`（方法）

```cpp
inline UInt64 FixedWidthMask(UInt32 width) noexcept
```

宽度 w 对应的环绕掩码：低 8w 位为 1。

- 说明：width = 8 时 1 << 64 是未定义行为，必须单独返回全 1； 其它宽度下 (1 << 8w) - 1 正好给出模 2^(8w) 的按位与掩码。
#### `AppendVarint`（方法）

```cpp
inline void AppendVarint(Collections::List<Byte>& output, UInt64 value)
```

把一个 UInt64 以 LEB128 varint 追加到输出末尾。

- 说明：先在栈上小缓冲里编码再整体追加：varint 没有自描述长度， 逐字节 PushBack 也是等价的，但集中一次写出更容易保证 "要么全写、要么不写"，不会在中途失败时留下半截值。
#### `ReadVarint`（方法）

```cpp
inline bool ReadVarint(const Collections::List<Byte>& encoded, SizeType& offset, UInt64& value) noexcept
```

从 encoded[offset..] 读一个 varint，成功则推进 offset。

- 返回：截断、越界或溢出时 false，且不修改 offset / value。
#### `DeltaCoding`（类型）

```cpp
class DeltaCoding final {
```

无损差分前置变换集合：字节模差分、XOR 差分、定宽整数差分、 Frame-of-Reference。所有方法静态无状态，可单独使用，也可串接在 Huffman / LZ / RLE 之前以提高后续压缩率。

#### `DeltaCoding::EncodeBytes`（方法）

```cpp
static Collections::List<Byte> EncodeBytes(const Collections::List<Byte>& input)
```

字节差分：首元素原样保留，其后 encoded[i] = (input[i] - input[i-1]) mod 256。

- 参数 `input`：原始字节序列；空输入返回空列表。
- 返回：差分后的字节序列，长度与输入相同。
- 说明：保留首元素作为基准，否则解码端无从起步。用模 256 环绕而不是饱和 减法，是为了让变换双射（每个字节序列都有唯一的编码与解码）， 从而保证往返无损。
#### `DeltaCoding::DecodeBytes`（方法）

```cpp
static Collections::List<Byte> DecodeBytes(const Collections::List<Byte>& encoded)
```

字节差分逆变换：restored[i] = (encoded[i] + restored[i-1]) mod 256。

- 参数 `encoded`：差分字节序列；空输入返回空列表。
- 返回：还原后的原始字节序列。
- 说明：字节序列本身没有结构性约束，任何字节串都是合法编码； 因此唯一的退化情形是空输入（返回空列表）。逐步累加同样依赖 Byte 的模 256 回绕，与编码端严格对称。
#### `DeltaCoding::EncodeXor`（方法）

```cpp
static Collections::List<Byte> EncodeXor(const Collections::List<Byte>& input)
```

异或差分：首元素原样保留，其后 encoded[i] = input[i] ^ input[i-1]。

- 参数 `input`：原始字节序列；空输入返回空列表。
- 返回：异或差分后的字节序列，长度与输入相同。
- 说明：XOR 差分也是双射（a ^ b 的逆仍是 a ^ b），但对"高位稳定、低位变化" 的数据更友好：相同前缀会产生大量 0 字节，利于后续 RLE / LZ。
#### `DeltaCoding::DecodeXor`（方法）

```cpp
static Collections::List<Byte> DecodeXor(const Collections::List<Byte>& encoded)
```

异或差分逆变换：restored[i] = encoded[i] ^ restored[i-1]。

- 参数 `encoded`：异或差分字节序列；空输入返回空列表。
- 返回：还原后的原始字节序列。
- 说明：与 `EncodeXor` 完全对称；异或自身即逆运算， 同样只需保留首元素作为递推起点。
#### `DeltaCoding::EncodeFixed`（方法）

```cpp
static Collections::List<Byte> EncodeFixed(UInt32 width, const Collections::List<UInt64>& values)
```

定宽整数差分：首元素原样写为 width 字节大端基准，其后每个元素写 (values[i] - values[i-1]) mod 2^(8*width) 的 width 字节大端差值。

- 参数 `width`：字段宽度，必须为 1/2/4/8。
- 参数 `values`：UInt64 序列；空输入返回空列表。
- 返回：长度为 values.Count() * width 的字节序列；宽度非法返回空列表。
- 说明：大端读写直接复用 `Buffers::VariableLength::EncodeFixedBigEndian`， 与库内其它二进制格式保持一致。超出宽度的位按定宽字段语义截断， 两端都以截断后的值作为下一轮基准，保证往返一致。
#### `DeltaCoding::TryDecodeFixed`（方法）

```cpp
static bool TryDecodeFixed(UInt32 width, const Collections::List<Byte>& encoded, Collections::List<UInt64>& values)
```

定宽整数差分逆变换：逐字段还原基准与差值，以 (prev + diff) mod 2^(8*width) 递推。

- 参数 `width`：字段宽度，必须为 1/2/4/8。
- 参数 `encoded`：差分字节序列。
- 参数 `values`：输出列表；成功时写入还原结果，失败时不修改。
- 返回：输入合法返回 true；否则返回 false。
- 说明：先验长度：空数据、宽度非法、长度不是 width 的整数倍全部直接 false。 全程在临时列表上解码，全部成功后才移动赋值，失败时 保持原样（不写脏）。
#### `DeltaCoding::EncodeFor`（方法）

```cpp
static Collections::List<Byte> EncodeFor(const Collections::List<UInt64>& values)
```

Frame-of-Reference 编码：依次写入 元素个数(varint)、最小值(varint)、 每个元素相对最小值的非负差(varint)。

- 参数 `values`：UInt64 序列；空输入返回空列表。
- 返回：[count][min][diff...] 的字节序列。
- 说明：先写个数，解码端才能在读取差值前预留容量并校验后续字节是否够用； 差值非负（因为基准是最小值），所以可直接用无符号 varint， 不必像 ZigZag 那样为负数额外花费符号位。
#### `DeltaCoding::TryDecodeFor`（方法）

```cpp
static bool TryDecodeFor(const Collections::List<Byte>& encoded, Collections::List<UInt64>& values)
```

Frame-of-Reference 逆变换，严格校验 varint 截断、个数越界、加法溢出与尾部垃圾。

- 参数 `encoded`：FOR 编码字节序列。
- 参数 `values`：输出列表；成功时写入还原结果，失败时不修改。
- 返回：输入合法返回 true；否则返回 false。
- 说明：count 必须不超过剩余字节数，因为每个差值至少占 1 字节 varint； 这条检查同时把 count 限制在 SizeType 可表示范围内，防止恶意 varint 触发超大 Reserve。base + diff 用差值大于 (max - base) 判断 溢出，避免无符号回绕产生"看起来成功但值错了"的结果。
#### `DeltaCoding::CompressionRatio`（方法）

```cpp
static Float64 CompressionRatio(const Collections::List<Byte>& input)
```

评估单调递增序列经 FOR 编码后的体积比：encoded.Count() / input.Count()。

- 参数 `input`：单调递增 UInt64 序列的大端字节表示。
- 返回：FOR 编码体积与原字节数之比；空输入为 0.0。
- 说明：输入按"连续的 8 字节大端 UInt64"解释（即单调递增序列被存成 UInt64 后的字节流），不足 8 字节的尾部无法构成完整元素，解码时忽略， 但按 API 约定仍计入分母。空输入返回 0.0，避免除零。
## ASL/IO/Compression/GZip.h

#### `Adler32`（方法）

```cpp
inline UInt32 Adler32(const Byte* data, SizeType length) noexcept
```

Adler-32（RFC 1950 的校验和）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendUInt32LE`（方法）

```cpp
inline void AppendUInt32LE(Collections::List<Byte>& output, UInt32 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendUInt32BE`（方法）

```cpp
inline void AppendUInt32BE(Collections::List<Byte>& output, UInt32 value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt32LE`（方法）

```cpp
inline UInt32 ReadUInt32LE(const Byte* data) noexcept
```

执行 `ReadUInt32LE` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt32BE`（方法）

```cpp
inline UInt32 ReadUInt32BE(const Byte* data) noexcept
```

执行 `ReadUInt32BE` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GZip`（类型）

```cpp
class GZip {
```

类型 `GZip`：职责与用法见下列公开成员。

#### `GZip::Compress`（方法）

```cpp
static void Compress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, CompressionLevel level = CompressionLevel::Optimal, const String& originalName = String())
```

压缩为 gzip 格式；originalName 会写进 FNAME 字段（可为空）

#### `GZip::TryDecompress`（方法）

```cpp
static bool TryDecompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, String* originalName = nullptr, SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
```

解压；校验 CRC32 与 ISIZE，损坏时返回 false

#### `GZip::Decompress`（方法）

```cpp
static SizeType Decompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, String* originalName = nullptr, SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
```

函数 `Decompress`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `inputSize`：输入参数 `inputSize`。
- 参数 `output`：输入参数 `output`。
- 参数 `originalName`：输入参数 `originalName`。
- 参数 `maxOutputSize`：输入参数 `maxOutputSize`。
- 返回：操作结果。
#### `GZip::CompressFile`（方法）

```cpp
static bool CompressFile(const String& sourcePath, const String& destinationPath, CompressionLevel level = CompressionLevel::Optimal)
```

文件级便利函数

#### `GZip::DecompressFile`（方法）

```cpp
static bool DecompressFile(const String& sourcePath, const String& destinationPath)
```

提供 `DecompressFile` 相关的功能；具体语义见实现。

- 参数 `sourcePath`：其类型与用途由方法签名决定。
- 参数 `destinationPath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZLib`（类型）

```cpp
class ZLib {
```

类型 `ZLib`：职责与用法见下列公开成员。

#### `ZLib::Compress`（方法）

```cpp
static void Compress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, CompressionLevel level = CompressionLevel::Optimal)
```

函数 `Compress`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `inputSize`：输入参数 `inputSize`。
- 参数 `output`：输入参数 `output`。
- 参数 `level`：输入参数 `level`。
- 返回：操作结果。
#### `ZLib::TryDecompress`（方法）

```cpp
static bool TryDecompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
```

函数 `TryDecompress`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `inputSize`：输入参数 `inputSize`。
- 参数 `output`：输入参数 `output`。
- 参数 `maxOutputSize`：输入参数 `maxOutputSize`。
- 返回：操作结果。
#### `ZLib::Decompress`（方法）

```cpp
static SizeType Decompress(const Byte* input, SizeType inputSize, Collections::List<Byte>& output, SizeType maxOutputSize = static_cast<SizeType>(256) * 1024 * 1024)
```

函数 `Decompress`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `inputSize`：输入参数 `inputSize`。
- 参数 `output`：输入参数 `output`。
- 参数 `maxOutputSize`：输入参数 `maxOutputSize`。
- 返回：操作结果。
#### `GZipDecoderState`（类型）

```cpp
enum class GZipDecoderState : UInt8 {
```

gzip 流式解码器状态。

#### `NeedHeader`（枚举值）

```cpp
NeedHeader = 0
```

正在收集成员头（10 字节固定头 + FEXTRA/FNAME/FCOMMENT/FHCRC）。

#### `Inflating`（枚举值）

```cpp
Inflating = 1
```

头已解析，DEFLATE 增量解码中。

#### `Trailer`（枚举值）

```cpp
Trailer = 2
```

deflate 完成，正在收集 8 字节尾部（CRC32 + ISIZE）。

#### `BetweenMembers`（枚举值）

```cpp
BetweenMembers = 3
```

至少一个成员完成；后续字节是下一成员或尾部无关数据。

#### `Finished`（枚举值）

```cpp
Finished = 4
```

Finish 已调用，流正常收尾。

#### `Failed`（枚举值）

```cpp
Failed = 5
```

不可恢复错误（格式错 / CRC 或 ISIZE 不符 / 截断 / 超限）。

#### `GZipDecoder`（类型）

```cpp
class GZipDecoder final {
```

gzip 流式解码器：分块喂入、增量产出，暴露已消费字节数以定位串联 成员与尾部无关数据（RFC 1952）。

- 说明：与 `GZip::TryDecompress`（一次性）的差异： 1. 数据分块 Write/Finish，产出随到随交付——调用方不必整段缓冲； 2. `TotalConsumedBytes()` 报告已定位的压缩流字节数（含头/数据/尾）， 串联成员（RFC 1952 第 2.2 节）自动逐个解码，尾部非 gzip 数据经 `TakeTrailingBytes` 交还调用方； 3. 输出在成员尾部校验**之前**交付——CRC32/ISIZE 只在成员末尾才能验证， 校验失败时之前交付的字节应视为无效（与 .NET GZipStream 的中途抛错 语义一致）。需要"验证后才可用"的调用方自行缓冲。 DEFLATE 增量解码复用 `ASL::Compression::DeflateDecoder`（含 TakeUnconsumedInput 定位 deflate 流末尾）；本类只做容器层。
#### `GZipDecoder::GZipDecoder`（方法）

```cpp
explicit GZipDecoder(SizeType maxOutputBytes = static_cast<SizeType>(256) * 1024 * 1024, bool enforceOutputLimit = true) : deflate_(maxOutputBytes, enforceOutputLimit) , deflateLimit_(maxOutputBytes) , deflateEnforceLimit_(enforceOutputLimit)
```

构造：解码上限透传给底层 DEFLATE 解码器。

- 参数 `maxOutputBytes`：允许的最大输出字节数（累计，默认 256 MiB 与一次性接口对齐）。
- 参数 `enforceOutputLimit`：true 时上限严格执行（默认）。
#### `GZipDecoder::Reset`（方法）

```cpp
void Reset()
```

复位到初始状态，可复用解码下一个独立流。

#### `GZipDecoder::Write`（方法）

```cpp
bool Write(const Byte* data, SizeType length, Collections::List<Byte>& output, String& error)
```

喂入一段压缩数据，尽可能多地解出内容并追加到 output。

- 参数 `data`：压缩数据；length 为 0 时可为 nullptr。
- 参数 `length`：字节数。
- 参数 `output`：解压输出（追加；成员尾部校验前为暂定数据）。
- 参数 `error`：失败原因；成功时被清空。
- 返回：未进入 Failed 状态时返回 true。
#### `GZipDecoder::Finish`（方法）

```cpp
bool Finish(Collections::List<Byte>& output, String& error)
```

声明输入结束：排空内部缓冲并做最终校验。

- 参数 `output`：剩余解压输出（追加）。
- 参数 `error`：失败原因；成功时被清空。
- 返回：流正常收尾返回 true；截断/未出现任何成员返回 false。
- 说明：BetweenMembers 状态（成员收齐、无更多数据）→ Finished 成功； 其余状态（头没收全 / deflate 未完 / 尾部不足 8 字节）→ 截断失败； 一个成员都没出现 → 失败（RFC 1952 要求至少一个成员）。
#### `GZipDecoder::GetState`（方法）

```cpp
GZipDecoderState GetState() const noexcept
```

当前状态。

#### `GZipDecoder::IsFailed`（方法）

```cpp
bool IsFailed() const noexcept
```

是否处于不可恢复错误状态。

#### `GZipDecoder::TotalConsumedBytes`（方法）

```cpp
UInt64 TotalConsumedBytes() const noexcept
```

已定位的压缩流字节数（完整成员的头+数据+尾之和）。

- 返回：用于在原始流上切片：串联成员逐个定位、尾部无关数据的起点即此值。 尚未完成的成员不计入。
#### `GZipDecoder::MemberCount`（方法）

```cpp
UInt32 MemberCount() const noexcept
```

已完成的成员数。

#### `GZipDecoder::TotalOutputBytes`（方法）

```cpp
UInt64 TotalOutputBytes() const noexcept
```

累计解压输出字节数。

#### `GZipDecoder::OriginalName`（方法）

```cpp
const String& OriginalName() const noexcept
```

最近一个成员的 FNAME 字段（未携带时为空串）。

#### `GZipDecoder::TakeTrailingBytes`（方法）

```cpp
bool TakeTrailingBytes(Collections::List<Byte>& out)
```

取出尾部无关数据（Finished 后非 gzip 的残余字节）。

- 参数 `out`：接收字节；调用前被覆写。
- 返回：存在尾部数据返回 true。
#### `GZipStream`（类型）

```cpp
class GZipStream : public Stream {
```

类型 `GZipStream`：职责与用法见下列公开成员。

#### `GZipStream::GZipStream`（方法）

```cpp
GZipStream(Stream& innerStream, CompressionMode compressionMode, CompressionLevel compressionLevel = CompressionLevel::Optimal) : inner(&innerStream) , mode(compressionMode) , level(compressionLevel) , readPosition(0) , finalized(false)
```

构造 `GZipStream`：按参数初始化实例。

- 参数 `innerStream`：输入参数 `innerStream`。
- 参数 `compressionMode`：输入参数 `compressionMode`。
- 参数 `compressionLevel`：输入参数 `compressionLevel`。
#### `GZipStream::~GZipStream`（方法）

```cpp
~GZipStream() override
```

提供 `~GZipStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GZipStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GZipStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GZipStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GZipStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GZipStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

函数 `SetPosition`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 position`。
- 返回：操作结果。
#### `GZipStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `GZipStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GZipStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GZipStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GZipStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

函数 `Seek`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 offset`。
- 参数 `arg2`：输入参数 `int origin`。
- 返回：操作结果。
#### `ZLibStream`（类型）

```cpp
class ZLibStream : public Stream {
```

类型 `ZLibStream`：职责与用法见下列公开成员。

#### `ZLibStream::ZLibStream`（方法）

```cpp
ZLibStream(Stream& innerStream, CompressionMode compressionMode, CompressionLevel compressionLevel = CompressionLevel::Optimal) : inner(&innerStream) , mode(compressionMode) , level(compressionLevel) , readPosition(0) , finalized(false)
```

构造 `ZLibStream`：按参数初始化实例。

- 参数 `innerStream`：输入参数 `innerStream`。
- 参数 `compressionMode`：输入参数 `compressionMode`。
- 参数 `compressionLevel`：输入参数 `compressionLevel`。
#### `ZLibStream::~ZLibStream`（方法）

```cpp
~ZLibStream() override
```

提供 `~ZLibStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZLibStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZLibStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZLibStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZLibStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZLibStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

函数 `SetPosition`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 position`。
- 返回：操作结果。
#### `ZLibStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ZLibStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZLibStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZLibStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZLibStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

函数 `Seek`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 offset`。
- 参数 `arg2`：输入参数 `int origin`。
- 返回：操作结果。
## ASL/IO/Compression/Huffman.h

#### `HuffmanCode`（类型）

```cpp
struct HuffmanCode final {
```

一个 canonical Huffman 码字。`Code` 按 MSB 对齐存放在 UInt64 的低 `Length` 位中；`Length` 为 0 表示该符号不在码表中（频率 0）。

- 说明：长度上限 64 与 `UInt64` 的宽度一致：canonical 码字最长不会超过 存储它的整数位数，否则无法在固定 64 位内表示一个码字。
#### `HuffmanCode::Code`（字段）

```cpp
UInt64 Code
```

码字数值，只有低 `Length` 位有效。

#### `HuffmanCode::Length`（字段）

```cpp
UInt8 Length
```

码字位长，0 表示符号未参与编码；有效范围 0..64。

#### `HuffmanTreeNode`（类型）

```cpp
struct HuffmanTreeNode final {
```

Huffman 树节点；叶子用 `Symbol` >= 0 标识，内部节点为 -1。

#### `HuffmanTreeNode::Frequency`（字段）

```cpp
UInt64 Frequency
```

字段 `Frequency`：保存所属类型的状态。

#### `HuffmanTreeNode::Symbol`（字段）

```cpp
Int32 Symbol
```

字段 `Symbol`：保存所属类型的状态。

#### `HuffmanTreeNode::Left`（字段）

```cpp
Int32 Left
```

字段 `Left`：保存所属类型的状态。

#### `HuffmanTreeNode::Right`（字段）

```cpp
Int32 Right
```

字段 `Right`：保存所属类型的状态。

#### `HuffmanNodeComparer`（类型）

```cpp
struct HuffmanNodeComparer final {
```

最小堆比较器：频率小者优先，频率相同用 `Order` 小者优先。

- 说明：频率相同时若不固定次序，堆的实现细节会左右码长分配，导致同一输入 在不同 STL 上产生不同码表。用 (frequency, order) 双键消除这种不确定性。
#### `HuffmanNodeComparer::Nodes`（字段）

```cpp
const std::vector<HuffmanTreeNode>* Nodes
```

字段 `Nodes`：保存所属类型的状态。

#### `HuffmanNodeComparer::operator`（方法）

```cpp
bool operator()(Int32 a, Int32 b) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `HuffmanSymbolLess`（方法）

```cpp
inline bool HuffmanSymbolLess(UInt8 leftLength, Int32 leftSymbol, UInt8 rightLength, Int32 rightSymbol) noexcept
```

按 (码长, 符号值) 排序，canonical 分配的硬性次序。

#### `BuildHuffmanLengths`（方法）

```cpp
inline void BuildHuffmanLengths(const UInt64 frequency[256], UInt8 lengths[256])
```

从频率表求每个符号的 Huffman 码长，写入 。

- 参数 `frequency`：256 项频率表，允许为 0。
- 参数 `lengths`：输出：256 项码长表，调用方需清零或覆盖全部项。
- 说明：三个退化情形： 1. 全 0 频率：无法从频率推断"哪些符号出现过"，于是给全部 256 个符号 等长的 8 bit 码（canonical 分配后恰好是 code == symbol 的恒等码）， 任意字节都能编解码； 2. 单符号：Huffman 树只有一个叶子，强制给 1 bit，保证码长至少为 1 （0 bit 码无法在数据流中区分两个相邻符号）； 3. 树深超过 64：UInt64 装不下更长的 canonical 码，退回情形 1 的 8 bit 等长码以保证正确性（牺牲压缩率，不牺牲往返一致性）。
#### `AssignCanonicalCodes`（方法）

```cpp
inline void AssignCanonicalCodes(const UInt8 lengths[256], HuffmanCode codes[256])
```

依据码长表分配 canonical 码字（Huffman 树形状不再参与）。

- 参数 `lengths`：256 项码长表。
- 参数 `codes`：输出：256 项码字表，全部项都会被覆盖。
- 说明：规则：按 (length, symbol) 升序，首码字为 0；每遇到一个更长码长， 当前码字左移 (新长度 - 旧长度) 位，随后 +1。这样生成的码字集合 前缀无关，且与树的具体左右摆放无关，解码端只靠码长表即可还原。
#### `HuffmanEncoder`（类型）

```cpp
class HuffmanEncoder final {
```

canonical Huffman 编码器：由 256 项频率表构造码表，并把字节流按 MSB-first 打包为压缩后的字节流。

- 说明：典型用法：先用样本统计出 frequency，构造编码器，把 `CodeTable()` 和 `CodeLengths()` 随数据一起交给解码端，再调用 `Encode()`。 编解码两端必须使用同一份频率表构造出的码表。
#### `HuffmanEncoder::HuffmanEncoder`（方法）

```cpp
explicit HuffmanEncoder(const UInt64 frequency[256])
```

由频率表构造 canonical 码表。

- 参数 `frequency`：256 项频率表；项值为 0 表示该符号不参与编码。
- 说明：频率相同按符号值 tie-break，保证不同实现得到相同码长。全 0、单符号、 超深树等退化情形的处理见 `Implementation::BuildHuffmanLengths`。
#### `HuffmanEncoder::Encode`（方法）

```cpp
Collections::List<Byte> Encode(const Byte* data, SizeType length) const
```

把数据编码为 MSB-first 的字节流。

- 参数 `data`：输入字节起点。
- 参数 `length`：输入字节数。
- 返回：压缩后的字节列表；末尾不足 8 位补 0。
- 说明：前置条件：数据中出现的每个字节在构造频率表里都应为正频率（全 0 频率 的退化表除外，那时所有符号都有 8 bit 码）。空的 或 为 0 返回空列表。 解码时必须传入精确有效位数，计算方法见类级注释的"末尾填充 bit"。
#### `HuffmanEncoder::CodeTable`（方法）

```cpp
const HuffmanCode* CodeTable() const noexcept
```

返回 256 项只读码字表，供解码端构造 `HuffmanDecoder`。

- 返回：指向内部 256 项数组的指针，生命周期与编码器相同。
#### `HuffmanEncoder::CodeLengths`（方法）

```cpp
const UInt8* CodeLengths() const noexcept
```

返回 256 项只读码长表（每项 0..64），随码字表一起传给解码端。

- 返回：指向内部 256 项数组的指针，生命周期与编码器相同。
- 说明：解码端可用它计算精确有效位数：sum_i CodeLengths()[data[i]]。
#### `HuffmanDecoder`（类型）

```cpp
class HuffmanDecoder final {
```

canonical Huffman 解码器：用 256 项码字表 + 码长表重建 first-code/index 加速表，逐 bit（MSB-first）还原字节流。

- 说明：解码复杂度 O(bitLength)，每读一个 bit 只做一次区间比较，不需要遍历树， 这正是 canonical 码相对"存整棵树"方案的核心优势（first-code/index 表是 DEFLATE RFC 1951 第 3.2.2 节的标准做法）。
#### `HuffmanDecoder::HuffmanDecoder`（方法）

```cpp
HuffmanDecoder(const HuffmanCode table[256], const UInt8 lengths[256])
```

由编码端的码字表与码长表构造解码加速表。

- 参数 `table`：编码器返回的 256 项码字表。
- 参数 `lengths`：编码器返回的 256 项码长表。
- 说明：传入的指针内容会被立即复制，调用方随后释放也能正常工作。
#### `HuffmanDecoder::Decode`（方法）

```cpp
bool Decode(const Byte* bitstream, SizeType bitLength, Collections::List<Byte>& out) const
```

从 MSB-first 位流解码 个 bit。

- 参数 `bitstream`：位流起点；调用方需保证有 ceil(bitLength/8) 个字节。
- 参数 `bitLength`：精确有效位数，不必是 8 的倍数。0 表示空输入。
- 参数 `out`：解码出的字节追加到该列表（不清空，便于拼接多段）。
- 返回：全部 bit 成功匹配返回 true；遇到非法码字返回 false。
- 说明：只消费前 个 bit，因此 Encode 写入的末尾 填充位不会变成额外符号。区间内一旦累积位数超过 maxLength 仍无匹配， 说明码表不一致或数据损坏，返回 false；结尾残留不完整码字同样返回 false —— 因为精确 bitLength 一定结束在码字边界上，残留即意味着损坏。
## ASL/IO/Compression/Lz4.h

#### `Lz4`（类型）

```cpp
class Lz4 final {
```

LZ4 块格式编解码。

#### `Lz4::MinimumMatch`（字段）

```cpp
static constexpr SizeType MinimumMatch = 4
```

最小匹配长度。

#### `Lz4::MaximumOffset`（字段）

```cpp
static constexpr SizeType MaximumOffset = 65535
```

offset 字段能表达的最大回溯距离。

#### `Lz4::LastLiterals`（字段）

```cpp
static constexpr SizeType LastLiterals = 5
```

最后若干字节必须原样输出，不参与匹配。

#### `Lz4::MatchFindLimit`（字段）

```cpp
static constexpr SizeType MatchFindLimit = 12
```

最后一个 match 必须在这个距离之前开始。

#### `Lz4::MaxCompressedLength`（方法）

```cpp
static SizeType MaxCompressedLength(SizeType length) noexcept
```

压缩后长度的上界。

- 参数 `length`：原始字节数。
- 返回：最坏情况下的压缩长度。
#### `Lz4::Compress`（方法）

```cpp
static Collections::List<Byte> Compress(const void* data, SizeType length)
```

LZ4 块压缩。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：压缩结果（输入为空时为空）。
#### `Lz4::Decompress`（方法）

```cpp
static bool Decompress(const void* data, SizeType length, Collections::List<Byte>& output, SizeType maxOutputSize = 0)
```

LZ4 块解压，输出追加到 。

- 参数 `data`：压缩数据起点。
- 参数 `length`：压缩字节数。
- 参数 `output`：输出列表；失败时不修改。
- 参数 `maxOutputSize`：允许的最大解压字节数，0 表示不限制。 **处理不可信输入时务必传入上限**：一个 200KB 的构造流可以合法地解出 50MB 以上 （match 长度用 255 累加扩展），不设上限等于把内存交给对方控制。
- 返回：格式非法或超出上限时 false。
#### `Lz4::TryDecompress`（方法）

```cpp
static bool TryDecompress(const void* data, SizeType length, Collections::List<Byte>& restored, SizeType maxOutputSize = 0)
```

LZ4 块解压到新列表。

- 参数 `data`：压缩数据起点。
- 参数 `length`：压缩字节数。
- 参数 `restored`：输出；失败时不修改。
- 参数 `maxOutputSize`：允许的最大解压字节数，0 表示不限制。
- 返回：格式非法或超出上限时 false。
## ASL/IO/Compression/Lz4Frame.h

#### `Lz4FrameBlockMode`（类型）

```cpp
enum class Lz4FrameBlockMode : UInt8 {
```

类型 `Lz4FrameBlockMode`：职责与用法见下列公开成员。

#### `Independent`（枚举值）

```cpp
Independent = 0
```

枚举值 `Independent`。

#### `Linked`（枚举值）

```cpp
Linked = 1
```

枚举值 `Linked`。

#### `Lz4FrameOptions`（类型）

```cpp
struct Lz4FrameOptions final {
```

类型 `Lz4FrameOptions`：职责与用法见下列公开成员。

#### `Lz4FrameOptions::BlockMode`（字段）

```cpp
Lz4FrameBlockMode BlockMode = Lz4FrameBlockMode::Independent
```

字段 `BlockMode`：保存所属类型的状态。

#### `Lz4FrameOptions::BlockChecksum`（字段）

```cpp
bool BlockChecksum = false
```

字段 `BlockChecksum`：保存所属类型的状态。

#### `Lz4FrameOptions::ContentChecksum`（字段）

```cpp
bool ContentChecksum = false
```

字段 `ContentChecksum`：保存所属类型的状态。

#### `Lz4FrameOptions::IncludeContentSize`（字段）

```cpp
bool IncludeContentSize = true
```

字段 `IncludeContentSize`：保存所属类型的状态。

#### `Lz4FrameOptions::BlockSize`（字段）

```cpp
SizeType BlockSize = 64 * 1024
```

字段 `BlockSize`：保存所属类型的状态。

#### `Lz4Frame`（类型）

```cpp
class Lz4Frame final {
```

类型 `Lz4Frame`：职责与用法见下列公开成员。

#### `Lz4Frame::Compress`（方法）

```cpp
static Collections::List<Byte> Compress( Collections::Span<const Byte> input, const Lz4FrameOptions& options = Lz4FrameOptions())
```

函数 `Compress`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `Lz4Frame::TryDecompress`（方法）

```cpp
static bool TryDecompress( Collections::Span<const Byte> frame, Collections::List<Byte>& output, SizeType maxOutputSize = 0)
```

函数 `TryDecompress`：按参数完成对应操作。

- 参数 `frame`：输入参数 `frame`。
- 参数 `output`：输入参数 `output`。
- 参数 `maxOutputSize`：输入参数 `maxOutputSize`。
- 返回：操作结果。
## ASL/IO/Compression/Lzw.h

#### `LzwBitWriter`（类型）

```cpp
class LzwBitWriter {
```

类型 `LzwBitWriter`：职责与用法见下列公开成员。

#### `LzwBitWriter::LzwBitWriter`（方法）

```cpp
explicit LzwBitWriter(Collections::List<Byte>& destination) noexcept : output(destination) , buffer(0) , bufferedBits(0)
```

构造。

- 参数 `destination`：接收字节的输出列表。
#### `LzwBitWriter::Write`（方法）

```cpp
void Write(UInt16 code, SizeType count)
```

写入一个码字的高 位（MSB-first）。

- 参数 `code`：码字值（0..4095）。
- 参数 `count`：码宽，9..12。
#### `LzwBitWriter::Flush`（方法）

```cpp
void Flush()
```

把不足一字节的残余位补 0 后写出（解码端按同样的 0 填充校验）。

#### `Lzw`（类型）

```cpp
class Lzw final {
```

LZW 字典压缩（Welch 1984，GIF/TIFF 码表布局，12 位码宽上限）。

#### `Lzw::ClearCode`（字段）

```cpp
static constexpr UInt16 ClearCode = 256
```

重置字典的保留码字。

#### `Lzw::EndCode`（字段）

```cpp
static constexpr UInt16 EndCode = 257
```

结束码字；Compress 的位流总是以它收尾。

#### `Lzw::FirstFreeCode`（字段）

```cpp
static constexpr UInt16 FirstFreeCode = 258
```

第一个可分配的动态字典码字。

#### `Lzw::MaxBits`（字段）

```cpp
static constexpr SizeType MaxBits = 12
```

码宽上限（12 位，4096 个码字）。

#### `Lzw::DefaultMaxOutputSize`（字段）

```cpp
static constexpr SizeType DefaultMaxOutputSize = 64u * 1024u * 1024u
```

解码输出的默认上限（64 MB），用于抵御解压炸弹。

#### `Lzw::Compress`（方法）

```cpp
static Collections::List<Byte> Compress(const Byte* data, SizeType length)
```

压缩为码字序列（9..12 位，MSB-first 打包）。

- 参数 `data`：原始数据起点（长度 0 时可为 nullptr）。
- 参数 `length`：原始字节数。
- 返回：压缩后的字节流；末尾恒为 EndCode，空输入时只有一个 EndCode。
#### `Lzw::CompressToCodes`（方法）

```cpp
static Collections::List<UInt16> CompressToCodes(const Byte* data, SizeType length)
```

压缩并返回原始码字序列（不打包，便于与教材算例逐项对照）。

- 参数 `data`：原始数据起点（长度 0 时可为 nullptr）。
- 参数 `length`：原始字节数。
- 返回：数据码字序列；不含 EndCode（空输入返回空列表）。
#### `Lzw::TryDecompress`（方法）

```cpp
static bool TryDecompress(const Byte* data, SizeType length, Collections::List<Byte>& output, SizeType maxOutputSize = DefaultMaxOutputSize)
```

解压。

- 参数 `data`：压缩数据起点（长度 0 时可为 nullptr）。
- 参数 `length`：压缩字节数。
- 参数 `output`：输出列表；失败时不修改。
- 参数 `maxOutputSize`：允许的最大解压字节数，0 表示不限制。
- 返回：格式非法、位流被截断或超出输出上限时 false。
## ASL/IO/Compression/Rle.h

#### `RunLength`（方法）

```cpp
inline SizeType RunLength(const Byte* data, SizeType length) noexcept
```

计算从 起连续相同字节的长度（上限 128）。

- 参数 `data`：数据起点。
- 参数 `length`：可用字节数。
- 返回：run 长度，1 到 128。
#### `PackBits`（类型）

```cpp
class PackBits final {
```

Apple PackBits 编解码。

#### `PackBits::Encode`（方法）

```cpp
static SizeType Encode(const void* data, SizeType length, Collections::List<Byte>& output)
```

编码，结果追加到 。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 参数 `output`：输出列表。
- 返回：本次追加的字节数。
#### `PackBits::Encode`（方法）

```cpp
static Collections::List<Byte> Encode(const void* data, SizeType length)
```

编码。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：编码结果。
#### `PackBits::Decode`（方法）

```cpp
static bool Decode(const void* data, SizeType length, Collections::List<Byte>& output)
```

解码，结果追加到 。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `output`：输出列表；失败时不修改。
- 返回：格式非法时 false。
#### `PackBits::TryDecode`（方法）

```cpp
static bool TryDecode(const void* data, SizeType length, Collections::List<Byte>& decoded)
```

解码到新列表。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `decoded`：输出；失败时不修改。
- 返回：格式非法时 false。
#### `TgaRle`（类型）

```cpp
class TgaRle final {
```

TGA 的 RLE 包格式（每个包最多 128 个元素）。

#### `TgaRle::Encode`（方法）

```cpp
static SizeType Encode(const void* data, SizeType length, Collections::List<Byte>& output)
```

编码，结果追加到 。

- 参数 `data`：数据起点（像素或字节）。
- 参数 `length`：元素字节数。
- 参数 `output`：输出列表。
- 返回：本次追加的字节数。
#### `TgaRle::Encode`（方法）

```cpp
static Collections::List<Byte> Encode(const void* data, SizeType length)
```

编码。

- 参数 `data`：数据起点。
- 参数 `length`：元素字节数。
- 返回：编码结果。
#### `TgaRle::Decode`（方法）

```cpp
static bool Decode(const void* data, SizeType length, Collections::List<Byte>& output)
```

解码，结果追加到 。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `output`：输出列表；失败时不修改。
- 返回：格式非法时 false。
#### `TgaRle::TryDecode`（方法）

```cpp
static bool TryDecode(const void* data, SizeType length, Collections::List<Byte>& decoded)
```

解码到新列表。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `decoded`：输出；失败时不修改。
- 返回：格式非法时 false。
#### `RunLength`（类型）

```cpp
class RunLength final {
```

最朴素的 [count-1][value] 成对行程编码。

#### `RunLength::Encode`（方法）

```cpp
static SizeType Encode(const void* data, SizeType length, Collections::List<Byte>& output)
```

编码，结果追加到 。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 参数 `output`：输出列表。
- 返回：本次追加的字节数。
#### `RunLength::Encode`（方法）

```cpp
static Collections::List<Byte> Encode(const void* data, SizeType length)
```

编码。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：编码结果。
#### `RunLength::Decode`（方法）

```cpp
static bool Decode(const void* data, SizeType length, Collections::List<Byte>& output)
```

解码，结果追加到 。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `output`：输出列表；失败时不修改。
- 返回：格式非法时 false。
#### `RunLength::TryDecode`（方法）

```cpp
static bool TryDecode(const void* data, SizeType length, Collections::List<Byte>& decoded)
```

解码到新列表。

- 参数 `data`：编码数据起点。
- 参数 `length`：编码字节数。
- 参数 `decoded`：输出；失败时不修改。
- 返回：格式非法时 false。
## ASL/IO/Compression/Snappy.h

#### `Snappy`（类型）

```cpp
class Snappy final {
```

类型 `Snappy`：职责与用法见下列公开成员。

#### `Snappy::MinimumMatch`（字段）

```cpp
static constexpr SizeType MinimumMatch = 4
```

最小匹配长度（4 字节序列）。

#### `Snappy::Copy1MaxOffset`（字段）

```cpp
static constexpr SizeType Copy1MaxOffset = 2048
```

copy1 的最大偏移（11 位）。

#### `Snappy::Copy1MaxMatch`（字段）

```cpp
static constexpr SizeType Copy1MaxMatch = 11
```

copy1 的最大长度（4..11）。

#### `Snappy::Copy2MaxOffset`（字段）

```cpp
static constexpr SizeType Copy2MaxOffset = 65536
```

copy2 的最大偏移（16 位）。

#### `Snappy::CopyMaxMatch`（字段）

```cpp
static constexpr SizeType CopyMaxMatch = 64
```

单个 copy 操作的最大长度（copy2/4 用 6 位编码 len-1）。

#### `Snappy::MaxCompressedLength`（方法）

```cpp
static SizeType MaxCompressedLength(SizeType length) noexcept
```

压缩长度上限（官方公式：32 + n + n/6）。

- 参数 `length`：原始字节数。
- 返回：压缩输出的保证上限。
#### `Snappy::TryGetUncompressedLength`（方法）

```cpp
static bool TryGetUncompressedLength(const void* data, SizeType length, SizeType& uncompressedLength) noexcept
```

读取块头的 varint 原始长度。

- 参数 `data`：压缩数据起点。
- 参数 `length`：压缩字节数。
- 参数 `uncompressedLength`：输出原始长度。
- 返回：头部是否完整合法。
#### `Snappy::Compress`（方法）

```cpp
static Collections::List<Byte> Compress(const void* data, SizeType length)
```

压缩（Snappy 块格式）。

- 参数 `data`：原始数据起点（可为 nullptr，此时 length 必须为 0）。
- 参数 `length`：原始字节数。
- 返回：压缩后的字节序列。
#### `Snappy::Decompress`（方法）

```cpp
static bool Decompress(const void* data, SizeType length, Collections::List<Byte>& output, SizeType maxOutputSize = 0)
```

解压（Snappy 块格式）。

- 参数 `data`：压缩数据起点。
- 参数 `length`：压缩字节数。
- 参数 `output`：输出列表；失败时不修改。
- 参数 `maxOutputSize`：允许的最大解压字节数，0 表示不限制。
- 返回：格式非法或超出上限时 false。
#### `Snappy::TryDecompress`（方法）

```cpp
static bool TryDecompress(const void* data, SizeType length, Collections::List<Byte>& restored, SizeType maxOutputSize = 0)
```

解压到新列表。

- 参数 `data`：压缩数据起点。
- 参数 `length`：压缩字节数。
- 参数 `restored`：输出；失败时不修改。
- 参数 `maxOutputSize`：允许的最大解压字节数，0 表示不限制。
- 返回：格式非法或超出上限时 false。
#### `SnappyFrame`（类型）

```cpp
class SnappyFrame final {
```

类型 `SnappyFrame`：职责与用法见下列公开成员。

#### `SnappyFrame::ChunkSize`（字段）

```cpp
static constexpr SizeType ChunkSize = 65536
```

每帧压缩的最大原始字节数（帧格式推荐值）。

#### `SnappyFrame::StreamIdentifierType`（字段）

```cpp
static constexpr Byte StreamIdentifierType = 0xFFu
```

帧头魔数 "sNaPpY" 的 chunk 类型。

#### `SnappyFrame::CompressedDataType`（字段）

```cpp
static constexpr Byte CompressedDataType = 0x00u
```

压缩数据 chunk 类型。

#### `SnappyFrame::UncompressedDataType`（字段）

```cpp
static constexpr Byte UncompressedDataType = 0x01u
```

未压缩数据 chunk 类型。

#### `SnappyFrame::PaddingType`（字段）

```cpp
static constexpr Byte PaddingType = 0xFEu
```

填充 chunk 类型。

#### `SnappyFrame::Compress`（方法）

```cpp
static Collections::List<Byte> Compress(const void* data, SizeType length)
```

压缩为帧格式流。

- 参数 `data`：原始数据起点。
- 参数 `length`：原始字节数。
- 返回：帧格式字节序列（含流标识帧）。
#### `SnappyFrame::Decompress`（方法）

```cpp
static bool Decompress(const void* data, SizeType length, Collections::List<Byte>& output, SizeType maxOutputSize = 0)
```

解压帧格式流。

- 参数 `data`：帧流起点。
- 参数 `length`：帧流字节数。
- 参数 `output`：输出列表；失败时不修改。
- 参数 `maxOutputSize`：允许的最大解压总字节数，0 表示不限制。
- 返回：格式非法、CRC 不符或超出上限时 false。
#### `SnappyFrame::TryDecompress`（方法）

```cpp
static bool TryDecompress(const void* data, SizeType length, Collections::List<Byte>& restored, SizeType maxOutputSize = 0)
```

解压帧格式流到新列表。

- 参数 `data`：帧流起点。
- 参数 `length`：帧流字节数。
- 参数 `restored`：输出；失败时不修改。
- 参数 `maxOutputSize`：允许的最大解压总字节数，0 表示不限制。
- 返回：格式非法、CRC 不符或超出上限时 false。
## ASL/IO/Compression/Zip.h

#### `ZipArchiveMode`（类型）

```cpp
enum class ZipArchiveMode : UInt8 {
```

类型 `ZipArchiveMode`：职责与用法见下列公开成员。

#### `Read`（枚举值）

```cpp
Read = 0
```

枚举值 `Read`。

#### `Create`（枚举值）

```cpp
Create = 1
```

枚举值 `Create`。

#### `ZipLocalHeaderSignature`（字段）

```cpp
inline constexpr UInt32 ZipLocalHeaderSignature = 0x04034B50
```

保存 `ZipLocalHeaderSignature` 的状态；类型与取值范围见声明。

#### `ZipCentralHeaderSignature`（字段）

```cpp
inline constexpr UInt32 ZipCentralHeaderSignature = 0x02014B50
```

保存 `ZipCentralHeaderSignature` 的状态；类型与取值范围见声明。

#### `ZipEndOfCentralDirectorySignature`（字段）

```cpp
inline constexpr UInt32 ZipEndOfCentralDirectorySignature = 0x06054B50
```

保存 `ZipEndOfCentralDirectorySignature` 的状态；类型与取值范围见声明。

#### `Zip64EndOfCentralDirectorySignature`（字段）

```cpp
inline constexpr UInt32 Zip64EndOfCentralDirectorySignature = 0x06064B50
```

字段 `Zip64EndOfCentralDirectorySignature`：保存所属类型的状态。

#### `Zip64EndOfCentralDirectoryLocatorSignature`（字段）

```cpp
inline constexpr UInt32 Zip64EndOfCentralDirectoryLocatorSignature = 0x07064B50
```

字段 `Zip64EndOfCentralDirectoryLocatorSignature`：保存所属类型的状态。

#### `Zip64ExtraFieldId`（字段）

```cpp
inline constexpr UInt16 Zip64ExtraFieldId = 0x0001
```

字段 `Zip64ExtraFieldId`：保存所属类型的状态。

#### `Zip32Sentinel`（字段）

```cpp
inline constexpr UInt32 Zip32Sentinel = 0xFFFFFFFFu
```

字段 `Zip32Sentinel`：保存所属类型的状态。

#### `Zip16Sentinel`（字段）

```cpp
inline constexpr UInt16 Zip16Sentinel = 0xFFFFu
```

字段 `Zip16Sentinel`：保存所属类型的状态。

#### `ReadUInt16`（方法）

```cpp
inline UInt16 ReadUInt16(const Byte* data) noexcept
```

执行 `ReadUInt16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt32`（方法）

```cpp
inline UInt32 ReadUInt32(const Byte* data) noexcept
```

执行 `ReadUInt32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt64`（方法）

```cpp
inline UInt64 ReadUInt64(const Byte* data) noexcept
```

按小端读取 64 位整数（ZIP64 字段）。

- 参数 `data`：至少含 8 字节的输入指针。
- 返回：读取到的无符号值。
#### `WriteUInt16`（方法）

```cpp
inline void WriteUInt16(Collections::List<Byte>& output, UInt16 value)
```

执行 `WriteUInt16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteUInt32`（方法）

```cpp
inline void WriteUInt32(Collections::List<Byte>& output, UInt32 value)
```

执行 `WriteUInt32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteUInt64`（方法）

```cpp
inline void WriteUInt64(Collections::List<Byte>& output, UInt64 value)
```

把 64 位整数按 ZIP 要求的小端序写入缓冲区。

- 参数 `output`：输出缓冲。
- 参数 `value`：要写入的值。
- 返回：无。
#### `ValidateExtraFields`（方法）

```cpp
inline bool ValidateExtraFields(const Byte* extra, SizeType length) noexcept
```

验证额外字段序列的 ID/长度边界，供数据描述符本地头使用。

- 参数 `extra`：扩展字段字节。
- 参数 `length`：扩展字段长度。
- 返回：所有扩展字段均完整时返回 true。
#### `TryReadZip64Extra`（方法）

```cpp
inline bool TryReadZip64Extra(const Byte* extra, SizeType length, bool needUncompressed, bool needCompressed, bool needOffset, bool needDisk, UInt64& uncompressed, UInt64& compressed, UInt64& offset, UInt32& disk, bool allowRedundantSizes = false) noexcept
```

按 ZIP APPNOTE 的条件顺序解析 0x0001 扩展字段；其它子字段也严格做边界校验。

- 参数 `extra`：扩展字段字节。
- 参数 `length`：扩展字段长度。
- 参数 `needUncompressed`：是否要求未压缩尺寸。
- 参数 `needCompressed`：是否要求压缩尺寸。
- 参数 `needOffset`：是否要求本地头偏移。
- 参数 `needDisk`：是否要求起始磁盘号。
- 参数 `uncompressed`：读取的未压缩尺寸。
- 参数 `compressed`：读取的压缩尺寸。
- 参数 `offset`：读取的本地头偏移。
- 参数 `disk`：读取的起始磁盘号。
- 返回：字段完整且与 sentinel 字段一致时返回 true。
#### `ToDosDateTime`（方法）

```cpp
inline void ToDosDateTime(const Time::DateTime& time, UInt16& dosTime, UInt16& dosDate) noexcept
```

DateTime → DOS 时间 / 日期（ZIP 用 1980 纪元的本地时间）

- 参数 `time`：其类型与用途由方法签名决定。
- 参数 `dosTime`：其类型与用途由方法签名决定。
- 参数 `dosDate`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchiveEntry`（类型）

```cpp
struct ZipArchiveEntry {
```

类型 `ZipArchiveEntry`：职责与用法见下列公开成员。

#### `ZipArchiveEntry::Crc32Value`（字段）

```cpp
UInt32 Crc32Value
```

保存 `Crc32Value` 的状态；类型与取值范围见声明。

#### `ZipArchiveEntry::CompressedLength`（字段）

```cpp
UInt64 CompressedLength
```

保存 `CompressedLength` 的状态；类型与取值范围见声明。

#### `ZipArchiveEntry::Length`（字段）

```cpp
UInt64 Length
```

保存 `Length` 的状态；类型与取值范围见声明。

#### `ZipArchiveEntry::LastWriteTime`（字段）

```cpp
UInt16 LastWriteTime
```

保存 `LastWriteTime` 的状态；类型与取值范围见声明。

#### `ZipArchiveEntry::LastWriteDate`（字段）

```cpp
UInt16 LastWriteDate
```

保存 `LastWriteDate` 的状态；类型与取值范围见声明。

#### `ZipArchiveEntry::Flags`（字段）

```cpp
UInt16 Flags
```

保存 `Flags` 的状态；类型与取值范围见声明。

#### `ZipArchiveEntry::ZipArchiveEntry`（方法）

```cpp
ZipArchiveEntry() noexcept : CompressionMethod(0) , Crc32Value(0) , CompressedLength(0) , Length(0) , LastWriteTime(0) , LastWriteDate(0) , LocalHeaderOffset(0) , Flags(0)
```

提供 `ZipArchiveEntry` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchiveEntry::IsDirectory`（方法）

```cpp
bool IsDirectory() const noexcept
```

判断 `IsDirectory` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZipArchiveEntry::Name`（方法）

```cpp
String Name() const
```

最后一段文件名

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZipArchiveEntry::DirectoryName`（方法）

```cpp
String DirectoryName() const
```

所在目录部分（不含结尾 '/'）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZipArchiveEntry::CompressionMethodName`（方法）

```cpp
String CompressionMethodName() const
```

提供 `CompressionMethodName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchiveEntry::LastWriteTimeValue`（方法）

```cpp
Time::DateTime LastWriteTimeValue() const
```

还原 DOS 时间到 DateTime（本地时间）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive`（类型）

```cpp
class ZipArchive {
```

类型 `ZipArchive`：职责与用法见下列公开成员。

#### `ZipArchive::ZipArchive`（方法）

```cpp
ZipArchive() noexcept : mode(ZipArchiveMode::Read) , opened(false)
```

提供 `ZipArchive` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::Open`（方法）

```cpp
bool Open(const String& path, ZipArchiveMode archiveMode = ZipArchiveMode::Read)
```

执行 `Open` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 参数 `archiveMode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::OpenFromMemory`（方法）

```cpp
bool OpenFromMemory(const Byte* data, SizeType length)
```

执行 `OpenFromMemory` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::Close`（方法）

```cpp
void Close()
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断 `IsOpen` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZipArchive::Mode`（方法）

```cpp
ZipArchiveMode Mode() const noexcept
```

提供 `Mode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::EntryCount`（方法）

```cpp
SizeType EntryCount() const noexcept
```

提供 `EntryCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::EntryAt`（方法）

```cpp
const ZipArchiveEntry& EntryAt(SizeType index) const
```

提供 `EntryAt` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::Entries`（方法）

```cpp
const Collections::List<ZipArchiveEntry>& Entries() const noexcept
```

提供 `Entries` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::Contains`（方法）

```cpp
bool Contains(const String& fullName) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `fullName`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ZipArchive::FindEntry`（方法）

```cpp
const ZipArchiveEntry* FindEntry(const String& fullName) const
```

提供 `FindEntry` 相关的功能；具体语义见实现。

- 参数 `fullName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ZipArchive::ExtractEntry`（方法）

```cpp
bool ExtractEntry(const ZipArchiveEntry& entry, Collections::List<Byte>& output) const
```

解出某个条目的内容

- 参数 `entry`：其类型与用途由方法签名决定。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ZipArchive::ExtractEntry`（方法）

```cpp
bool ExtractEntry(const String& fullName, Collections::List<Byte>& output) const
```

提供 `ExtractEntry` 相关的功能；具体语义见实现。

- 参数 `fullName`：其类型与用途由方法签名决定。
- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::ExtractToDirectory`（方法）

```cpp
bool ExtractToDirectory(const String& destinationDirectory) const
```

解压到目录（自动创建子目录；条目名中的 '\\' 也按分隔符处理）

- 参数 `destinationDirectory`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::AddEntry`（方法）

```cpp
bool AddEntry(const String& fullName, const Byte* data, SizeType length, bool compress = true)
```

添加一个文件条目（名称使用 '/' 分隔）

- 参数 `fullName`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `compress`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::AddDirectory`（方法）

```cpp
bool AddDirectory(const String& directoryName)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `directoryName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::ToBytes`（方法）

```cpp
Collections::List<Byte> ToBytes() const
```

把当前内容序列化成 ZIP 字节

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipArchive::SaveTo`（方法）

```cpp
bool SaveTo(const String& path) const
```

执行 `SaveTo` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ZipFile`（类型）

```cpp
class ZipFile {
```

类型 `ZipFile`：职责与用法见下列公开成员。

#### `ZipFile::CreateFromDirectory`（方法）

```cpp
static bool CreateFromDirectory(const String& sourceDirectory, const String& destinationArchive)
```

把一个目录打包成 ZIP（子目录会被递归包含）

#### `ZipFile::ExtractToDirectory`（方法）

```cpp
static bool ExtractToDirectory(const String& sourceArchive, const String& destinationDirectory)
```

函数 `ExtractToDirectory`：按参数完成对应操作。

- 参数 `sourceArchive`：输入参数 `sourceArchive`。
- 参数 `destinationDirectory`：输入参数 `destinationDirectory`。
- 返回：操作结果。
#### `ZipFile::GetEntryNames`（方法）

```cpp
static Collections::List<String> GetEntryNames(const String& archivePath)
```

列出条目名（调试与测试用）

- 参数 `archivePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/Compression/ZipStream.h

#### `ZipStreamEntry`（类型）

```cpp
struct ZipStreamEntry final {
```

ZIP 条目的目录元数据（写中央目录时使用）。

- 说明：不保存条目内容：内容在本地头之后已经写给内层流了。这里只保留解压端定位与 校验所需的字段，所以即使是几万个条目，内存也只是线性增长的元数据。
#### `ZipStreamEntry::FullName`（字段）

```cpp
String FullName
```

归档内的路径名（按 UTF-8 字节写出）。

#### `ZipStreamEntry::DosTime`（字段）

```cpp
UInt16 DosTime
```

DOS 格式时间（1980 纪元）。

#### `ZipStreamEntry::DosDate`（字段）

```cpp
UInt16 DosDate
```

DOS 格式日期。

#### `ZipStreamEntry::Flags`（字段）

```cpp
UInt16 Flags
```

通用位标志：bit-3 数据描述符、bit-11 UTF-8 名称。

#### `ZipStreamEntry::Method`（字段）

```cpp
UInt16 Method
```

压缩方法：0 = stored、8 = DEFLATE。

#### `ZipStreamEntry::Crc32Value`（字段）

```cpp
UInt32 Crc32Value
```

CRC-32/ISO-HDLC。

#### `ZipStreamEntry::CompressedLength`（字段）

```cpp
UInt64 CompressedLength
```

压缩后字节数。

#### `ZipStreamEntry::UncompressedLength`（字段）

```cpp
UInt64 UncompressedLength
```

原始字节数。

#### `ZipStreamEntry::LocalHeaderOffset`（字段）

```cpp
UInt64 LocalHeaderOffset
```

本地头相对归档起点的偏移。

#### `ZipStreamEntry::Zip64`（字段）

```cpp
bool Zip64 = false
```

该条目是否使用 ZIP64 字段。

#### `ZipStreamWriter`（类型）

```cpp
class ZipStreamWriter final {
```

流式 ZIP 写入器。

- 说明：典型用法：`BeginEntry(name)` → 多次 `Write` → `EndEntry`， 重复若干次，最后 `Finish` 写中央目录。对象不接管内层流。 条目名不做路径规范化（保留调用方给的斜杠与大小写），但会拒绝重复名称—— 重复的中央目录项会让多数解压工具只取最后一个，属于静默数据丢失。
#### `ZipStreamWriter::ZipStreamWriter`（方法）

```cpp
explicit ZipStreamWriter(Stream& output) : output_(output) , offset_(0) , encoder_(::ASL::Compression::DeflateLevel::Default, ::ASL::Compression::DeflateEncoder::DefaultBlockSize) , crc_(0) , entryCompressed_(0) , entryUncompressed_(0) , active_(false) , finished_(false)
```

构造写入器。

- 参数 `output`：目标流，必须可写；调用期间不要移动写位置。
#### `ZipStreamWriter::ZipStreamWriter`（方法）

```cpp
ZipStreamWriter(const ZipStreamWriter&)
```

禁用拷贝。

#### `ZipStreamWriter::operator`（方法）

```cpp
ZipStreamWriter& operator=(const ZipStreamWriter&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ZipStreamWriter&`。
- 返回：操作结果。
#### `ZipStreamWriter::BeginEntry`（方法）

```cpp
bool BeginEntry(const String& fullName, bool compress, bool zip64, String& error)
```

开始一个新条目。

- 参数 `fullName`：归档内路径名；UTF-8 字符串，不能为空。
- 参数 `compress`：true 用 DEFLATE；false 原样存储。
- 参数 `zip64`：是否用 ZIP64 本地头/描述符（预计条目超过 4 GiB 时置 true）。
- 参数 `error`：失败原因；成功时被清空。
- 返回：可以开始新条目时返回 true。
- 说明：压缩条目即使最终"越压越大"也不会退回 stored：流式写入无法回头改写已经 写出的本地头方法字段。若数据已知不可压缩，请直接传 =false。
#### `ZipStreamWriter::Write`（方法）

```cpp
bool Write(const void* data, SizeType size, String& error)
```

写入当前条目的原始数据。

- 参数 `data`：源数据。
- 参数 `size`：字节数。
- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：每个分片都先经过 DEFLATE 编码器；编码器吐出的字节立刻写给内层流，不在 这里缓存整块。CRC 只在分片被接受后累计，避免"CRC 算了但数据没写"的错位。
#### `ZipStreamWriter::EndEntry`（方法）

```cpp
bool EndEntry(String& error)
```

结束当前条目并写出数据描述符。

- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：描述符带 0x08074B50 签名（部分解压器依赖它）。ZIP64 条目用 8 字节尺寸， 其它用 4 字节；这一位必须与本地头里的 ZIP64 额外字段一致，否则解压端 会把描述符的高 4 字节当作下一个本地头签名。
#### `ZipStreamWriter::Finish`（方法）

```cpp
bool Finish(String& error)
```

写中央目录与 EOCD，结束归档。

- 参数 `error`：失败原因；成功时被清空。
- 返回：成功返回 true。
- 说明：幂等。条目数超过 65535、目录尺寸或偏移超过 4 GiB 时自动写 ZIP64 EOCD + locator，并在传统 EOCD 的对应字段填哨兵值——只写 ZIP64 结构而忘了哨兵 EOCD，很多工具会直接判定"不是 zip 文件"。
#### `ZipStreamWriter::EntryCount`（方法）

```cpp
SizeType EntryCount() const noexcept
```

当前条目数。

- 返回：已经 `EndEntry` 的条目数，加上正在写的那一个。
#### `ZipStreamWriter::BytesWritten`（方法）

```cpp
UInt64 BytesWritten() const noexcept
```

已经写给内层流的字节数。

- 返回：相对构造时位置的偏移。
#### `ZipStreamWriter::HasOpenEntry`（方法）

```cpp
bool HasOpenEntry() const noexcept
```

是否在 `Write` 之间。

- 返回：已 `BeginEntry` 且未 `EndEntry` 时为 true。
## ASL/IO/Compression/ZipStreamReader.h

#### `ZipStreamReader`（类型）

```cpp
class ZipStreamReader final {
```

流式 ZIP 读取器。

- 说明：输入流必须可读、可查询长度、可定位；不支持加密条目与分卷归档。 目录项复用 `ZipArchiveEntry`，因此调用方熟悉的字段（FullName/Length/ Crc32Value/LocalHeaderOffset 等）不用重新学一套。
#### `ZipStreamReader::ZipStreamReader`（方法）

```cpp
explicit ZipStreamReader(Stream& input) noexcept : input_(input) , totalLength_(0) , opened_(false) , active_(false) , currentIndex_(0) , payloadOffset_(0) , compressedRemaining_(0) , uncompressedRemaining_(0) , produced_(0) , crc_(0) , decodedOffset_(0) , skipped_(false)
```

绑定输入流。

- 参数 `input`：可定位的输入流，必须活得比本对象长。
#### `ZipStreamReader::ZipStreamReader`（方法）

```cpp
ZipStreamReader(const ZipStreamReader&)
```

禁用拷贝。

#### `ZipStreamReader::operator`（方法）

```cpp
ZipStreamReader& operator=(const ZipStreamReader&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ZipStreamReader&`。
- 返回：操作结果。
#### `ZipStreamReader::Open`（方法）

```cpp
bool Open(String& error)
```

定位并解析中央目录。

- 参数 `error`：失败原因；成功时被清空。
- 返回：找到合法 EOCD 且目录完整时返回 true。
- 说明：EOCD 的注释长度参与校验（必须正好填满尾部剩余字节）：只按签名扫描会 把"文件注释里恰好含 EOCD 签名"的归档认错位置，这类误判在没有 ZIP64 时往往还能"碰巧解开"，一旦尺寸不对照就变成难以解释的乱码。
#### `ZipStreamReader::EntryCount`（方法）

```cpp
SizeType EntryCount() const noexcept
```

中央目录中的条目数。

- 返回：必须先成功调用 `Open`。
#### `ZipStreamReader::EntryAt`（方法）

```cpp
const ZipArchiveEntry& EntryAt(SizeType index) const noexcept
```

按下标取目录项。

- 参数 `index`：0 ~ `EntryCount() - 1`。
- 返回：目录项引用；越界时行为未定义，调用方应先检查下标。
#### `ZipStreamReader::FindEntry`（方法）

```cpp
const ZipArchiveEntry* FindEntry(const String& fullName) const
```

按完整路径查条目。

- 参数 `fullName`：归档内路径。
- 返回：找到返回指针，否则返回 nullptr。
#### `ZipStreamReader::OpenEntry`（方法）

```cpp
bool OpenEntry(SizeType index, String& error)
```

开始读取一个条目。

- 参数 `index`：条目下标。
- 参数 `error`：失败原因；成功时被清空。
- 返回：定位到本地数据区且能开始解压时返回 true。
- 说明：上一个条目必须先 `CloseEntry`。本地头里的 CRC/尺寸在 bit-3 归档中是 占位值，因此这里只用它校验签名与变长字段长度，真正的尺寸一律取中央目录。
#### `ZipStreamReader::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity, String& error)
```

从当前条目读取数据。

- 参数 `buffer`：目标缓冲。
- 参数 `capacity`：最多读取的字节数。
- 参数 `error`：失败原因；成功时被清空。
- 返回：正数=实际字节数，0=条目已读完，负数=失败。
- 说明：对 DEFLATE 条目，输入按 4 KiB 分片喂给增量解码器；解压结果先落在内部缓冲， 再按本调用的容量交付，因此 很小时也不会丢数据。
#### `ZipStreamReader::CloseEntry`（方法）

```cpp
bool CloseEntry(String& error)
```

结束当前条目并校验 CRC-32 与长度。

- 参数 `error`：失败原因；成功时被清空。
- 返回：校验通过（或明确跳过未读内容）时返回 true。
- 说明：未读完时按中央目录声明的压缩尺寸直接定位到下一条目，不做 CRC 校验： 调用方已经放弃内容，强行解码只会浪费时间。完全读完的条目则必须同时满足 两个长度一致与 CRC 一致，否则返回 false——"能解出来但内容不可信"比报错更糟。
#### `ZipStreamReader::HasOpenEntry`（方法）

```cpp
bool HasOpenEntry() const noexcept
```

当前是否打开了条目。

- 返回：已 `OpenEntry` 且未 `CloseEntry` 时为 true。
#### `ZipStreamReader::LastEntrySkipped`（方法）

```cpp
bool LastEntrySkipped() const noexcept
```

最近一次关闭是否跳过了未读内容。

- 返回：跳过时返回 true，表示那次没有做 CRC 校验。
## ASL/IO/Enumeration/FileSystemEnumerable.h

#### `FileAttributes`（类型）

```cpp
enum class FileAttributes : Int32 {
```

类型 `FileAttributes`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `ReadOnly`（枚举值）

```cpp
ReadOnly = 1
```

枚举值 `ReadOnly`。

#### `Hidden`（枚举值）

```cpp
Hidden = 2
```

枚举值 `Hidden`。

#### `System`（枚举值）

```cpp
System = 4
```

枚举值 `System`。

#### `Directory`（枚举值）

```cpp
Directory = 16
```

枚举值 `Directory`。

#### `Archive`（枚举值）

```cpp
Archive = 32
```

枚举值 `Archive`。

#### `Device`（枚举值）

```cpp
Device = 64
```

枚举值 `Device`。

#### `Normal`（枚举值）

```cpp
Normal = 128
```

枚举值 `Normal`。

#### `Temporary`（枚举值）

```cpp
Temporary = 256
```

枚举值 `Temporary`。

#### `SparseFile`（枚举值）

```cpp
SparseFile = 512
```

枚举值 `SparseFile`。

#### `ReparsePoint`（枚举值）

```cpp
ReparsePoint = 1024
```

枚举值 `ReparsePoint`。

#### `Compressed`（枚举值）

```cpp
Compressed = 2048
```

枚举值 `Compressed`。

#### `Offline`（枚举值）

```cpp
Offline = 4096
```

枚举值 `Offline`。

#### `NotContentIndexed`（枚举值）

```cpp
NotContentIndexed = 8192
```

枚举值 `NotContentIndexed`。

#### `Encrypted`（枚举值）

```cpp
Encrypted = 16384
```

枚举值 `Encrypted`。

#### `operator`（方法）

```cpp
inline FileAttributes operator|(FileAttributes left, FileAttributes right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline FileAttributes operator&(FileAttributes left, FileAttributes right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `FileAttributesExtensions`（类型）

```cpp
class FileAttributesExtensions {
```

类型 `FileAttributesExtensions`：职责与用法见下列公开成员。

#### `FileAttributesExtensions::HasFlag`（方法）

```cpp
static inline bool HasFlag(FileAttributes value, FileAttributes flag) noexcept
```

判断当前对象是否具有 `HasFlag` 描述的特征或成员。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MatchType`（类型）

```cpp
enum class MatchType : UInt8 {
```

类型 `MatchType`：职责与用法见下列公开成员。

#### `Simple`（枚举值）

```cpp
Simple = 0
```

枚举值 `Simple`。

#### `Win32`（枚举值）

```cpp
Win32 = 1
```

枚举值 `Win32`。

#### `MatchCasing`（类型）

```cpp
enum class MatchCasing : UInt8 {
```

类型 `MatchCasing`：职责与用法见下列公开成员。

#### `PlatformDefault`（枚举值）

```cpp
PlatformDefault = 0
```

枚举值 `PlatformDefault`。

#### `CaseSensitive`（枚举值）

```cpp
CaseSensitive = 1
```

枚举值 `CaseSensitive`。

#### `CaseInsensitive`（枚举值）

```cpp
CaseInsensitive = 2
```

枚举值 `CaseInsensitive`。

#### `EnumerationOptions`（类型）

```cpp
class EnumerationOptions {
```

类型 `EnumerationOptions`：职责与用法见下列公开成员。

#### `EnumerationOptions::RecurseSubdirectories`（字段）

```cpp
bool RecurseSubdirectories
```

保存 `RecurseSubdirectories` 的状态；类型与取值范围见声明。

#### `EnumerationOptions::IgnoreInaccessible`（字段）

```cpp
bool IgnoreInaccessible
```

保存 `IgnoreInaccessible` 的状态；类型与取值范围见声明。

#### `EnumerationOptions::AttributesToSkip`（字段）

```cpp
FileAttributes AttributesToSkip
```

保存 `AttributesToSkip` 的状态；类型与取值范围见声明。

#### `EnumerationOptions::MatchType`（字段）

```cpp
MatchType MatchType
```

保存 `MatchType` 的状态；类型与取值范围见声明。

#### `EnumerationOptions::MatchCasing`（字段）

```cpp
MatchCasing MatchCasing
```

保存 `MatchCasing` 的状态；类型与取值范围见声明。

#### `EnumerationOptions::MaxRecursionDepth`（字段）

```cpp
Int32 MaxRecursionDepth
```

保存 `MaxRecursionDepth` 的状态；类型与取值范围见声明。

#### `EnumerationOptions::ReturnSpecialDirectories`（字段）

```cpp
bool ReturnSpecialDirectories
```

保存 `ReturnSpecialDirectories` 的状态；类型与取值范围见声明。

#### `EnumerationOptions::EnumerationOptions`（方法）

```cpp
EnumerationOptions() noexcept : RecurseSubdirectories(false) , IgnoreInaccessible(true) , AttributesToSkip(FileAttributes::Hidden | FileAttributes::System) , MatchType(MatchType::Simple) , MatchCasing(MatchCasing::PlatformDefault) , MaxRecursionDepth(32) , ReturnSpecialDirectories(false)
```

提供 `EnumerationOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `EnumerationOptions::Compatible`（方法）

```cpp
static EnumerationOptions Compatible() noexcept
```

与 Directory.GetFiles 行为一致：不递归、不跳过隐藏项、Win32 匹配

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemName`（类型）

```cpp
class FileSystemName {
```

类型 `FileSystemName`：职责与用法见下列公开成员。

#### `FileSystemName::TranslateWin32Expression`（方法）

```cpp
static String TranslateWin32Expression(const String& expression)
```

DOS 风格表达式 → 简单表达式：末尾的 "*.*" 等价于 "*"，"." 等价于 "?"

- 参数 `expression`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemName::MatchesSimpleExpression`（方法）

```cpp
static bool MatchesSimpleExpression(const String& name, const String& pattern, bool ignoreCase = false) noexcept
```

函数 `MatchesSimpleExpression`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `ignoreCase`：输入参数 `ignoreCase`。
- 返回：操作结果。
#### `FileSystemName::MatchesWin32Expression`（方法）

```cpp
static bool MatchesWin32Expression(const String& name, const String& pattern, bool ignoreCase = false) noexcept
```

函数 `MatchesWin32Expression`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `ignoreCase`：输入参数 `ignoreCase`。
- 返回：操作结果。
#### `FileSystemEntry`（类型）

```cpp
struct FileSystemEntry {
```

类型 `FileSystemEntry`：职责与用法见下列公开成员。

#### `FileSystemEntry::Length`（字段）

```cpp
Int64 Length
```

保存 `Length` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::IsDirectory`（字段）

```cpp
bool IsDirectory
```

保存 `IsDirectory` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::Attributes`（字段）

```cpp
FileAttributes Attributes
```

保存 `Attributes` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::CreationTimeUtc`（字段）

```cpp
Time::DateTime CreationTimeUtc
```

保存 `CreationTimeUtc` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::LastAccessTimeUtc`（字段）

```cpp
Time::DateTime LastAccessTimeUtc
```

保存 `LastAccessTimeUtc` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::LastWriteTimeUtc`（字段）

```cpp
Time::DateTime LastWriteTimeUtc
```

保存 `LastWriteTimeUtc` 的状态；类型与取值范围见声明。

#### `FileSystemEntry::FileSystemEntry`（方法）

```cpp
FileSystemEntry() noexcept : Length(0) , IsDirectory(false) , Attributes(FileAttributes::None)
```

提供 `FileSystemEntry` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemEntry::IsHidden`（方法）

```cpp
bool IsHidden() const noexcept
```

判断 `IsHidden` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemEntry::IsReadOnly`（方法）

```cpp
bool IsReadOnly() const noexcept
```

判断 `IsReadOnly` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemEntry::FullPath`（方法）

```cpp
String FullPath() const
```

提供 `FullPath` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemEntry::ToSpecifiedFullPath`（方法）

```cpp
String ToSpecifiedFullPath() const
```

相对枚举根的路径

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemEntry::Extension`（方法）

```cpp
String Extension() const
```

扩展名（含点），没有则为空

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FillEntry`（方法）

```cpp
inline void FillEntry(FileSystemEntry& entry, const String& fullPath, const String& fileName, bool isDirectory)
```

补全属性与时间戳（Windows 用 GetFileAttributesEx，POSIX 用 stat）

#### `FileSystemEnumerable`（类型）

```cpp
class FileSystemEnumerable {
```

类型 `FileSystemEnumerable`：职责与用法见下列公开成员。

#### `FileSystemEnumerable::Transform`（别名）

```cpp
using Transform = Delegate<TResult(const FileSystemEntry&)>
```

别名 `Transform`：等价于声明中的目标类型。

#### `FileSystemEnumerable::Enumerator`（类型）

```cpp
class Enumerator {
```

类型 `Enumerator`：职责与用法见下列公开成员。

#### `FileSystemEnumerable::Enumerator::Enumerator`（方法）

```cpp
Enumerator(const String& directory, const String& searchPattern, const EnumerationOptions& enumerationOptions, const Transform& projection, bool moveToFirst = false) : state(directory, searchPattern, enumerationOptions, projection) , current() , hasCurrent(false)
```

函数 `Enumerator`：按参数完成对应操作。

- 参数 `directory`：输入参数 `directory`。
- 参数 `searchPattern`：输入参数 `searchPattern`。
- 参数 `enumerationOptions`：输入参数 `enumerationOptions`。
- 参数 `projection`：输入参数 `projection`。
- 参数 `moveToFirst`：输入参数 `moveToFirst`。
- 返回：操作结果。
#### `FileSystemEnumerable::Enumerator::Enumerator`（方法）

```cpp
Enumerator(const Enumerator&)
```

函数 `Enumerator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Enumerator&`。
- 返回：操作结果。
#### `FileSystemEnumerable::Enumerator::operator`（方法）

```cpp
Enumerator& operator=(const Enumerator&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FileSystemEnumerable::Enumerator::Enumerator`（方法）

```cpp
Enumerator(Enumerator&&) noexcept
```

函数 `Enumerator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Enumerator&&`。
- 返回：操作结果。
#### `FileSystemEnumerable::Enumerator::operator`（方法）

```cpp
Enumerator& operator=(Enumerator&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FileSystemEnumerable::Enumerator::MoveNext`（方法）

```cpp
bool MoveNext()
```

提供 `MoveNext` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemEnumerable::Enumerator::Current`（方法）

```cpp
const TResult& Current() const
```

提供 `Current` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FileSystemEnumerable::Enumerator::HasCurrent`（方法）

```cpp
bool HasCurrent() const noexcept
```

判断当前对象是否具有 `HasCurrent` 描述的特征或成员。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `FileSystemEnumerable::FileSystemEnumerable`（方法）

```cpp
FileSystemEnumerable(String directory, Transform transform, EnumerationOptions enumerationOptions = EnumerationOptions()) : rootDirectory(std::move(directory)) , pattern(String("*")) , options(enumerationOptions) , transform(std::move(transform))
```

构造 `FileSystemEnumerable`：按参数初始化实例。

- 参数 `directory`：输入参数 `directory`。
- 参数 `transform`：输入参数 `transform`。
- 参数 `enumerationOptions`：输入参数 `enumerationOptions`。
#### `FileSystemEnumerable::FileSystemEnumerable`（方法）

```cpp
FileSystemEnumerable(String directory, String searchPattern, Transform transform, EnumerationOptions enumerationOptions = EnumerationOptions()) : rootDirectory(std::move(directory)) , pattern(std::move(searchPattern)) , options(enumerationOptions) , transform(std::move(transform))
```

构造 `FileSystemEnumerable`：按参数初始化实例。

- 参数 `directory`：输入参数 `directory`。
- 参数 `searchPattern`：输入参数 `searchPattern`。
- 参数 `transform`：输入参数 `transform`。
- 参数 `enumerationOptions`：输入参数 `enumerationOptions`。
#### `FileSystemEnumerable::GetEnumerator`（方法）

```cpp
Enumerator GetEnumerator() const
```

获取 `GetEnumerator` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `FileSystemEnumerable::ToList`（方法）

```cpp
Collections::List<TResult> ToList() const
```

一次性取全部结果（内部逐目录枚举，最后一次返回）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/IO/Hashing/Checksums.h

#### `AdlerBase`（字段）

```cpp
inline constexpr UInt32 AdlerBase = 65521u
```

Adler-32 的模数（小于 65536 的最大素数）。

#### `Fletcher16Base`（字段）

```cpp
inline constexpr UInt32 Fletcher16Base = 255u
```

Fletcher-16 的模数。

#### `Fletcher32Base`（字段）

```cpp
inline constexpr UInt32 Fletcher32Base = 65535u
```

Fletcher-32 的模数。

#### `Modulo`（方法）

```cpp
inline UInt32 Modulo(UInt32 value, UInt32 base) noexcept
```

取模到指定基数的辅助函数。

- 参数 `value`：输入值。
- 参数 `base`：模数。
- 返回：余数。
#### `Adler32`（类型）

```cpp
class Adler32 final : public NonCryptographicHashAlgorithm<Adler32, 4> {
```

Adler-32 校验和，与 zlib 的 `adler32()` 结果一致。

#### `Adler32::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `Adler32::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `Adler32::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `Adler32::Adler32`（方法）

```cpp
Adler32() noexcept : sum1(1) , sum2(0)
```

构造空校验和（初始值与 zlib 的 adler32(0, ...) 一致）。

#### `Adler32::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

追加一段数据。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
#### `Adler32::Reset`（方法）

```cpp
void Reset() noexcept
```

复位到初始状态。

#### `Adler32::GetCurrentHash`（方法）

```cpp
UInt32 GetCurrentHash() const noexcept
```

当前校验和（不改变内部状态）。

- 返回：32 位校验和。
#### `Adler32::GetHashAndReset`（方法）

```cpp
UInt32 GetHashAndReset() noexcept
```

取校验和并复位。

- 返回：32 位校验和。
#### `Adler32::Hash`（方法）

```cpp
static UInt32 Hash(const void* data, SizeType length) noexcept
```

一次性计算。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：32 位校验和。
#### `Adler32::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 first, UInt32 second, SizeType secondLength) noexcept
```

把两段数据的校验和合并成拼接后数据的校验和（zlib 的 adler32_combine）。

- 参数 `first`：前一段的校验和。
- 参数 `second`：后一段的校验和。
- 参数 `secondLength`：后一段的字节数。
- 返回：拼接后的校验和。
#### `Fletcher16`（类型）

```cpp
class Fletcher16 final : public NonCryptographicHashAlgorithm<Fletcher16, 2> {
```

Fletcher-16 校验和（模 255，输出 16 位）。

#### `Fletcher16::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `Fletcher16::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `Fletcher16::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `Fletcher16::Fletcher16`（方法）

```cpp
Fletcher16() noexcept : sum1(0) , sum2(0)
```

构造空校验和。

#### `Fletcher16::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

追加一段数据。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
#### `Fletcher16::Reset`（方法）

```cpp
void Reset() noexcept
```

复位到初始状态。

#### `Fletcher16::GetCurrentHash`（方法）

```cpp
UInt16 GetCurrentHash() const noexcept
```

当前校验和（高字节为 sum2，低字节为 sum1）。

- 返回：16 位校验和。
#### `Fletcher16::GetHashAndReset`（方法）

```cpp
UInt16 GetHashAndReset() noexcept
```

取校验和并复位。

- 返回：16 位校验和。
#### `Fletcher16::Hash`（方法）

```cpp
static UInt16 Hash(const void* data, SizeType length) noexcept
```

一次性计算。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：16 位校验和。
#### `Fletcher32`（类型）

```cpp
class Fletcher32 final : public NonCryptographicHashAlgorithm<Fletcher32, 4> {
```

Fletcher-32 校验和（按小端 16 位字累加，模 65535）。

#### `Fletcher32::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `Fletcher32::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `Fletcher32::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `Fletcher32::Fletcher32`（方法）

```cpp
Fletcher32() noexcept : sum1(0) , sum2(0) , pendingLow(-1) , blockCount(0)
```

构造空校验和。

#### `Fletcher32::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

追加一段数据；奇数字节会在内部暂存，下一次追加自动接上。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
#### `Fletcher32::Reset`（方法）

```cpp
void Reset() noexcept
```

复位到初始状态。

#### `Fletcher32::GetCurrentHash`（方法）

```cpp
UInt32 GetCurrentHash() const noexcept
```

当前校验和；存在残留字节时按"低字节 + 零"补成字后计算。

- 返回：32 位校验和。
#### `Fletcher32::GetHashAndReset`（方法）

```cpp
UInt32 GetHashAndReset() noexcept
```

取校验和并复位。

- 返回：32 位校验和。
#### `Fletcher32::Hash`（方法）

```cpp
static UInt32 Hash(const void* data, SizeType length) noexcept
```

一次性计算。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：32 位校验和。
#### `BsdChecksum`（类型）

```cpp
class BsdChecksum final : public NonCryptographicHashAlgorithm<BsdChecksum, 2> {
```

BSD `sum` 的 16 位校验和（循环右移后相加）。

#### `BsdChecksum::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `BsdChecksum::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `BsdChecksum::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `BsdChecksum::BsdChecksum`（方法）

```cpp
BsdChecksum() noexcept : sum(0)
```

构造空校验和。

#### `BsdChecksum::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

追加一段数据。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
#### `BsdChecksum::Reset`（方法）

```cpp
void Reset() noexcept
```

复位到初始状态。

#### `BsdChecksum::GetCurrentHash`（方法）

```cpp
UInt16 GetCurrentHash() const noexcept
```

当前校验和。

- 返回：16 位校验和。
#### `BsdChecksum::GetHashAndReset`（方法）

```cpp
UInt16 GetHashAndReset() noexcept
```

取校验和并复位。

- 返回：16 位校验和。
#### `BsdChecksum::Hash`（方法）

```cpp
static UInt16 Hash(const void* data, SizeType length) noexcept
```

一次性计算。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：16 位校验和。
## ASL/IO/Hashing/Crc32C.h

#### `BuildCrc32CTable`（方法）

```cpp
constexpr std::array<UInt32, 256> BuildCrc32CTable() noexcept
```

CRC-32C 查表（反射多项式 0x82F63B78）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BuildCrc32CTable`（方法）

```cpp
inline constexpr std::array<UInt32, 256> Crc32CTable = BuildCrc32CTable()
```

保存 `Crc32CTable` 的状态；类型与取值范围见声明。

#### `Crc32C`（类型）

```cpp
class Crc32C final : public NonCryptographicHashAlgorithm<Crc32C, 4> {
```

类型 `Crc32C`：职责与用法见下列公开成员。

#### `Crc32C::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `Crc32C::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `Crc32C::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `Crc32C::Crc32C`（方法）

```cpp
Crc32C() noexcept : state(0xFFFFFFFFu)
```

提供 `Crc32C` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32C::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32C::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32C::GetCurrentHash`（方法）

```cpp
UInt32 GetCurrentHash() const noexcept
```

获取 `GetCurrentHash` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Crc32C::GetHashAndReset`（方法）

```cpp
UInt32 GetHashAndReset() noexcept
```

获取 `GetHashAndReset` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Crc32C::Hash`（方法）

```cpp
static UInt32 Hash(const void* data, SizeType length) noexcept
```

提供 `Hash` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/IO/Hashing/Hashing.h

#### `ReadUInt32LE`（方法）

```cpp
inline UInt32 ReadUInt32LE(const Byte* data) noexcept
```

按位读取（小端），避免未对齐访问

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadUInt64LE`（方法）

```cpp
inline UInt64 ReadUInt64LE(const Byte* data) noexcept
```

执行 `ReadUInt64LE` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RotateLeft32`（方法）

```cpp
inline UInt32 RotateLeft32(UInt32 value, int bits) noexcept
```

执行 `RotateLeft32` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RotateLeft64`（方法）

```cpp
inline UInt64 RotateLeft64(UInt64 value, int bits) noexcept
```

执行 `RotateLeft64` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `bits`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BuildCrc32Table`（方法）

```cpp
constexpr std::array<UInt32, 256> BuildCrc32Table() noexcept
```

CRC-32 查表（反射多项式 0xEDB88320）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BuildCrc64Table`（方法）

```cpp
constexpr std::array<UInt64, 256> BuildCrc64Table() noexcept
```

CRC-64/ECMA-182 查表（多项式 0x42F0E1EBA9EA3693，MSB 优先）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BuildCrc32Table`（方法）

```cpp
inline constexpr std::array<UInt32, 256> Crc32Table = BuildCrc32Table()
```

保存 `Crc32Table` 的状态；类型与取值范围见声明。

#### `BuildCrc64Table`（方法）

```cpp
inline constexpr std::array<UInt64, 256> Crc64Table = BuildCrc64Table()
```

保存 `Crc64Table` 的状态；类型与取值范围见声明。

#### `Crc32`（类型）

```cpp
class Crc32 final : public NonCryptographicHashAlgorithm<Crc32, 4> {
```

类型 `Crc32`：职责与用法见下列公开成员。

#### `Crc32::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `Crc32::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `Crc32::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `Crc32::Crc32`（方法）

```cpp
Crc32() noexcept : state(0xFFFFFFFFu)
```

提供 `Crc32` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

追加一段数据

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::GetCurrentHash`（方法）

```cpp
UInt32 GetCurrentHash() const noexcept
```

当前校验和（不改变内部状态）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::GetHashAndReset`（方法）

```cpp
UInt32 GetHashAndReset() noexcept
```

取校验和并复位，便于复用同一个对象

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc32::Hash`（方法）

```cpp
static UInt32 Hash(const void* data, SizeType length) noexcept
```

一次性计算

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc64`（类型）

```cpp
class Crc64 final : public NonCryptographicHashAlgorithm<Crc64, 8> {
```

类型 `Crc64`：职责与用法见下列公开成员。

#### `Crc64::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `Crc64::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `Crc64::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `Crc64::Crc64`（方法）

```cpp
Crc64() noexcept : state(0)
```

提供 `Crc64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc64::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc64::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Crc64::GetCurrentHash`（方法）

```cpp
UInt64 GetCurrentHash() const noexcept
```

获取 `GetCurrentHash` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Crc64::GetHashAndReset`（方法）

```cpp
UInt64 GetHashAndReset() noexcept
```

获取 `GetHashAndReset` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Crc64::Hash`（方法）

```cpp
static UInt64 Hash(const void* data, SizeType length) noexcept
```

提供 `Hash` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XxHash32`（类型）

```cpp
class XxHash32 : public NonCryptographicHashAlgorithm<XxHash32, 4> {
```

类型 `XxHash32`：职责与用法见下列公开成员。

#### `XxHash32::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `XxHash32::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `XxHash32::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `XxHash32::XxHash32`（方法）

```cpp
XxHash32() noexcept : pendingCount(0) , totalLength(0) , accumulator1(Prime1 + Prime2) , accumulator2(Prime2) , accumulator3(0) , accumulator4(0u - Prime1)
```

提供 `XxHash32` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XxHash32::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XxHash32::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XxHash32::GetCurrentHash`（方法）

```cpp
UInt32 GetCurrentHash() const noexcept
```

获取 `GetCurrentHash` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XxHash32::GetHashAndReset`（方法）

```cpp
UInt32 GetHashAndReset() noexcept
```

获取 `GetHashAndReset` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XxHash32::Hash`（方法）

```cpp
static UInt32 Hash(const void* data, SizeType length, UInt32 seed = 0) noexcept
```

提供 `Hash` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `XxHash64`（类型）

```cpp
class XxHash64 : public NonCryptographicHashAlgorithm<XxHash64, 8> {
```

类型 `XxHash64`：职责与用法见下列公开成员。

#### `XxHash64::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `XxHash64::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `XxHash64::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `XxHash64::XxHash64`（方法）

```cpp
XxHash64() noexcept : pendingCount(0) , totalLength(0) , accumulator1(Prime1 + Prime2) , accumulator2(Prime2) , accumulator3(0) , accumulator4(0ull - Prime1)
```

提供 `XxHash64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XxHash64::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XxHash64::Reset`（方法）

```cpp
void Reset() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `XxHash64::GetCurrentHash`（方法）

```cpp
UInt64 GetCurrentHash() const noexcept
```

获取 `GetCurrentHash` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XxHash64::GetHashAndReset`（方法）

```cpp
UInt64 GetHashAndReset() noexcept
```

获取 `GetHashAndReset` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `XxHash64::Hash`（方法）

```cpp
static UInt64 Hash(const void* data, SizeType length, UInt64 seed = 0) noexcept
```

提供 `Hash` 相关的功能；具体语义见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `seed`：随机种子；相同种子产生可复现的序列。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/IO/Hashing/NonCryptographicHashAlgorithm.h

#### `Hash128`（类型）

```cpp
struct Hash128 {
```

128 位哈希值（MSVC 没有 unsigned __int128，故用独立的两个 64 位字表示）

#### `Hash128::Low64`（字段）

```cpp
UInt64 Low64
```

保存 `Low64` 的状态；类型与取值范围见声明。

#### `Hash128::High64`（字段）

```cpp
UInt64 High64
```

保存 `High64` 的状态；类型与取值范围见声明。

#### `Hash128::Hash128`（方法）

```cpp
constexpr Hash128() noexcept : Low64(0) , High64(0)
```

提供 `Hash128` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Hash128::Hash128`（方法）

```cpp
constexpr Hash128(UInt64 low64, UInt64 high64) noexcept : Low64(low64) , High64(high64)
```

提供 `Hash128` 相关的功能；具体语义见实现。

- 参数 `low64`：其类型与用途由方法签名决定。
- 参数 `high64`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Hash128::operator`（方法）

```cpp
constexpr bool operator==(const Hash128& other) const noexcept
```

提供 `operator==` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Hash128::operator`（方法）

```cpp
constexpr bool operator!=(const Hash128& other) const noexcept
```

提供 `operator!=` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteUInt64BigEndian`（方法）

```cpp
inline void WriteUInt64BigEndian(Byte* destination, UInt64 value) noexcept
```

把 64 位无符号整数写成大端字节序列

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteUInt32BigEndian`（方法）

```cpp
inline void WriteUInt32BigEndian(Byte* destination, UInt32 value) noexcept
```

把 32 位无符号整数写成大端字节序列

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm`（类型）

```cpp
class NonCryptographicHashAlgorithm {
```

非加密哈希算法公共表面（CRTP，对应 System.IO.Hashing.NonCryptographicHashAlgorithm）

- 类型参数 `Derived`：具体哈希器类型。
- 类型参数 `HashBytes`：哈希值字节数。
#### `NonCryptographicHashAlgorithm::HashLengthInBytes`（字段）

```cpp
static constexpr SizeType HashLengthInBytes = HashBytes
```

保存 `HashLengthInBytes` 的状态；类型与取值范围见声明。

#### `NonCryptographicHashAlgorithm::HashBuffer`（别名）

```cpp
using HashBuffer = std::array<Byte, HashBytes>
```

保存 `HashBuffer` 的状态；类型与取值范围见声明。

#### `NonCryptographicHashAlgorithm::Clone`（方法）

```cpp
Derived Clone() const noexcept
```

提供 `Clone` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::Append`（方法）

```cpp
void Append(Collections::Span<const Byte> data) noexcept
```

追加一段数据（Span 重载，对应 .NET 的 Append(ReadOnlySpan<byte>)）

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::Append`（方法）

```cpp
void Append(TStream& stream)
```

函数 `requires`：按参数完成对应操作。

- 参数 `candidate`：输入参数 `candidate`。
- 参数 `buffer`：输入参数 `buffer`。
- 参数 `count`：输入参数 `count`。
- 参数 `stream`：可读流。
- 返回：操作结果。
#### `NonCryptographicHashAlgorithm::WriteHashBytes`（方法）

```cpp
void WriteHashBytes(Byte* destination) const noexcept
```

把当前哈希写成大端字节序列（派生类可覆盖以自定义布局）

- 参数 `destination`：至少 HashLengthInBytes 字节的输出缓冲。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::GetCurrentHashBytes`（方法）

```cpp
HashBuffer GetCurrentHashBytes() const noexcept
```

取当前哈希的字节表示（不改变内部状态）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::GetCurrentHash`（方法）

```cpp
SizeType GetCurrentHash(Collections::Span<Byte> destination) const
```

把当前哈希写入目标 Span，返回写入字节数

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::TryGetCurrentHash`（方法）

```cpp
bool TryGetCurrentHash(Collections::Span<Byte> destination, SizeType& bytesWritten) const noexcept
```

尝试把当前哈希写入目标 Span（不足时返回 false，不抛异常）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `bytesWritten`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::GetHashAndResetBytes`（方法）

```cpp
HashBuffer GetHashAndResetBytes() noexcept
```

取当前哈希的字节表示并复位

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::GetHashAndReset`（方法）

```cpp
SizeType GetHashAndReset(Collections::Span<Byte> destination)
```

把当前哈希写入目标 Span 并复位，返回写入字节数

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::TryGetHashAndReset`（方法）

```cpp
bool TryGetHashAndReset(Collections::Span<Byte> destination, SizeType& bytesWritten) noexcept
```

尝试把当前哈希写入目标 Span 并复位（不足时不复位，返回 false）

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `bytesWritten`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::GetCurrentHashAsUInt32`（方法）

```cpp
UInt32 GetCurrentHashAsUInt32() const noexcept
```

.NET 风格的 32 位数值读取（仅 4 字节哈希可用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::GetCurrentHashAsUInt64`（方法）

```cpp
UInt64 GetCurrentHashAsUInt64() const noexcept
```

.NET 风格的 64 位数值读取（仅 8 字节哈希可用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::HashToUInt32`（方法）

```cpp
static UInt32 HashToUInt32(TArgs&&... args) noexcept
```

.NET 风格的一次性计算：HashToUInt32(data, length, ...)

- 参数 `args`：转发给 Derived::Hash 的参数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NonCryptographicHashAlgorithm::HashToUInt64`（方法）

```cpp
static UInt64 HashToUInt64(TArgs&&... args) noexcept
```

.NET 风格的一次性计算：HashToUInt64(data, length, ...)

- 参数 `args`：转发给 Derived::Hash 的参数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/Hashing/XxHash3.h

#### `XxHash3State`（类型）

```cpp
struct XxHash3State {
```

XXH3 流式状态（累加器 / 密钥 / 内部缓冲 / 计数器）

#### `XxHash3State::BufferedCount`（字段）

```cpp
UInt32 BufferedCount
```

Buffer 中当前暂存的有效字节数，取值 0..255。

#### `XxHash3State::StripesProcessedInCurrentBlock`（字段）

```cpp
UInt64 StripesProcessedInCurrentBlock
```

当前 1024 字节块内已消费的 stripe 数，达到块上限时触发 scramble 并归零。

#### `XxHash3State::TotalLength`（字段）

```cpp
UInt64 TotalLength
```

累计追加的总字节数，参与摘要计算以区分不同长度的输入。

#### `XxHash3State::Seed`（字段）

```cpp
UInt64 Seed
```

构造时的原始种子，Reset 后保留，用于重新初始化或短输入路径。

#### `XxHash3Core`（类型）

```cpp
struct XxHash3Core {
```

XXH3 标量内核：常量、短/中/长输入路径与流式状态机

#### `XxHash3Core::StripeLengthBytes`（字段）

```cpp
static constexpr SizeType StripeLengthBytes = 64
```

单个 stripe 的字节宽度，固定为 64；累加器与缓冲布局均以此为单位。

#### `XxHash3Core::SecretLengthBytes`（字段）

```cpp
static constexpr SizeType SecretLengthBytes = 192
```

内部密钥长度，固定为 192 字节，与官方 XXH3_kSecret 一致。

#### `XxHash3Core::SecretLastAccStartBytes`（字段）

```cpp
static constexpr SizeType SecretLastAccStartBytes = 7
```

最后一个 stripe 使用的密钥偏移（距密钥尾部 7 字节处开始），区别于常规 stripe 密钥。

#### `XxHash3Core::SecretConsumeRateBytes`（字段）

```cpp
static constexpr SizeType SecretConsumeRateBytes = 8
```

相邻 stripe 使用密钥的偏移增量，固定为 8 字节（一个 64 位字）。

#### `XxHash3Core::SecretMergeAccsStartBytes`（字段）

```cpp
static constexpr SizeType SecretMergeAccsStartBytes = 11
```

合并累加器时使用的密钥起始偏移，固定为 11 字节。

#### `XxHash3Core::sizeof`（方法）

```cpp
static constexpr SizeType AccumulatorCount = StripeLengthBytes / sizeof(UInt64)
```

累加器个数，等于一个 stripe 中 64 位字的数量（64/8=8）。

#### `XxHash3Core::MidSizeMaxBytes`（字段）

```cpp
static constexpr SizeType MidSizeMaxBytes = 240
```

中/短输入路径的长度上限 240 字节；超过此长度改用累加器长输入路径。

#### `XxHash3Core::InternalBufferLengthBytes`（字段）

```cpp
static constexpr SizeType InternalBufferLengthBytes = 256
```

流式内部缓冲长度 256 字节，恰好容纳 4 个 stripe。

#### `XxHash3Core::InternalBufferStripes`（字段）

```cpp
static constexpr SizeType InternalBufferStripes = InternalBufferLengthBytes / StripeLengthBytes
```

内部缓冲可容纳的 stripe 数（256/64=4），满此数即消化到累加器。

#### `XxHash3Core::Prime64_1`（字段）

```cpp
static constexpr UInt64 Prime64_1 = 0x9E3779B185EBCA87ull
```

XXH3 使用的 64 位奇素数常量 1，用于长度与起始值缩放。

#### `XxHash3Core::Prime64_2`（字段）

```cpp
static constexpr UInt64 Prime64_2 = 0xC2B2AE3D27D4EB4Full
```

64 位素数常量 2，用于雪崩与高字计算。

#### `XxHash3Core::Prime64_3`（字段）

```cpp
static constexpr UInt64 Prime64_3 = 0x165667B19E3779F9ull
```

64 位素数常量 3，用于 XXH64 风格雪崩。

#### `XxHash3Core::Prime64_4`（字段）

```cpp
static constexpr UInt64 Prime64_4 = 0x85EBCA77C2B2AE63ull
```

64 位素数常量 4，用于 128 位高字加权。

#### `XxHash3Core::Prime64_5`（字段）

```cpp
static constexpr UInt64 Prime64_5 = 0x27D4EB2F165667C5ull
```

64 位素数常量 5，用于累加器初值。

#### `XxHash3Core::Prime32_1`（字段）

```cpp
static constexpr UInt32 Prime32_1 = 0x9E3779B1u
```

32 位素数常量 1（黄金比例），用于 scramble 与乘法混合。

#### `XxHash3Core::Prime32_2`（字段）

```cpp
static constexpr UInt32 Prime32_2 = 0x85EBCA77u
```

32 位素数常量 2，用作累加器初值。

#### `XxHash3Core::Prime32_3`（字段）

```cpp
static constexpr UInt32 Prime32_3 = 0xC2B2AE3Du
```

32 位素数常量 3，用作累加器初值。

#### `XxHash3Core::Prime32_5`（字段）

```cpp
static constexpr UInt32 Prime32_5 = 0x165667B1u
```

32 位素数常量 5，用作累加器初值（常量 4 未用于此表）。

#### `XxHash3Core::DefaultSecret`（字段）

```cpp
static constexpr Byte DefaultSecret[192] = { 0xb8, 0xfe, 0x6c, 0x39, 0x23, 0xa4, 0x4b, 0xbe, 0x7c, 0x01, 0x81, 0x2c, 0xf7, 0x21, 0xad, 0x1c, 0xde, 0xd4, 0x6d, 0xe9, 0x83, 0x90, 0x97, 0xdb, 0x72, 0x40, 0xa4, 0xa4, 0xb7, 0xb3, 0x67, 0x1f, 0xcb, 0x79, 0xe6, 0x4e, 0xcc, 0xc0, 0xe5, 0x78, 0x82, 0x5a, ...
```

字段 `XXH3_kSecret`（192 字节默认密钥，与官方实现一致）

#### `XxHash3Core::SecretWords`（字段）

```cpp
static constexpr UInt64 SecretWords[16] = { 0xBE4BA423396CFEB8ull, 0x1CAD21F72C81017Cull, 0xDB979083E96DD4DEull, 0x1F67B3B7A4A44072ull, 0x78E5C0CC4EE679CBull, 0x2172FFCC7DD05A82ull, 0x8E2443F7744608B8ull, 0x4C263A81E69035E0ull, 0xCB00C391BB52283Cull, 0xA32E531B8B65D088ull, 0x4EF90DA297486471ull, ...
```

字段 `SecretWords`（默认密钥按 8 字节小端字读取）

#### `XxHash3Core::Secret3Words`（字段）

```cpp
static constexpr UInt64 Secret3Words[14] = { 0x81017CBE4BA42339ull, 0x6DD4DE1CAD21F72Cull, 0xA44072DB979083E9ull, 0xE679CB1F67B3B7A4ull, 0xD05A8278E5C0CC4Eull, 0x4608B82172FFCC7Dull, 0x9035E08E2443F774ull, 0x52283C4C263A81E6ull, 0x65D088CB00C391BBull, 0x486471A32E531B8Bull, 0xEF19384EF90DA297ull,...
```

字段 `Secret3Words`（密钥偏移 3 字节后的 8 字节小端字）

#### `XxHash3Core::ReverseEndianness32`（方法）

```cpp
static UInt32 ReverseEndianness32(UInt32 value) noexcept
```

反转 32 位无符号整数的字节序（大端↔小端互换），是 XXH3 短输入路径中调整 seed 与混合字序的基础操作。纯位运算，无分支。

- 参数 `value`：待反转的 32 位字，任意取值。
- 返回：字节序反转后的 32 位字；调用两次可还原原值。
#### `XxHash3Core::ReverseEndianness64`（方法）

```cpp
static UInt64 ReverseEndianness64(UInt64 value) noexcept
```

反转 64 位无符号整数的字节序（大端↔小端互换），用于 9..16 字节输入路径中把低位字转为统一字节序。纯位运算，无分支。

- 参数 `value`：待反转的 64 位字，任意取值。
- 返回：字节序反转后的 64 位字；自逆，调用两次还原。
#### `XxHash3Core::WriteUInt64LE`（方法）

```cpp
static void WriteUInt64LE(Byte* destination, UInt64 value) noexcept
```

把 64 位字按小端字节序写到目标缓冲区（低字节在前），与 XXH3 密钥混合时按小端读取的约定配套。不检查目标容量，调用方须保证至少 8 字节可写。

- 参数 `destination`：至少 8 字节的可写缓冲首地址；非空。
- 参数 `value`：要写入的 64 位字。
#### `XxHash3Core::Multiply32To64`（方法）

```cpp
static UInt64 Multiply32To64(UInt32 left, UInt32 right) noexcept
```

把两个 32 位无符号整数相乘并返回 64 位无符号乘积，避免中间溢出。用于 stripe 混合中对 32 位半字做精确乘法。

- 参数 `left`：左乘数，32 位无符号值。
- 参数 `right`：右乘数，32 位无符号值。
- 返回：精确乘积，范围不超过 (2^32-1)^2，必然可由 64 位表示。
#### `XxHash3Core::Multiply64To128`（方法）

```cpp
static UInt64 Multiply64To128(UInt64 left, UInt64 right, UInt64& lower) noexcept
```

计算两个 64 位无符号整数的 128 位完整乘积，用 32 位 limb 手工展开，避免依赖 MSVC 缺失的 __int128。是雪崩与混合函数保持跨平台一致结果的关键。

- 参数 `left`：被乘数，任意 64 位值。
- 参数 `right`：乘数，任意 64 位值。
- 参数 `lower`：输出参数：接收乘积的低 64 位；必然被写入。
- 返回：乘积的高 64 位；与 lower 合起来构成完整的 128 位结果。
#### `XxHash3Core::Multiply64To128ThenFold`（方法）

```cpp
static UInt64 Multiply64To128ThenFold(UInt64 left, UInt64 right) noexcept
```

计算 64×64 完整乘积后把低 64 位与高 64 位异或折叠成一个 64 位字，是 XXH3 混合函数的主要不可逆压缩原语。

- 参数 `left`：被乘数，任意 64 位值。
- 参数 `right`：乘数，任意 64 位值。
- 返回：乘积低字与高字的异或，作为混合后的 64 位结果。
#### `XxHash3Core::XorShift`（方法）

```cpp
static UInt64 XorShift(UInt64 value, int shift) noexcept
```

把 value 与其右移 shift 位的结果异或（x ^= x >> shift），一种廉价的位扩散原语，被雪崩与混合函数反复使用。

- 参数 `value`：输入 64 位字。
- 参数 `shift`：右移位数，必须在 1..63 范围内；超出该范围在 C++ 中是未定义行为。
- 返回：异或扩散后的 64 位字。
#### `XxHash3Core::Avalanche`（方法）

```cpp
static UInt64 Avalanche(UInt64 hash) noexcept
```

XXH3 快速雪崩：两次 xor-shift 夹一次乘法，把已部分混合的 64 位字彻底扩散。比 XXH64 雪崩更短，用于长/中输入的最终压缩。

- 参数 `hash`：待雪崩的 64 位字，通常已含输入与长度信息。
- 返回：扩散均匀后的 64 位哈希字。
#### `XxHash3Core::XxHash64Avalanche`（方法）

```cpp
static UInt64 XxHash64Avalanche(UInt64 hash) noexcept
```

XXH64 风格的雪崩（三轮 xor-shift + 乘法），用于 0..16 字节短输入路径，保证与官方 XXH3 在这些长度上的参考值一致。

- 参数 `hash`：待雪崩的 64 位字。
- 返回：扩散后的 64 位哈希字。
#### `XxHash3Core::Rrmxmx`（方法）

```cpp
static UInt64 Rrmxmx(UInt64 hash, UInt32 length) noexcept
```

rrmxmx 强雪崩：旋转-异或-乘法组合，并把输入长度混入结果，专用于 4..8 字节短输入以改善小输入的分布质量。

- 参数 `hash`：待雪崩的 64 位字，已含输入字节。
- 参数 `length`：输入长度（字节），参与混合使不同长度的同值输入产生不同结果。
- 返回：扩散后的 64 位哈希字。
#### `XxHash3Core::Mix16Bytes`（方法）

```cpp
static UInt64 Mix16Bytes(const Byte* source, UInt64 secretLow, UInt64 secretHigh, UInt64 seed) noexcept
```

把 16 字节输入按小端读成两个 64 位字，分别与带种子的密钥字异或后做 64×64→128 折叠并相加，得到 64 位混合值。是 17..240 字节路径的基本混合单元。

- 参数 `source`：指向 16 字节输入块首地址，按小端读取两个 64 位字。
- 参数 `secretLow`：与低 8 字节异或的密钥字。
- 参数 `secretHigh`：与高 8 字节异或的密钥字。
- 参数 `seed`：哈希种子，加减到密钥字上实现种子化。
- 返回：两个字混合折叠后相加的 64 位结果。
#### `XxHash3Core::InitializeAccumulators`（方法）

```cpp
static void InitializeAccumulators(UInt64* accumulators) noexcept
```

把 8 个累加器设为 XXH3 规定的初始常量（一组素数）。这些初值决定了算法的雪崩起点，必须在处理任何 stripe 前设置。

- 参数 `accumulators`：至少 8 个 UInt64 的累加器数组首地址，原地覆写。
#### `XxHash3Core::DeriveSecretFromSeed`（方法）

```cpp
static void DeriveSecretFromSeed(Byte* destination, UInt64 seed) noexcept
```

从种子派生 192 字节内部密钥：逐 16 字节块对默认密钥的低/高 64 位字分别加、减种子。seed=0 时无需调用，直接用默认密钥；非零种子下保证不同种子得到不同密钥。

- 参数 `destination`：至少 192 字节的密钥缓冲首地址；非空，调用后被完全覆写。
- 参数 `seed`：派生用种子，按位解释为无符号 64 位。
#### `XxHash3Core::Reset`（方法）

```cpp
static void Reset(XxHash3State& state) noexcept
```

把流式状态复位到初始点：清零缓冲计数、stripe 与总长度计数，并把 8 个累加器重设为 XXH3 初始常量。种子与派生密钥保持不变，使同一状态可重复用于多段数据。

- 参数 `state`：要复位的流式状态，原地修改。
#### `XxHash3Core::Initialize`（方法）

```cpp
static void Initialize(XxHash3State& state, UInt64 seed) noexcept
```

流式 API 的 init 步骤：写入种子、按 seed 准备密钥（零种子直接用默认密钥，否则派生），再复位累加器与计数。每个新建的 XxHash3/XxHash128 实例在首次 Append 前都会走这里。

- 参数 `state`：要初始化的流式状态，原地修改。
- 参数 `seed`：哈希种子，按位解释为无符号 64 位；0 表示使用默认密钥。
#### `XxHash3Core::Accumulate512`（方法）

```cpp
static void Accumulate512(UInt64* accumulators, const Byte* source, const Byte* secret) noexcept
```

把一个 64 字节 stripe 混入 8 个累加器：每个 8 字节字按小端读取，与对应密钥字异或后做 32×32→64 乘法累加到累加器，同时把原值累加到相邻累加器。一次调用消耗恰好 64 字节。

- 参数 `accumulators`：8 元素累加器数组，原地更新。
- 参数 `source`：指向 64 字节输入块首地址。
- 参数 `secret`：指向密钥缓冲，至少提供 64 字节可读；实际使用位置由调用方通过偏移指定。
#### `XxHash3Core::ScrambleAccumulators`（方法）

```cpp
static void ScrambleAccumulators(UInt64* accumulators, const Byte* secret) noexcept
```

在每个 1024 字节块结束时打乱 8 个累加器：对各自做 xor-shift、异或密钥尾部字再乘素数，防止累加器在长输入中线性增长导致信息丢失。密钥使用缓冲尾部区域以区别于数据混合。

- 参数 `accumulators`：8 元素累加器数组，原地打乱。
- 参数 `secret`：指向密钥尾部用于 scramble 的 64 字节区域首地址。
#### `XxHash3Core::Accumulate`（方法）

```cpp
static void Accumulate(UInt64* accumulators, const Byte* source, const Byte* secret, SizeType stripes, bool scramble = false, SizeType blockCount = 1) noexcept
```

连续处理多个 stripe 的批量入口：按 blockCount 分块，每块处理 stripes 个 64 字节 stripe，块末按需 scramble。stripe 索引用密钥的不同 8 字节偏移，使相邻 stripe 使用不同密钥片段。

- 参数 `accumulators`：8 元素累加器数组，原地更新。
- 参数 `source`：输入字节缓冲区首地址。
- 参数 `secret`：192 字节密钥缓冲首地址。
- 参数 `stripes`：每个块内处理的 stripe 数量，每个 stripe 消耗 64 字节。
- 参数 `scramble`：是否在每块结束时打乱累加器；默认 false，长输入主循环传 true。
- 参数 `blockCount`：处理的块数，默认 1。
#### `XxHash3Core::HashInternalLoop`（方法）

```cpp
static void HashInternalLoop(UInt64* accumulators, const Byte* source, SizeType length, const Byte* secret) noexcept
```

大于 240 字节输入的主累加循环：先按整块（16 个 stripe = 1024 字节）处理并在块边界 scramble，再处理剩余整 stripe，最后单独处理末尾一个 stripe（使用密钥尾部偏移）。

- 参数 `accumulators`：8 元素累加器数组，原地更新。
- 参数 `source`：输入字节缓冲区首地址。
- 参数 `length`：输入字节总数，必须大于 240。
- 参数 `secret`：192 字节密钥缓冲首地址。
#### `XxHash3Core::MergeAccumulators`（方法）

```cpp
static UInt64 MergeAccumulators(const UInt64* accumulators, const Byte* secret, UInt64 start) noexcept
```

把 8 个累加器与密钥合并成单一 64 位摘要：相邻累加器两两异或密钥字后做 128 位折叠相乘并累加到起始值 start，最后雪崩。start 通常含长度信息以区分不同长度的输入。

- 参数 `accumulators`：8 元素累加器数组，只读。
- 参数 `secret`：指向合并用密钥区域（通常是偏移后的密钥缓冲）。
- 参数 `start`：累加起始值，一般设为 length × Prime64_1。
- 返回：合并并雪崩后的 64 位摘要。
#### `XxHash3Core::ConsumeStripes`（方法）

```cpp
static void ConsumeStripes(UInt64* accumulators, UInt64& stripesSoFar, UInt64 stripesPerBlock, const Byte* source, UInt64 stripes, const Byte* secret) noexcept
```

消费若干 stripe，必要时在当前块末尾 scramble 并跨入下一块。维护 stripesSoFar 这一跨 Append 调用的块内进度，使流式累加与一次性累加在块边界处行为一致。

- 参数 `accumulators`：8 元素累加器数组，原地更新。
- 参数 `stripesSoFar`：输入输出参数：当前块已消费的 stripe 数，跨块后归零重计。
- 参数 `stripesPerBlock`：每个块的 stripe 总数，达到此值触发 scramble。
- 参数 `source`：输入字节缓冲区首地址。
- 参数 `stripes`：本次要消费的 stripe 数量。
- 参数 `secret`：192 字节密钥缓冲首地址。
#### `XxHash3Core::Append`（方法）

```cpp
static void Append(XxHash3State& state, const Byte* source, SizeType length) noexcept
```

流式 API 的 update 核心：把 length 字节并入状态。先填满内部 256 字节缓冲并消化为 stripe，超过一个块的大小则直接对源数据按 64 字节 stripe 累加并在块边界 scramble，剩余尾部缓存到下次调用或收尾。多次调用等价于字节拼接。

- 参数 `state`：流式状态，原地更新累加器、缓冲与计数。
- 参数 `source`：输入字节缓冲区首地址，无对齐要求；length 为 0 时允许为空。
- 参数 `length`：本次追加的字节数（字节），可为 0。
#### `XxHash3Core::DigestLong`（方法）

```cpp
static void DigestLong(const XxHash3State& state, UInt64* accumulators, const Byte* secret) noexcept
```

长输入路径收尾：在累加器副本上消化缓冲中的最后若干 stripe，并把尾部不足一个 stripe 的字节与缓冲末尾拼接成一个 64 字节末 stripe。接收副本而非原状态，保证 GetCurrentHash 可重复调用而不破坏流式状态。

- 参数 `state`：只读的流式状态，提供缓冲内容与计数。
- 参数 `accumulators`：累加器副本，原地更新；调用方应在调用前复制状态中的累加器。
- 参数 `secret`：192 字节密钥缓冲首地址。
#### `XxHash3Core::Hash64Length1To3`（方法）

```cpp
static UInt64 Hash64Length1To3(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 1..3 字节的 64 位短输入路径：取首字节、中间字节、末字节拼成 32 位值并混入长度与种子后做 XXH64 雪崩。至少一个字节。

- 参数 `source`：指向 1..3 字节输入的首地址；至少读取 source[length-1]。
- 参数 `length`：输入字节数，调用方保证在 1..3 内。
- 参数 `seed`：无符号 64 位种子。
- 返回：该短输入的 64 位 XXH3 摘要。
#### `XxHash3Core::Hash64Length4To8`（方法）

```cpp
static UInt64 Hash64Length4To8(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 4..8 字节的 64 位短输入路径：读取首尾各 4 字节组成 64 位字，与种子化密钥异或后走 rrmxmx 强雪崩。

- 参数 `source`：指向 4..8 字节输入的首地址，按小端读取首尾 4 字节。
- 参数 `length`：输入字节数，调用方保证在 4..8 内。
- 参数 `seed`：无符号 64 位种子，先做字节序变换再参与混合。
- 返回：该短输入的 64 位 XXH3 摘要。
#### `XxHash3Core::Hash64Length9To16`（方法）

```cpp
static UInt64 Hash64Length9To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 9..16 字节的 64 位短输入路径：读取首尾各 8 字节并与密钥异或，加上长度与折叠乘积后做 Avalanche。

- 参数 `source`：指向 9..16 字节输入的首地址，按小端读取首尾 8 字节。
- 参数 `length`：输入字节数，调用方保证在 9..16 内。
- 参数 `seed`：无符号 64 位种子，加减到密钥字上。
- 返回：该短输入的 64 位 XXH3 摘要。
#### `XxHash3Core::Hash64Length0To16`（方法）

```cpp
static UInt64 Hash64Length0To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 0..16 字节的统一入口：按长度分派到 1..3、4..8、9..16 路径，长度 0 时直接返回种子与密钥异或后的雪崩值（不读取 source）。

- 参数 `source`：输入首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，调用方保证不超过 16。
- 参数 `seed`：无符号 64 位种子。
- 返回：该输入的 64 位 XXH3 摘要。
#### `XxHash3Core::Hash64Length17To128`（方法）

```cpp
static UInt64 Hash64Length17To128(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 17..128 字节的 64 位路径：以长度乘素数起始，按 (length-1)/32 分支用 Mix16Bytes 混合首尾各 1..4 对 16 字节块（fallthrough 累积），最后 Avalanche。

- 参数 `source`：输入首地址，按不同分支读取首尾若干 16 字节块。
- 参数 `length`：输入字节数，调用方保证在 17..128 内。
- 参数 `seed`：无符号 64 位种子。
- 返回：该长度区间的 64 位 XXH3 摘要。
#### `XxHash3Core::Hash64Length129To240`（方法）

```cpp
static UInt64 Hash64Length129To240(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 129..240 字节的 64 位路径：先混合前 8 个 16 字节块并雪崩，再用 Secret3Words（偏移 3 字节的密钥字）按剩余长度混合后续块，末尾块用固定常量，最后再次雪崩。

- 参数 `source`：输入首地址。
- 参数 `length`：输入字节数，调用方保证在 129..240 内。
- 参数 `seed`：无符号 64 位种子。
- 返回：该长度区间的 64 位 XXH3 摘要。
#### `XxHash3Core::Hash64LengthOver240`（方法）

```cpp
static UInt64 Hash64LengthOver240(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度大于 240 字节的 64 位长输入路径：按种子准备密钥，初始化累加器后走 HashInternalLoop 主循环，最后用含长度的起始值合并累加器。

- 参数 `source`：输入首地址。
- 参数 `length`：输入字节数，调用方保证大于 240。
- 参数 `seed`：无符号 64 位种子，非零时派生临时密钥。
- 返回：长输入的 64 位 XXH3 摘要。
#### `XxHash3Core::Hash64`（方法）

```cpp
static UInt64 Hash64(const Byte* source, SizeType length, UInt64 seed) noexcept
```

一次性计算 XXH3-64 的内部入口：按长度分派到 0..16、17..128、129..240 或大于 240 字节的累加器路径。比流式接口更省状态，适合数据一次性可用的场景。

- 参数 `source`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，函数内部截断为 32 位。
- 参数 `seed`：无符号 64 位种子。
- 返回：输入字节的 64 位 XXH3 摘要，与流式接口对相同数据的结果一致。
#### `XxHash3Core::Mix32Bytes`（方法）

```cpp
static void Mix32Bytes(UInt64& accLow, UInt64& accHigh, const Byte* input1, const Byte* input2, UInt64 secret1, UInt64 secret2, UInt64 secret3, UInt64 secret4, UInt64 seed) noexcept
```

把两个 16 字节输入块交叉混合进 XXH3-128 的低/高累加器：每块与两个密钥字混合后累加到一侧累加器，再异或另一块的和，形成双向扩散。是 17..240 字节 128 位路径的基本单元。

- 参数 `accLow`：低累加器，原地更新。
- 参数 `accHigh`：高累加器，原地更新。
- 参数 `input1`：指向第一个 16 字节输入块。
- 参数 `input2`：指向第二个 16 字节输入块。
- 参数 `secret1`：与 input1 混合的第一个密钥字。
- 参数 `secret2`：与 input1 混合的第二个密钥字。
- 参数 `secret3`：与 input2 混合的第一个密钥字。
- 参数 `secret4`：与 input2 混合的第二个密钥字。
#### `XxHash3Core::AvalancheHash`（方法）

```cpp
static Hash128 AvalancheHash(UInt64 accLow, UInt64 accHigh, UInt32 length, UInt64 seed) noexcept
```

XXH3-128 的最终雪崩：低字为两累加器之和，高字为两累加器按素数的加权和减去含长度与种子的项，再各自雪崩（高字取负）。产生两个统计独立的 64 位字。

- 参数 `accLow`：低累加器值。
- 参数 `accHigh`：高累加器值。
- 参数 `length`：输入字节数，参与高字计算以区分长度。
- 参数 `seed`：哈希种子，参与高字计算实现种子化。
- 返回：128 位摘要 Hash128(低字, 高字)，两字均经雪崩处理。
#### `XxHash3Core::Hash128Length1To3`（方法）

```cpp
static Hash128 Hash128Length1To3(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 1..3 字节的 128 位短输入路径：由首/中/末字节拼出低 32 位值，旋转其字节反转得高 32 位值，分别与不同密钥字异或后各做 XXH64 雪崩，形成两个独立的 64 位字。

- 参数 `source`：指向 1..3 字节输入的首地址。
- 参数 `length`：输入字节数，调用方保证在 1..3 内。
- 参数 `seed`：无符号 64 位种子，加减到两个密钥字上。
- 返回：该短输入的 128 位 Hash128 摘要。
#### `XxHash3Core::Hash128Length4To8`（方法）

```cpp
static Hash128 Hash128Length4To8(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 4..8 字节的 128 位短输入路径：首尾各 4 字节组成 64 位字并与种子化密钥异或，用 128 位乘法展开后把进位折叠进高位，再分别雪崩两字。

- 参数 `source`：指向 4..8 字节输入的首地址，按小端读取首尾 4 字节。
- 参数 `length`：输入字节数，调用方保证在 4..8 内。
- 参数 `seed`：无符号 64 位种子。
- 返回：该短输入的 128 位 Hash128 摘要。
#### `XxHash3Core::Hash128Length9To16`（方法）

```cpp
static Hash128 Hash128Length9To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 9..16 字节的 128 位短输入路径：首尾各 8 字节参与两轮 128 位乘法与异或折叠，长度信息混入低位，最后两字分别雪崩。

- 参数 `source`：指向 9..16 字节输入的首地址，按小端读取首尾 8 字节。
- 参数 `length`：输入字节数，调用方保证在 9..16 内。
- 参数 `seed`：无符号 64 位种子。
- 返回：该短输入的 128 位 Hash128 摘要。
#### `XxHash3Core::Hash128Length0To16`（方法）

```cpp
static Hash128 Hash128Length0To16(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 0..16 字节的 128 位统一入口：按长度分派到 1..3、4..8、9..16 路径，长度 0 时对种子与两组密钥字分别做 XXH64 雪崩（不读取 source）。

- 参数 `source`：输入首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，调用方保证不超过 16。
- 参数 `seed`：无符号 64 位种子。
- 返回：该输入的 128 位 Hash128 摘要。
#### `XxHash3Core::Hash128Length17To128`（方法）

```cpp
static Hash128 Hash128Length17To128(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 17..128 字节的 128 位路径：以长度乘素数作低累加器起点，按 (length-1)/32 分支用 Mix32Bytes 混合首尾各 1..4 对 16 字节块，最后 AvalancheHash 产出两字。

- 参数 `source`：输入首地址，按分支读取首尾若干 32 字节块。
- 参数 `length`：输入字节数，调用方保证在 17..128 内。
- 参数 `seed`：无符号 64 位种子。
- 返回：该长度区间的 128 位 Hash128 摘要。
#### `XxHash3Core::Hash128Length129To240`（方法）

```cpp
static Hash128 Hash128Length129To240(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度 129..240 字节的 128 位路径：先混合前 4 个 32 字节块并分别雪崩高低累加器，再用 Secret3Words 按剩余长度混合后续块，末尾块用固定常量与负种子，最后 AvalancheHash。

- 参数 `source`：输入首地址。
- 参数 `length`：输入字节数，调用方保证在 129..240 内。
- 参数 `seed`：无符号 64 位种子。
- 返回：该长度区间的 128 位 Hash128 摘要。
#### `XxHash3Core::Hash128LengthOver240`（方法）

```cpp
static Hash128 Hash128LengthOver240(const Byte* source, UInt32 length, UInt64 seed) noexcept
```

长度大于 240 字节的 128 位长输入路径：按种子准备密钥并初始化累加器，走 HashInternalLoop 后对同一组累加器用两个不同的密钥偏移与起始值各合并一次，得到高低两个 64 位字。

- 参数 `source`：输入首地址。
- 参数 `length`：输入字节数，调用方保证大于 240。
- 参数 `seed`：无符号 64 位种子，非零时派生临时密钥。
- 返回：长输入的 128 位 Hash128 摘要。
#### `XxHash3Core::Hash128Bits`（方法）

```cpp
static Hash128 Hash128Bits(const Byte* source, SizeType length, UInt64 seed) noexcept
```

一次性计算 XXH3-128 的内部入口：按长度分派到短/中/长输入路径，长输入对高低两个 64 位字分别以不同起始值合并累加器。比流式接口更省状态。

- 参数 `source`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，函数内部截断为 32 位。
- 参数 `seed`：无符号 64 位种子。
- 返回：输入字节的 128 位 Hash128 摘要，与流式接口对相同数据的结果一致。
#### `XxHash3Core::XxHash3`（类型）

```cpp
class XxHash3 : public NonCryptographicHashAlgorithm<XxHash3, 8> {
```

类型 `XxHash3`：职责与用法见下列公开成员。

#### `XxHash3Core::XxHash3::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `XxHash3Core::XxHash3::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `XxHash3Core::XxHash3::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `XxHash3Core::XxHash3::XxHash3`（方法）

```cpp
XxHash3() noexcept : XxHash3(0)
```

构造种子为 0 的 XXH3-64 流式实例（等价于 .NET 的 XxHash3()）。初始缓冲为空、8 个累加器为初始值，构造后可直接 Append；需要自定义种子请用带 seed 的重载。

#### `XxHash3Core::XxHash3::XxHash3`（方法）

```cpp
explicit XxHash3(Int64 seed) noexcept
```

用 64 位种子构造 XXH3-64 流式实例（对应 .NET 的 XxHash3(long seed)）。种子按位转为无符号并派生 192 字节密钥；seed 为 0 时使用官方默认密钥。构造后处于可立即 Append 的初始状态。

- 参数 `seed`：哈希种子，按位解释为 64 位、无取值范围限制；0 表示采用默认密钥。不同种子产生互不兼容的摘要，同一实例在 Reset 后保留该种子。
#### `XxHash3Core::XxHash3::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

把一段字节追加到流式状态（流式 API 的 update 步骤）。可多次调用，累积效果等价于把所有片段按调用顺序拼接后一次性求哈希；内部以 256 字节缓冲暂存不足一个 stripe 的尾部，满 64 字节即并入 8 个累加器，并按 1024 字节块边界自动 scramble。无内存分配、不抛异常。

- 参数 `data`：待追加字节缓冲区首地址，按字节读取、无对齐要求；length 为 0 时允许为空指针。数据内容在返回前已被复制或消化，调用方可立即释放。
- 参数 `length`：待追加字节数（单位为字节），可为 0（空操作）。总长度超过 240 字节后切换到长输入累加路径。
#### `XxHash3Core::XxHash3::Reset`（方法）

```cpp
void Reset() noexcept
```

把流式状态复位到初始点（清空缓冲、累加器与长度计数器），保留构造时的种子与派生密钥。用于复用同一实例对不同数据段分别求哈希；等价于重新构造但免去密钥派生。

#### `XxHash3Core::XxHash3::GetCurrentHash`（方法）

```cpp
UInt64 GetCurrentHash() const noexcept
```

返回目前已追加字节的 XXH3-64 摘要（流式 API 的 final/peek 步骤），不修改内部状态，可重复调用。长度不超过 240 字节时直接走短/中路径，否则复制累加器后做长输入收尾，避免破坏流式状态。

- 返回：当前内容的 64 位 XXH3 摘要；未追加任何数据时返回该种子对应的空输入哈希（确定性常量）。结果不受主机字节序影响。
#### `XxHash3Core::XxHash3::GetHashAndReset`（方法）

```cpp
UInt64 GetHashAndReset() noexcept
```

取当前摘要并立即复位（finalize-and-reset 一步完成），等价于先 GetCurrentHash() 再 Reset()。适用于逐条记录求哈希后马上处理下一条的场景，避免两次调用之间的状态误用。

- 返回：复位前的 64 位 XXH3 摘要；返回后实例回到初始状态，种子保留，可直接开始下一段 Append。
#### `XxHash3Core::XxHash3::WriteHashBytes`（方法）

```cpp
void WriteHashBytes(Byte* destination) const noexcept
```

把当前 64 位摘要按大端字节序写成 8 字节（与 .NET GetCurrentHash(Span) 的字节序约定一致：最高有效字节在前）。不改变内部状态。调用方须保证目标可写且不少于 8 字节。

- 参数 `destination`：至少 8 字节可写缓冲区的首地址；非空。函数写入后不返回写入长度，固定为 8 字节。
#### `XxHash3Core::XxHash3::Hash`（方法）

```cpp
static UInt64 Hash(const void* data, SizeType length, Int64 seed = 0) noexcept
```

一次性（one-shot）计算 XXH3-64 摘要，对应 .NET 的 XxHash3.HashToUInt64。按输入长度自动选择路径：0..16、17..128、129..240 字节与大于 240 字节的累加器路径，长输入吞吐量显著高于 XXH64。纯函数、无状态、线程安全。

- 参数 `data`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，按字节计；函数内部截断为 32 位。
- 参数 `seed`：哈希种子，按位解释为 64 位；默认 0 使用官方默认密钥。
- 返回：输入字节的 64 位 XXH3 摘要；相同 (data, length, seed) 结果确定，与主机字节序无关。
- 说明：遵循 xxHash 官方 XXH3-64 规范，时间复杂度 O(n)。采用标量路径而非 SIMD，故结果不依赖 CPU 指令集；n 为输入字节数。
#### `XxHash3Core::XxHash3::Hash`（方法）

```cpp
static SizeType Hash(const void* data, SizeType length, Collections::Span<Byte> destination, Int64 seed = 0)
```

一次性计算 XXH3-64 并把摘要以大端 8 字节写入目标 Span（对应 .NET 的 XxHash3.HashToUInt64(Span)）。目标容量不足时抛出 ArgumentException，适合调用方确信缓冲区足够的场景；需静默失败请用 TryHash。

- 参数 `data`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，按字节计。
- 参数 `destination`：输出 Span，容量必须至少 8 字节；不足则抛 ArgumentException。
- 参数 `seed`：哈希种子，按位解释为 64 位；默认 0 使用默认密钥。
- 返回：成功写入的字节数，恒为 8（HashLengthInBytes）。
#### `XxHash3Core::XxHash3::TryHash`（方法）

```cpp
static bool TryHash(const void* data, SizeType length, Collections::Span<Byte> destination, SizeType& bytesWritten, Int64 seed = 0) noexcept
```

一次性计算 XXH3-64 并尝试以大端 8 字节写入目标 Span，不抛异常（对应 .NET 的 TryHash）。目标容量不足时静默失败，适合外部缓冲区尺寸不确定的场景；这正是它与会抛异常的 Hash(Span) 重载的区别。

- 参数 `data`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，按字节计。
- 参数 `destination`：输出 Span；容量小于 8 字节时不会写入任何内容。
- 参数 `bytesWritten`：输出参数，成功写为 8，失败写为 0；调用前无需初始化。
- 参数 `seed`：哈希种子，按位解释为 64 位；默认 0 使用默认密钥。
- 返回：目标容量不少于 8 字节且写入成功时返回 true；容量不足时返回 false，且 bytesWritten 置 0。
#### `XxHash3Core::XxHash128`（类型）

```cpp
class XxHash128 : public NonCryptographicHashAlgorithm<XxHash128, 16> {
```

类型 `XxHash128`：职责与用法见下列公开成员。

#### `XxHash3Core::XxHash128::Base::Append`（别名）

```cpp
using Base::Append
```

别名 `Base::Append`：等价于声明中的目标类型。

#### `XxHash3Core::XxHash128::Base::GetCurrentHash`（别名）

```cpp
using Base::GetCurrentHash
```

别名 `Base::GetCurrentHash`：等价于声明中的目标类型。

#### `XxHash3Core::XxHash128::Base::GetHashAndReset`（别名）

```cpp
using Base::GetHashAndReset
```

别名 `Base::GetHashAndReset`：等价于声明中的目标类型。

#### `XxHash3Core::XxHash128::XxHash128`（方法）

```cpp
XxHash128() noexcept : XxHash128(0)
```

构造种子为 0 的 XXH3-128 流式实例（等价于 .NET 的 XxHash128()）。初始缓冲为空、累加器为初始值，构造后可直接 Append；需自定义种子请用带 seed 的重载。

#### `XxHash3Core::XxHash128::XxHash128`（方法）

```cpp
explicit XxHash128(Int64 seed) noexcept
```

用 64 位种子构造 XXH3-128 流式实例（对应 .NET 的 XxHash128(long seed)）。种子按位派生 192 字节密钥；seed 为 0 时使用官方默认密钥。构造后处于可立即 Append 的初始状态。

- 参数 `seed`：哈希种子，按位解释为 64 位、无取值范围限制；0 表示采用默认密钥。不同种子产生互不兼容的摘要，Reset 后保留该种子。
#### `XxHash3Core::XxHash128::Append`（方法）

```cpp
void Append(const void* data, SizeType length) noexcept
```

把一段字节追加到流式状态（update 步骤）。可多次调用，效果等价于按顺序拼接后一次性求 XXH3-128；内部 256 字节缓冲 + 8 累加器的流式状态机与 XxHash3 完全相同，仅摘要宽度不同。无分配、无异常。

- 参数 `data`：待追加字节缓冲区首地址，按字节读取、无对齐要求；length 为 0 时允许为空。内容在返回前已被复制或消化。
- 参数 `length`：待追加字节数（字节），可为 0（空操作）。
#### `XxHash3Core::XxHash128::Reset`（方法）

```cpp
void Reset() noexcept
```

复位流式状态到初始点（清空缓冲、累加器与长度计数器），保留种子与派生密钥，便于复用实例对多段数据分别求哈希。

#### `XxHash3Core::XxHash128::GetCurrentHash`（方法）

```cpp
Hash128 GetCurrentHash() const noexcept
```

返回目前已追加字节的 XXH3-128 摘要（final/peek 步骤），不修改内部状态、可重复调用。长度不超过 240 字节走短/中路径，否则复制累加器后做长输入收尾，两条路径都产生两个 64 位字组成的 Hash128。

- 返回：当前内容的 128 位摘要，以 Hash128(Low64, High64) 表示；未追加数据时返回该种子的空输入哈希（确定性常量）。
#### `XxHash3Core::XxHash128::GetHashAndReset`（方法）

```cpp
Hash128 GetHashAndReset() noexcept
```

取当前 128 位摘要并立即复位（finalize-and-reset 一步完成），等价于 GetCurrentHash() 后紧接 Reset()。适用于逐条求摘要后立刻处理下一条的场景。

- 返回：复位前的 128 位 Hash128 摘要；返回后实例回到初始状态，种子保留。
#### `XxHash3Core::XxHash128::WriteHashBytes`（方法）

```cpp
void WriteHashBytes(Byte* destination) const noexcept
```

把当前 128 位摘要写成大端 16 字节，且高 64 位字（High64）在前、低 64 位字在后——与 .NET XxHash128.GetCurrentHash() 的字节序约定一致。不改变内部状态；调用方须保证目标可写且不少于 16 字节。

- 参数 `destination`：至少 16 字节可写缓冲区的首地址；非空。固定写入 16 字节，不返回长度。
#### `XxHash3Core::XxHash128::GetCurrentHashAsUInt128`（方法）

```cpp
UInt128 GetCurrentHashAsUInt128() const noexcept
```

以单一 128 位整数读取当前摘要，仅当目标平台提供原生 128 位整型（ASL_HAS_INT128）时编译。高位在前组合 High64 与 Low64，等价于 WriteHashBytes 的大端数值视角；不改变内部状态。

- 返回：当前 128 位摘要组成的 UInt128，高 64 位为 High64、低 64 位为 Low64；未追加数据时为该种子的空输入哈希。
#### `XxHash3Core::XxHash128::Hash`（方法）

```cpp
static Hash128 Hash(const void* data, SizeType length, Int64 seed = 0) noexcept
```

一次性（one-shot）计算 XXH3-128 摘要。按长度选择短（≤16）、中（≤128/240）与长输入的双累加器路径，最终产生两个独立雪崩的 64 位字。纯函数、线程安全，对应 .NET 的 XxHash128.HashToHash128 语义。

- 参数 `data`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，按字节计；内部截断为 32 位。
- 参数 `seed`：哈希种子，按位解释为 64 位；默认 0 使用默认密钥。
- 返回：输入字节的 128 位摘要 Hash128(Low64, High64)；相同输入与种子结果确定。
#### `XxHash3Core::XxHash128::HashToHash128`（方法）

```cpp
static Hash128 HashToHash128(const void* data, SizeType length, Int64 seed = 0) noexcept
```

Hash 的 .NET 风格别名（对应 XxHash128.HashToHash128），语义与参数完全一致，便于把 .NET 代码直接移植过来时保持命名一致。

- 参数 `data`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，按字节计。
- 参数 `seed`：哈希种子，按位解释为 64 位；默认 0 使用默认密钥。
- 返回：与 Hash 相同的 128 位 Hash128 摘要。
#### `XxHash3Core::XxHash128::Hash`（方法）

```cpp
static SizeType Hash(const void* data, SizeType length, Collections::Span<Byte> destination, Int64 seed = 0)
```

一次性计算 XXH3-128 并把摘要写成大端 16 字节（High64 在前）写入目标 Span（对应 .NET 的 XxHash128.HashToUInt64(Span)）。目标容量不足时抛 ArgumentException；需静默失败请用 TryHash。

- 参数 `data`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，按字节计。
- 参数 `destination`：输出 Span，容量必须至少 16 字节；不足则抛 ArgumentException。
- 参数 `seed`：哈希种子，按位解释为 64 位；默认 0 使用默认密钥。
- 返回：成功写入的字节数，恒为 16（HashLengthInBytes）。
#### `XxHash3Core::XxHash128::TryHash`（方法）

```cpp
static bool TryHash(const void* data, SizeType length, Collections::Span<Byte> destination, SizeType& bytesWritten, Int64 seed = 0) noexcept
```

一次性计算 XXH3-128 并尝试以大端 16 字节（High64 在前）写入目标 Span，不抛异常。目标容量不足时静默失败，是与会抛异常的 Hash(Span) 重载的核心区别。

- 参数 `data`：输入字节缓冲区首地址；length 为 0 时允许为空。
- 参数 `length`：输入字节数，按字节计。
- 参数 `destination`：输出 Span；容量小于 16 字节时不会写入任何内容。
- 参数 `bytesWritten`：输出参数，成功写为 16，失败写为 0；调用前无需初始化。
- 参数 `seed`：哈希种子，按位解释为 64 位；默认 0 使用默认密钥。
- 返回：目标容量不少于 16 字节且写入成功时返回 true；容量不足时返回 false 且 bytesWritten 置 0。
## ASL/IO/IsolatedStorage/IsolatedStorageFile.h

#### `IsolatedStorageScope`（类型）

```cpp
enum class IsolatedStorageScope : UInt32 {
```

类型 `IsolatedStorageScope`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `User`（枚举值）

```cpp
User = 1
```

枚举值 `User`。

#### `Domain`（枚举值）

```cpp
Domain = 2
```

枚举值 `Domain`。

#### `Assembly`（枚举值）

```cpp
Assembly = 4
```

枚举值 `Assembly`。

#### `Roaming`（枚举值）

```cpp
Roaming = 8
```

枚举值 `Roaming`。

#### `Machine`（枚举值）

```cpp
Machine = 16
```

枚举值 `Machine`。

#### `UserAssembly`（枚举值）

```cpp
UserAssembly = User | Assembly
```

枚举值 `UserAssembly`。

#### `UserDomain`（枚举值）

```cpp
UserDomain = User | Domain
```

枚举值 `UserDomain`。

#### `UserAssemblyRoaming`（枚举值）

```cpp
UserAssemblyRoaming = User | Assembly | Roaming
```

枚举值 `UserAssemblyRoaming`。

#### `UserDomainRoaming`（枚举值）

```cpp
UserDomainRoaming = User | Domain | Roaming
```

枚举值 `UserDomainRoaming`。

#### `MachineAssembly`（枚举值）

```cpp
MachineAssembly = Machine | Assembly
```

枚举值 `MachineAssembly`。

#### `MachineDomain`（枚举值）

```cpp
MachineDomain = Machine | Domain
```

枚举值 `MachineDomain`。

#### `IsolatedStorageException`（类型）

```cpp
class IsolatedStorageException : public Runtime::Exception {
```

类型 `IsolatedStorageException`：职责与用法见下列公开成员。

#### `IsolatedStorageException::IsolatedStorageException`（方法）

```cpp
IsolatedStorageException() : Runtime::Exception(String("Isolated storage operation failed"))
```

提供 `IsolatedStorageException` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsolatedStorageException::IsolatedStorageException`（方法）

```cpp
explicit IsolatedStorageException(const String& message) : Runtime::Exception(message)
```

提供 `IsolatedStorageException` 相关的功能；具体语义见实现。

- 参数 `message`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsolatedStorageFile`（类型）

```cpp
class IsolatedStorageFile {
```

类型 `IsolatedStorageFile`：职责与用法见下列公开成员。

#### `IsolatedStorageFile::IsolatedStorageFile`（方法）

```cpp
IsolatedStorageFile()
```

提供 `IsolatedStorageFile` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsolatedStorageFile::IsolatedStorageFile`（方法）

```cpp
IsolatedStorageFile(String root, String applicationName, IsolatedStorageScope scope) : rootPath(std::move(root)) , application(std::move(applicationName)) , isolationScope(scope)
```

提供 `IsolatedStorageFile` 相关的功能；具体语义见实现。

- 参数 `root`：其类型与用途由方法签名决定。
- 参数 `applicationName`：其类型与用途由方法签名决定。
- 参数 `scope`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsolatedStorageFile::GetStore`（方法）

```cpp
static IsolatedStorageFile GetStore(IsolatedStorageScope scope, const String& applicationName)
```

函数 `GetStore`：按参数完成对应操作。

- 参数 `scope`：输入参数 `scope`。
- 参数 `applicationName`：输入参数 `applicationName`。
- 返回：操作结果。
#### `IsolatedStorageFile::GetStore`（方法）

```cpp
static IsolatedStorageFile GetStore(IsolatedStorageScope scope, const String& applicationName, const String& rootOverride)
```

用调用方指定的根目录（测试 / 便携应用常用）

#### `IsolatedStorageFile::GetUserStoreForAssembly`（方法）

```cpp
static IsolatedStorageFile GetUserStoreForAssembly(const String& applicationName)
```

获取 `GetUserStoreForAssembly` 对应的值；只读，不改变对象状态。

- 参数 `applicationName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IsolatedStorageFile::GetUserStoreForDomain`（方法）

```cpp
static IsolatedStorageFile GetUserStoreForDomain(const String& applicationName)
```

获取 `GetUserStoreForDomain` 对应的值；只读，不改变对象状态。

- 参数 `applicationName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IsolatedStorageFile::GetMachineStoreForAssembly`（方法）

```cpp
static IsolatedStorageFile GetMachineStoreForAssembly(const String& applicationName)
```

获取 `GetMachineStoreForAssembly` 对应的值；只读，不改变对象状态。

- 参数 `applicationName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IsolatedStorageFile::Root`（方法）

```cpp
const String& Root() const noexcept
```

提供 `Root` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::ApplicationName`（方法）

```cpp
const String& ApplicationName() const noexcept
```

提供 `ApplicationName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::Scope`（方法）

```cpp
IsolatedStorageScope Scope() const noexcept
```

提供 `Scope` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::GetFullPath`（方法）

```cpp
String GetFullPath(const String& relativePath) const
```

相对路径 → 绝对路径（含越界校验）

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::FileExists`（方法）

```cpp
bool FileExists(const String& relativePath) const
```

提供 `FileExists` 相关的功能；具体语义见实现。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::DirectoryExists`（方法）

```cpp
bool DirectoryExists(const String& relativePath) const
```

提供 `DirectoryExists` 相关的功能；具体语义见实现。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::GetFileSize`（方法）

```cpp
Int64 GetFileSize(const String& relativePath) const
```

获取 `GetFileSize` 对应的值；只读，不改变对象状态。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IsolatedStorageFile::GetFileNames`（方法）

```cpp
Collections::List<String> GetFileNames(const String& pattern = String("*")) const
```

根目录下的文件名（不含子目录，按名字排序由调用方决定）

- 参数 `pattern`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IsolatedStorageFile::GetDirectoryNames`（方法）

```cpp
Collections::List<String> GetDirectoryNames(const String& pattern = String("*")) const
```

获取 `GetDirectoryNames` 对应的值；只读，不改变对象状态。

- 参数 `pattern`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IsolatedStorageFile::IsEmpty`（方法）

```cpp
bool IsEmpty() const
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsolatedStorageFile::UsedSpace`（方法）

```cpp
Int64 UsedSpace() const
```

统计已占用字节数（递归）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsolatedStorageFile::CreateDirectory`（方法）

```cpp
void CreateDirectory(const String& relativePath) const
```

构造并返回 `CreateDirectory` 描述的新实例或结果。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::DeleteDirectory`（方法）

```cpp
void DeleteDirectory(const String& relativePath) const
```

移除 `DeleteDirectory` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::CreateFile`（方法）

```cpp
void CreateFile(const String& relativePath) const
```

构造并返回 `CreateFile` 描述的新实例或结果。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::DeleteFile`（方法）

```cpp
void DeleteFile(const String& relativePath) const
```

移除 `DeleteFile` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::WriteAllText`（方法）

```cpp
void WriteAllText(const String& relativePath, const String& text) const
```

执行 `WriteAllText` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::ReadAllText`（方法）

```cpp
String ReadAllText(const String& relativePath) const
```

执行 `ReadAllText` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::WriteAllBytes`（方法）

```cpp
void WriteAllBytes(const String& relativePath, const Collections::List<Byte>& data) const
```

执行 `WriteAllBytes` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::ReadAllBytes`（方法）

```cpp
Collections::List<Byte> ReadAllBytes(const String& relativePath) const
```

执行 `ReadAllBytes` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `relativePath`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsolatedStorageFile::Remove`（方法）

```cpp
void Remove() const
```

删除整个隔离存储（.NET 的 Remove）

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/MemoryMappedFiles/MemoryMappedFile.h

#### `MemoryMappedFileAccess`（类型）

```cpp
enum class MemoryMappedFileAccess : UInt8 {
```

类型 `MemoryMappedFileAccess`：职责与用法见下列公开成员。

#### `ReadOnly`（枚举值）

```cpp
ReadOnly = 0
```

枚举值 `ReadOnly`。

#### `ReadWrite`（枚举值）

```cpp
ReadWrite = 1
```

枚举值 `ReadWrite`。

#### `CopyOnWrite`（枚举值）

```cpp
CopyOnWrite = 2
```

枚举值 `CopyOnWrite`。

#### `ToWindowsProtect`（方法）

```cpp
inline DWORD ToWindowsProtect(MemoryMappedFileAccess access) noexcept
```

执行 `ToWindowsProtect` 定义的操作；具体语义见实现。

- 参数 `access`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToWindowsFileAccess`（方法）

```cpp
inline DWORD ToWindowsFileAccess(MemoryMappedFileAccess access) noexcept
```

执行 `ToWindowsFileAccess` 定义的操作；具体语义见实现。

- 参数 `access`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToWindowsViewAccess`（方法）

```cpp
inline DWORD ToWindowsViewAccess(MemoryMappedFileAccess access) noexcept
```

执行 `ToWindowsViewAccess` 定义的操作；具体语义见实现。

- 参数 `access`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FlushView`（方法）

```cpp
inline void FlushView(void* address, SizeType length) noexcept
```

执行 `FlushView` 定义的操作；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnmapView`（方法）

```cpp
inline void UnmapView(void* address, SizeType length) noexcept
```

执行 `UnmapView` 定义的操作；具体语义见实现。

- 参数 `address`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `address`（字段）

```cpp
void* address
```

保存 `address` 的状态；类型与取值范围见声明。

#### `length`（字段）

```cpp
SizeType length
```

保存 `length` 的状态；类型与取值范围见声明。

#### `accessMode`（字段）

```cpp
MemoryMappedFileAccess accessMode
```

保存 `accessMode` 的状态；类型与取值范围见声明。

#### `MemoryMappedFile`（字段）

```cpp
friend class MemoryMappedFile
```

字段 `MemoryMappedFile`：保存所属类型的状态。

#### `MemoryMappedViewAccessor`（方法）

```cpp
MemoryMappedViewAccessor(void* viewAddress, SizeType viewLength, MemoryMappedFileAccess viewAccess) noexcept : address(viewAddress) , length(viewLength) , accessMode(viewAccess)
```

函数 `MemoryMappedViewAccessor`：按参数完成对应操作。

- 参数 `viewAddress`：输入参数 `viewAddress`。
- 参数 `viewLength`：输入参数 `viewLength`。
- 参数 `viewAccess`：输入参数 `viewAccess`。
- 返回：操作结果。
#### `MemoryMappedViewAccessor`（方法）

```cpp
MemoryMappedViewAccessor() noexcept : address(nullptr) , length(0) , accessMode(MemoryMappedFileAccess::ReadOnly)
```

提供 `MemoryMappedViewAccessor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `~MemoryMappedViewAccessor`（方法）

```cpp
~MemoryMappedViewAccessor()
```

提供 `~MemoryMappedViewAccessor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewAccessor`（方法）

```cpp
MemoryMappedViewAccessor(const MemoryMappedViewAccessor&)
```

函数 `MemoryMappedViewAccessor`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const MemoryMappedViewAccessor&`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
MemoryMappedViewAccessor& operator=(const MemoryMappedViewAccessor&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `MemoryMappedViewAccessor`（方法）

```cpp
MemoryMappedViewAccessor(MemoryMappedViewAccessor&& other) noexcept : address(other.address) , length(other.length) , accessMode(other.accessMode)
```

提供 `MemoryMappedViewAccessor` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `operator`（方法）

```cpp
MemoryMappedViewAccessor& operator=(MemoryMappedViewAccessor&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Access`（方法）

```cpp
MemoryMappedFileAccess Access() const noexcept
```

提供 `Access` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pointer`（方法）

```cpp
void* Pointer() const noexcept
```

视图首地址（可直接交给别的 API，例如压缩库）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CanWrite`（方法）

```cpp
bool CanWrite() const noexcept
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Read`（方法）

```cpp
T Read(Int64 position) const
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Write`（方法）

```cpp
void Write(Int64 position, const T& value)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadByte`（方法）

```cpp
Byte ReadByte(Int64 position) const
```

执行 `ReadByte` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteByte`（方法）

```cpp
void WriteByte(Int64 position, Byte value)
```

执行 `WriteByte` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadArray`（方法）

```cpp
SizeType ReadArray(Int64 position, Collections::List<T>& destination, SizeType offset, SizeType count) const
```

批量读：返回实际读取的元素个数（越界时截断）

#### `WriteArray`（方法）

```cpp
SizeType WriteArray(Int64 position, const Collections::List<T>& source, SizeType offset, SizeType count)
```

执行 `WriteArray` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `position`：其类型与用途由方法签名决定。
- 参数 `source`：源对象或源数据。
- 参数 `offset`：相对起始位置的偏移量。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Flush`（方法）

```cpp
void Flush() noexcept
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream`（类型）

```cpp
class MemoryMappedViewStream final : public Stream {
```

类型 `MemoryMappedViewStream`：职责与用法见下列公开成员。

#### `MemoryMappedViewStream::MemoryMappedViewStream`（方法）

```cpp
MemoryMappedViewStream() noexcept : view() , position(0)
```

提供 `MemoryMappedViewStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::MemoryMappedViewStream`（方法）

```cpp
explicit MemoryMappedViewStream(MemoryMappedViewAccessor&& mappedView) noexcept : view(std::move(mappedView)) , position(0)
```

提供 `MemoryMappedViewStream` 相关的功能；具体语义见实现。

- 参数 `mappedView`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::MemoryMappedViewStream`（方法）

```cpp
MemoryMappedViewStream(const MemoryMappedViewStream&)
```

构造 `MemoryMappedViewStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const MemoryMappedViewStream&`。
#### `MemoryMappedViewStream::operator`（方法）

```cpp
MemoryMappedViewStream& operator=(const MemoryMappedViewStream&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `MemoryMappedViewStream::MemoryMappedViewStream`（方法）

```cpp
MemoryMappedViewStream(MemoryMappedViewStream&&) noexcept
```

构造 `MemoryMappedViewStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `MemoryMappedViewStream&&`。
#### `MemoryMappedViewStream::operator`（方法）

```cpp
MemoryMappedViewStream& operator=(MemoryMappedViewStream&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `MemoryMappedViewStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MemoryMappedViewStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MemoryMappedViewStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MemoryMappedViewStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 newPosition) override
```

设置 `SetPosition` 对应的值；校验与副作用见实现。

- 参数 `newPosition`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `MemoryMappedViewStream::Read`（方法）

```cpp
Int64 Read(void* destination, SizeType capacity) override
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::Seek`（方法）

```cpp
Int64 Seek(Int64 offset, int origin) override
```

提供 `Seek` 相关的功能；具体语义见实现。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `origin`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedViewStream::View`（方法）

```cpp
MemoryMappedViewAccessor& View() noexcept
```

底层视图（读写字节流之外还要按偏移随机访问时使用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile`（类型）

```cpp
class MemoryMappedFile {
```

类型 `MemoryMappedFile`：职责与用法见下列公开成员。

#### `MemoryMappedFile::MemoryMappedFile`（方法）

```cpp
MemoryMappedFile() noexcept : capacity(0) , accessMode(MemoryMappedFileAccess::ReadWrite) , file(INVALID_HANDLE_VALUE) , mapping(nullptr) : capacity(0) , accessMode(MemoryMappedFileAccess::ReadWrite) , fileDescriptor(-1)
```

提供 `MemoryMappedFile` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile::~MemoryMappedFile`（方法）

```cpp
~MemoryMappedFile()
```

提供 `~MemoryMappedFile` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile::MemoryMappedFile`（方法）

```cpp
MemoryMappedFile(const MemoryMappedFile&)
```

构造 `MemoryMappedFile`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const MemoryMappedFile&`。
#### `MemoryMappedFile::operator`（方法）

```cpp
MemoryMappedFile& operator=(const MemoryMappedFile&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `MemoryMappedFile::MemoryMappedFile`（方法）

```cpp
MemoryMappedFile(MemoryMappedFile&& other) noexcept : capacity(other.capacity) , accessMode(other.accessMode) , filePath(std::move(other.filePath)) , file(other.file) , mapping(other.mapping) , fileDescriptor(other.fileDescriptor)
```

提供 `MemoryMappedFile` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile::operator`（方法）

```cpp
MemoryMappedFile& operator=(MemoryMappedFile&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `MemoryMappedFile::Capacity`（方法）

```cpp
Int64 Capacity() const noexcept
```

返回 `Capacity` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `MemoryMappedFile::Access`（方法）

```cpp
MemoryMappedFileAccess Access() const noexcept
```

提供 `Access` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile::Path`（方法）

```cpp
const String& Path() const noexcept
```

提供 `Path` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断 `IsOpen` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `MemoryMappedFile::Dispose`（方法）

```cpp
void Dispose() noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile::CreateFromFile`（方法）

```cpp
static MemoryMappedFile CreateFromFile( const String& path, MemoryMappedFileAccess access = MemoryMappedFileAccess::ReadWrite)
```

映射已存在的文件；capacity 取文件当前长度

#### `MemoryMappedFile::CreateNew`（方法）

```cpp
static MemoryMappedFile CreateNew( const String& path, Int64 capacity, MemoryMappedFileAccess access = MemoryMappedFileAccess::ReadWrite)
```

新建（已存在则截断）并设置长度

#### `MemoryMappedFile::CreateOrOpen`（方法）

```cpp
static MemoryMappedFile CreateOrOpen( const String& path, Int64 capacity, MemoryMappedFileAccess access = MemoryMappedFileAccess::ReadWrite)
```

打开已有文件或新建；长度不足时扩展到 capacity

#### `MemoryMappedFile::CreateViewAccessor`（方法）

```cpp
MemoryMappedViewAccessor CreateViewAccessor(Int64 offset = 0, Int64 size = 0)
```

构造并返回 `CreateViewAccessor` 描述的新实例或结果。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `size`：大小（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MemoryMappedFile::CreateViewStream`（方法）

```cpp
MemoryMappedViewStream CreateViewStream(Int64 offset = 0, Int64 size = 0)
```

构造并返回 `CreateViewStream` 描述的新实例或结果。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `size`：大小（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/IO/Packaging/Package.h

#### `FileMode`（类型）

```cpp
enum class FileMode : UInt8 {
```

类型 `FileMode`：职责与用法见下列公开成员。

#### `Create`（枚举值）

```cpp
Create = 1
```

枚举值 `Create`。

#### `Open`（枚举值）

```cpp
Open = 2
```

枚举值 `Open`。

#### `OpenOrCreate`（枚举值）

```cpp
OpenOrCreate = 3
```

枚举值 `OpenOrCreate`。

#### `FileAccess`（类型）

```cpp
enum class FileAccess : UInt8 {
```

类型 `FileAccess`：职责与用法见下列公开成员。

#### `Read`（枚举值）

```cpp
Read = 1
```

枚举值 `Read`。

#### `Write`（枚举值）

```cpp
Write = 2
```

枚举值 `Write`。

#### `ReadWrite`（枚举值）

```cpp
ReadWrite = 3
```

枚举值 `ReadWrite`。

#### `TargetMode`（类型）

```cpp
enum class TargetMode : UInt8 {
```

类型 `TargetMode`：职责与用法见下列公开成员。

#### `Internal`（枚举值）

```cpp
Internal = 0
```

枚举值 `Internal`。

#### `External`（枚举值）

```cpp
External = 1
```

枚举值 `External`。

#### `CompressionOption`（类型）

```cpp
enum class CompressionOption : Int8 {
```

类型 `CompressionOption`：职责与用法见下列公开成员。

#### `NotCompressed`（枚举值）

```cpp
NotCompressed = -1
```

枚举值 `NotCompressed`。

#### `Normal`（枚举值）

```cpp
Normal = 0
```

枚举值 `Normal`。

#### `Maximum`（枚举值）

```cpp
Maximum = 1
```

枚举值 `Maximum`。

#### `Fast`（枚举值）

```cpp
Fast = 2
```

枚举值 `Fast`。

#### `SuperFast`（枚举值）

```cpp
SuperFast = 3
```

枚举值 `SuperFast`。

#### `PackageRelationship`（类型）

```cpp
class PackageRelationship {
```

类型 `PackageRelationship`：职责与用法见下列公开成员。

#### `PackageRelationship::PackageRelationship`（方法）

```cpp
PackageRelationship()
```

提供 `PackageRelationship` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackageRelationship::PackageRelationship`（方法）

```cpp
PackageRelationship(String id, String type, String targetUri, TargetMode mode) : relationshipId(std::move(id)) , relationshipType(std::move(type)) , target(std::move(targetUri)) , targetMode(mode)
```

提供 `PackageRelationship` 相关的功能；具体语义见实现。

- 参数 `id`：外部标识符，用于在堆或表中稳定定位元素。
- 参数 `type`：类型标识。
- 参数 `targetUri`：其类型与用途由方法签名决定。
- 参数 `mode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackageRelationship::Id`（方法）

```cpp
const String& Id() const noexcept
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackageRelationship::RelationshipType`（方法）

```cpp
const String& RelationshipType() const noexcept
```

提供 `RelationshipType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackageRelationship::TargetUri`（方法）

```cpp
const String& TargetUri() const noexcept
```

提供 `TargetUri` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackageRelationship::TargetModeValue`（方法）

```cpp
TargetMode TargetModeValue() const noexcept
```

提供 `TargetModeValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackageRelationship::SetId`（方法）

```cpp
void SetId(const String& value)
```

设置 `SetId` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart`（类型）

```cpp
class PackagePart {
```

类型 `PackagePart`：职责与用法见下列公开成员。

#### `PackagePart::PackagePart`（方法）

```cpp
PackagePart()
```

提供 `PackagePart` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::PackagePart`（方法）

```cpp
PackagePart(String partUri, String contentType) : uri(std::move(partUri)) , type(std::move(contentType))
```

提供 `PackagePart` 相关的功能；具体语义见实现。

- 参数 `partUri`：其类型与用途由方法签名决定。
- 参数 `contentType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::Uri`（方法）

```cpp
const String& Uri() const noexcept
```

部件 URI，始终以 '/' 开头（对应 PackagePart.Uri）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::ContentType`（方法）

```cpp
const String& ContentType() const noexcept
```

提供 `ContentType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::SetContentType`（方法）

```cpp
void SetContentType(const String& value)
```

设置 `SetContentType` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::GetBytes`（方法）

```cpp
const Collections::List<Byte>& GetBytes() const noexcept
```

获取 `GetBytes` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `PackagePart::GetBytes`（方法）

```cpp
Collections::List<Byte>& GetBytes() noexcept
```

获取 `GetBytes` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `PackagePart::SetBytes`（方法）

```cpp
void SetBytes(const Collections::List<Byte>& data)
```

设置 `SetBytes` 对应的值；校验与副作用见实现。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::SetText`（方法）

```cpp
void SetText(const String& text)
```

设置 `SetText` 对应的值；校验与副作用见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::GetText`（方法）

```cpp
String GetText() const
```

获取 `GetText` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `PackagePart::Compression`（方法）

```cpp
CompressionOption Compression() const noexcept
```

提供 `Compression` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::SetCompression`（方法）

```cpp
void SetCompression(CompressionOption value) noexcept
```

设置 `SetCompression` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::Relationships`（方法）

```cpp
Collections::List<PackageRelationship>& Relationships() noexcept
```

提供 `Relationships` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::Relationships`（方法）

```cpp
const Collections::List<PackageRelationship>& Relationships() const noexcept
```

提供 `Relationships` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackagePart::CreateRelationship`（方法）

```cpp
PackageRelationship CreateRelationship(const String& targetUri, TargetMode mode, const String& relationshipType)
```

函数 `CreateRelationship`：按参数完成对应操作。

- 参数 `targetUri`：输入参数 `targetUri`。
- 参数 `mode`：输入参数 `mode`。
- 参数 `relationshipType`：输入参数 `relationshipType`。
- 返回：操作结果。
#### `PackagePart::NextRelationshipId`（方法）

```cpp
static String NextRelationshipId()
```

提供 `NextRelationshipId` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackUriHelper`（类型）

```cpp
class PackUriHelper {
```

类型 `PackUriHelper`：职责与用法见下列公开成员。

#### `PackUriHelper::CreatePartUri`（方法）

```cpp
static String CreatePartUri(const String& relativeUri)
```

把相对路径规范成 part URI（补前导 '/'，反斜杠转正斜杠）

- 参数 `relativeUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackUriHelper::ExtensionOf`（方法）

```cpp
static String ExtensionOf(const String& partUri)
```

part URI 对应的内容类型 Default 键（扩展名，小写，不含点）

- 参数 `partUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackUriHelper::GetRelationshipsPartUri`（方法）

```cpp
static String GetRelationshipsPartUri(const String& partUri)
```

部件对应的关系部件 URI：/a/b.xml → /a/_rels/b.xml.rels

- 参数 `partUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package`（类型）

```cpp
class Package {
```

类型 `Package`：职责与用法见下列公开成员。

#### `Package::Package`（方法）

```cpp
Package()
```

提供 `Package` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::~Package`（方法）

```cpp
~Package()
```

提供 `~Package` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::Package`（方法）

```cpp
Package(const Package&)
```

构造 `Package`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Package&`。
#### `Package::operator`（方法）

```cpp
Package& operator=(const Package&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Package::TryOpen`（方法）

```cpp
static bool TryOpen(const String& path, FileMode mode, FileAccess access, Package& package)
```

函数 `TryOpen`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 参数 `mode`：输入参数 `mode`。
- 参数 `access`：输入参数 `access`。
- 参数 `package`：输入参数 `package`。
- 返回：操作结果。
#### `Package::Close`（方法）

```cpp
void Close() noexcept
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

判断 `IsOpen` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Package::FilePath`（方法）

```cpp
const String& FilePath() const noexcept
```

提供 `FilePath` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::PartCount`（方法）

```cpp
SizeType PartCount() const noexcept
```

注意：部件以堆对象持有（指针稳定），调用方拿到的 PackagePart* 在 后续 CreatePart 之后仍然有效

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::PartAt`（方法）

```cpp
PackagePart* PartAt(SizeType index) const
```

提供 `PartAt` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::Parts`（方法）

```cpp
Collections::List<PackagePart*>& Parts() noexcept
```

提供 `Parts` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::Parts`（方法）

```cpp
const Collections::List<PackagePart*>& Parts() const noexcept
```

提供 `Parts` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::GetPart`（方法）

```cpp
PackagePart* GetPart(const String& partUri)
```

获取 `GetPart` 对应的值；只读，不改变对象状态。

- 参数 `partUri`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Package::CreatePart`（方法）

```cpp
PackagePart* CreatePart(const String& partUri, const String& contentType, CompressionOption compression = CompressionOption::Normal)
```

函数 `CreatePart`：按参数完成对应操作。

- 参数 `partUri`：输入参数 `partUri`。
- 参数 `contentType`：输入参数 `contentType`。
- 参数 `compression`：输入参数 `compression`。
- 返回：操作结果。
#### `Package::CreatePart`（方法）

```cpp
PackagePart* CreatePart(const String& partUri, const String& contentType, const Collections::List<Byte>& content, CompressionOption compression = CompressionOption::Normal)
```

函数 `CreatePart`：按参数完成对应操作。

- 参数 `partUri`：输入参数 `partUri`。
- 参数 `contentType`：输入参数 `contentType`。
- 参数 `content`：输入参数 `content`。
- 参数 `compression`：输入参数 `compression`。
- 返回：操作结果。
#### `Package::DeletePart`（方法）

```cpp
bool DeletePart(const String& partUri)
```

移除 `DeletePart` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `partUri`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::Relationships`（方法）

```cpp
Collections::List<PackageRelationship>& Relationships() noexcept
```

提供 `Relationships` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::Relationships`（方法）

```cpp
const Collections::List<PackageRelationship>& Relationships() const noexcept
```

提供 `Relationships` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::CreateRelationship`（方法）

```cpp
PackageRelationship CreateRelationship(const String& targetUri, TargetMode mode, const String& relationshipType)
```

函数 `CreateRelationship`：按参数完成对应操作。

- 参数 `targetUri`：输入参数 `targetUri`。
- 参数 `mode`：输入参数 `mode`。
- 参数 `relationshipType`：输入参数 `relationshipType`。
- 返回：操作结果。
#### `Package::ContentTypes`（方法）

```cpp
Collections::Dictionary<String, String>& ContentTypes() noexcept
```

提供 `ContentTypes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::SetDefaultContentType`（方法）

```cpp
void SetDefaultContentType(const String& extension, const String& contentType)
```

设置 `SetDefaultContentType` 对应的值；校验与副作用见实现。

- 参数 `extension`：其类型与用途由方法签名决定。
- 参数 `contentType`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::Flush`（方法）

```cpp
bool Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::SaveToFile`（方法）

```cpp
bool SaveToFile(const String& path)
```

执行 `SaveToFile` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Package::ToBytes`（方法）

```cpp
Collections::List<Byte> ToBytes() const
```

打包成 ZIP 字节（便于测试或写入其它流）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadZipText`（方法）

```cpp
inline String ReadZipText(const Compression::ZipArchive& archive, const String& name, bool& found)
```

函数 `ReadZipText`：按参数完成对应操作。

- 参数 `archive`：输入参数 `archive`。
- 参数 `name`：输入参数 `name`。
- 参数 `found`：输入参数 `found`。
- 返回：操作结果。
#### `RelationshipAbsoluteTarget`（方法）

```cpp
inline String RelationshipAbsoluteTarget(const String& sourcePartUri, const String& target)
```

执行 `RelationshipAbsoluteTarget` 定义的操作；具体语义见实现。

- 参数 `sourcePartUri`：其类型与用途由方法签名决定。
- 参数 `target`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryOpen`（方法）

```cpp
inline bool Package::TryOpen(const String& path, FileMode mode, FileAccess fileAccess, Package& package)
```

函数 `TryOpen`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 参数 `mode`：输入参数 `mode`。
- 参数 `fileAccess`：输入参数 `fileAccess`。
- 参数 `package`：输入参数 `package`。
- 返回：操作结果。
#### `LoadFromZip`（方法）

```cpp
inline bool Package::LoadFromZip(const Collections::List<Byte>& data)
```

函数 `LoadFromZip`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 返回：操作结果。
#### `ToBytes`（方法）

```cpp
inline Collections::List<Byte> Package::ToBytes() const
```

函数 `ToBytes`：按参数完成对应操作。

- 返回：操作结果。
#### `Flush`（方法）

```cpp
inline bool Package::Flush()
```

函数 `Flush`：按参数完成对应操作。

- 返回：操作结果。
#### `SaveToFile`（方法）

```cpp
inline bool Package::SaveToFile(const String& path)
```

函数 `SaveToFile`：按参数完成对应操作。

- 参数 `path`：输入参数 `path`。
- 返回：操作结果。
## ASL/IO/Pipelines/Pipe.h

#### `SequencePosition`（类型）

```cpp
struct SequencePosition {
```

类型 `SequencePosition`：职责与用法见下列公开成员。

#### `SequencePosition::Value`（字段）

```cpp
SizeType Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `SequencePosition::SequencePosition`（方法）

```cpp
SequencePosition() noexcept : Value(0)
```

提供 `SequencePosition` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SequencePosition::SequencePosition`（方法）

```cpp
explicit SequencePosition(SizeType value) noexcept : Value(value)
```

提供 `SequencePosition` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlySequence`（类型）

```cpp
class ReadOnlySequence {
```

类型 `ReadOnlySequence`：职责与用法见下列公开成员。

#### `ReadOnlySequence::ReadOnlySequence`（方法）

```cpp
ReadOnlySequence() noexcept : data(nullptr) , length(0)
```

执行 `ReadOnlySequence` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlySequence::ReadOnlySequence`（方法）

```cpp
ReadOnlySequence(const Byte* pointer, SizeType size) noexcept : data(pointer) , length(size)
```

执行 `ReadOnlySequence` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `pointer`：其类型与用途由方法签名决定。
- 参数 `size`：大小（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlySequence::Data`（方法）

```cpp
const Byte* Data() const noexcept
```

提供 `Data` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlySequence::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ReadOnlySequence::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ReadOnlySequence::operator`（方法）

```cpp
Byte operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ReadOnlySequence::GetPosition`（方法）

```cpp
SequencePosition GetPosition(SizeType offset) const noexcept
```

获取 `GetPosition` 对应的值；只读，不改变对象状态。

- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ReadOnlySequence::Slice`（方法）

```cpp
ReadOnlySequence Slice(SizeType offset, SizeType count) const noexcept
```

提供 `Slice` 相关的功能；具体语义见实现。

- 参数 `offset`：相对起始位置的偏移量。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlySequence::ToArray`（方法）

```cpp
Collections::List<Byte> ToArray() const
```

提供 `ToArray` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ReadResult`（类型）

```cpp
struct ReadResult {
```

类型 `ReadResult`：职责与用法见下列公开成员。

#### `ReadResult::Buffer`（字段）

```cpp
ReadOnlySequence Buffer
```

保存 `Buffer` 的状态；类型与取值范围见声明。

#### `ReadResult::IsCanceled`（字段）

```cpp
bool IsCanceled
```

保存 `IsCanceled` 的状态；类型与取值范围见声明。

#### `ReadResult::IsCompleted`（字段）

```cpp
bool IsCompleted
```

保存 `IsCompleted` 的状态；类型与取值范围见声明。

#### `ReadResult::ReadResult`（方法）

```cpp
ReadResult() noexcept : IsCanceled(false) , IsCompleted(false)
```

执行 `ReadResult` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadResult::ReadResult`（方法）

```cpp
ReadResult(ReadOnlySequence buffer, bool canceled, bool completed) noexcept : Buffer(buffer) , IsCanceled(canceled) , IsCompleted(completed)
```

执行 `ReadResult` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `canceled`：其类型与用途由方法签名决定。
- 参数 `completed`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FlushResult`（类型）

```cpp
struct FlushResult {
```

类型 `FlushResult`：职责与用法见下列公开成员。

#### `FlushResult::IsCanceled`（字段）

```cpp
bool IsCanceled
```

保存 `IsCanceled` 的状态；类型与取值范围见声明。

#### `FlushResult::IsCompleted`（字段）

```cpp
bool IsCompleted
```

保存 `IsCompleted` 的状态；类型与取值范围见声明。

#### `FlushResult::FlushResult`（方法）

```cpp
FlushResult() noexcept : IsCanceled(false) , IsCompleted(false)
```

提供 `FlushResult` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FlushResult::FlushResult`（方法）

```cpp
FlushResult(bool canceled, bool completed) noexcept : IsCanceled(canceled) , IsCompleted(completed)
```

提供 `FlushResult` 相关的功能；具体语义见实现。

- 参数 `canceled`：其类型与用途由方法签名决定。
- 参数 `completed`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeOptions`（类型）

```cpp
class PipeOptions {
```

类型 `PipeOptions`：职责与用法见下列公开成员。

#### `PipeOptions::PipeOptions`（方法）

```cpp
PipeOptions() noexcept : PauseWriterThreshold(64 * 1024) , ResumeWriterThreshold(32 * 1024)
```

提供 `PipeOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeOptions::PipeOptions`（方法）

```cpp
PipeOptions(SizeType pauseThreshold, SizeType resumeThreshold) noexcept : PauseWriterThreshold(pauseThreshold) , ResumeWriterThreshold(resumeThreshold)
```

提供 `PipeOptions` 相关的功能；具体语义见实现。

- 参数 `pauseThreshold`：其类型与用途由方法签名决定。
- 参数 `resumeThreshold`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeState`（类型）

```cpp
struct PipeState {
```

管道状态：由 Pipe 唯一持有，读写两端只持指针

#### `PipeState::mutex`（字段）

```cpp
mutable std::mutex mutex
```

保存 `mutex` 的状态；类型与取值范围见声明。

#### `PipeState::dataAvailable`（字段）

```cpp
std::condition_variable dataAvailable
```

保存 `dataAvailable` 的状态；类型与取值范围见声明。

#### `PipeState::spaceAvailable`（字段）

```cpp
std::condition_variable spaceAvailable
```

保存 `spaceAvailable` 的状态；类型与取值范围见声明。

#### `PipeState::buffer`（字段）

```cpp
Collections::List<Byte> buffer
```

保存 `buffer` 的状态；类型与取值范围见声明。

#### `PipeState::consumedOffset`（字段）

```cpp
SizeType consumedOffset
```

保存 `consumedOffset` 的状态；类型与取值范围见声明。

#### `PipeState::options`（字段）

```cpp
PipeOptions options
```

保存 `options` 的状态；类型与取值范围见声明。

#### `PipeState::readerCompleted`（字段）

```cpp
bool readerCompleted
```

保存 `readerCompleted` 的状态；类型与取值范围见声明。

#### `PipeState::writerCompleted`（字段）

```cpp
bool writerCompleted
```

保存 `writerCompleted` 的状态；类型与取值范围见声明。

#### `PipeState::readCanceled`（字段）

```cpp
bool readCanceled
```

保存 `readCanceled` 的状态；类型与取值范围见声明。

#### `PipeState::flushCanceled`（字段）

```cpp
bool flushCanceled
```

保存 `flushCanceled` 的状态；类型与取值范围见声明。

#### `PipeState::pendingReads`（字段）

```cpp
Collections::List<Threading::TaskCompletionSource<ReadResult>> pendingReads
```

保存 `pendingReads` 的状态；类型与取值范围见声明。

#### `PipeState::PipeState`（方法）

```cpp
explicit PipeState(const PipeOptions& pipeOptions) : consumedOffset(0) , options(pipeOptions) , readerCompleted(false) , writerCompleted(false) , readCanceled(false) , flushCanceled(false)
```

提供 `PipeState` 相关的功能；具体语义见实现。

- 参数 `pipeOptions`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeState::Available`（方法）

```cpp
SizeType Available() const noexcept
```

提供 `Available` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeState::AvailableSequence`（方法）

```cpp
ReadOnlySequence AvailableSequence() const noexcept
```

当前可读的一段连续内存（只读）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeState::CompletePendingReadsLocked`（方法）

```cpp
void CompletePendingReadsLocked(bool canceled, Collections::List<Delegate<void()>>& deferred)
```

把所有挂起的读端唤醒；真正的完成动作推到锁外执行，避免重入死锁

#### `PipeState::Compact`（方法）

```cpp
void Compact()
```

提供 `Compact` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RunDeferred`（方法）

```cpp
inline void RunDeferred(Collections::List<Delegate<void()>>& deferred) noexcept
```

统一在锁外执行延迟完成的动作

#### `PipeReader`（类型）

```cpp
class PipeReader {
```

类型 `PipeReader`：职责与用法见下列公开成员。

#### `PipeReader::ReadAsync`（方法）

```cpp
Threading::Task<ReadResult> ReadAsync( Threading::CancellationToken token = Threading::CancellationToken())
```

读取：有数据立即完成；无数据则挂起，直到写端写入、完成或取消

#### `PipeReader::Read`（方法）

```cpp
ReadResult Read()
```

同步读取，等价于 ReadAsync(...).Result()（不推荐在高并发路径使用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReader::AdvanceTo`（方法）

```cpp
void AdvanceTo(SequencePosition consumed)
```

告诉 Pipe 已消费的字节数（相对当前缓冲起点）

- 参数 `consumed`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReader::AdvanceTo`（方法）

```cpp
void AdvanceTo(SequencePosition consumed, SequencePosition /*examined*/)
```

函数 `AdvanceTo`：按参数完成对应操作。

- 参数 `consumed`：输入参数 `consumed`。
- 参数 `arg2`：输入参数 `SequencePosition examined`。
- 返回：操作结果。
#### `PipeReader::CancelPendingRead`（方法）

```cpp
void CancelPendingRead()
```

取消挂起的读取（挂起中的读端与下一次 ReadAsync 都看到 IsCanceled = true）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReader::Complete`（方法）

```cpp
void Complete()
```

读端完成：写端后续 FlushAsync 会看到 IsCompleted

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReader::AsStream`（方法）

```cpp
PipeReadStream AsStream()
```

适配成 Stream（只读）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriter`（类型）

```cpp
class PipeWriter {
```

类型 `PipeWriter`：职责与用法见下列公开成员。

#### `PipeWriter::Write`（方法）

```cpp
void Write(const Byte* data, SizeType length)
```

追加数据到缓冲（不唤醒读端，FlushAsync 才唤醒）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriter::Write`（方法）

```cpp
void Write(const Collections::List<Byte>& data)
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriter::FlushAsync`（方法）

```cpp
Threading::Task<FlushResult> FlushAsync( Threading::CancellationToken token = Threading::CancellationToken())
```

刷新：数据对读端可见；缓冲超过 PauseWriterThreshold 时阻塞到降下来

#### `PipeWriter::Flush`（方法）

```cpp
FlushResult Flush()
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriter::CancelPendingFlush`（方法）

```cpp
void CancelPendingFlush()
```

提供 `CancelPendingFlush` 相关的功能；具体语义见实现。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeWriter::Complete`（方法）

```cpp
void Complete()
```

写端完成：读端读空后收到 IsCompleted

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeWriter::AsStream`（方法）

```cpp
PipeWriteStream AsStream()
```

适配成 Stream（只写）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Pipe`（类型）

```cpp
class Pipe {
```

类型 `Pipe`：职责与用法见下列公开成员。

#### `Pipe::Pipe`（方法）

```cpp
explicit Pipe(const PipeOptions& options = PipeOptions()) : state(Memory::MakeUnique<Implementation::PipeState>(options)) , reader(state.Get()) , writer(state.Get())
```

提供 `Pipe` 相关的功能；具体语义见实现。

- 参数 `options`：可选项；默认值表示采用实现推荐的默认行为。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pipe::Pipe`（方法）

```cpp
Pipe(const Pipe&)
```

构造 `Pipe`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Pipe&`。
#### `Pipe::operator`（方法）

```cpp
Pipe& operator=(const Pipe&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Pipe::Pipe`（方法）

```cpp
Pipe(Pipe&&) noexcept
```

构造 `Pipe`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Pipe&&`。
#### `Pipe::operator`（方法）

```cpp
Pipe& operator=(Pipe&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Pipe::Reader`（方法）

```cpp
PipeReader& Reader() noexcept
```

提供 `Reader` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pipe::Writer`（方法）

```cpp
PipeWriter& Writer() noexcept
```

提供 `Writer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pipe::Reset`（方法）

```cpp
void Reset()
```

重置缓冲（两端都完成后调用）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Pipe::BufferedBytes`（方法）

```cpp
SizeType BufferedBytes() const
```

提供 `BufferedBytes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReadStream`（类型）

```cpp
class PipeReadStream final : public Stream {
```

类型 `PipeReadStream`：职责与用法见下列公开成员。

#### `PipeReadStream::PipeReadStream`（方法）

```cpp
explicit PipeReadStream(Implementation::PipeState* pipeState) noexcept : state(pipeState)
```

提供 `PipeReadStream` 相关的功能；具体语义见实现。

- 参数 `pipeState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReadStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeReadStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeReadStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeReadStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReadStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

函数 `SetPosition`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 position`。
- 返回：操作结果。
#### `PipeReadStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `PipeReadStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReadStream::Write`（方法）

```cpp
Int64 Write(const void* /*buffer*/, SizeType /*length*/) override
```

函数 `Write`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const void* buffer`。
- 参数 `arg2`：输入参数 `SizeType length`。
- 返回：操作结果。
#### `PipeReadStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeReadStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

函数 `Seek`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 offset`。
- 参数 `arg2`：输入参数 `int origin`。
- 返回：操作结果。
#### `PipeWriteStream`（类型）

```cpp
class PipeWriteStream final : public Stream {
```

类型 `PipeWriteStream`：职责与用法见下列公开成员。

#### `PipeWriteStream::PipeWriteStream`（方法）

```cpp
explicit PipeWriteStream(Implementation::PipeState* pipeState) noexcept : state(pipeState)
```

提供 `PipeWriteStream` 相关的功能；具体语义见实现。

- 参数 `pipeState`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriteStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeWriteStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeWriteStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeWriteStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriteStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

函数 `SetPosition`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 position`。
- 返回：操作结果。
#### `PipeWriteStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `PipeWriteStream::Read`（方法）

```cpp
Int64 Read(void* /*buffer*/, SizeType /*capacity*/) override
```

函数 `Read`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `void* buffer`。
- 参数 `arg2`：输入参数 `SizeType capacity`。
- 返回：操作结果。
#### `PipeWriteStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriteStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeWriteStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

函数 `Seek`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 offset`。
- 参数 `arg2`：输入参数 `int origin`。
- 返回：操作结果。
#### `Reset`（方法）

```cpp
inline void Pipe::Reset()
```

函数 `Reset`：按参数完成对应操作。

- 返回：操作结果。
#### `AsStream`（方法）

```cpp
inline PipeReadStream PipeReader::AsStream()
```

函数 `AsStream`：按参数完成对应操作。

- 返回：操作结果。
#### `AsStream`（方法）

```cpp
inline PipeWriteStream PipeWriter::AsStream()
```

函数 `AsStream`：按参数完成对应操作。

- 返回：操作结果。
## ASL/IO/Pipes/PipeStream.h

#### `PipeDirection`（类型）

```cpp
enum class PipeDirection : UInt8 {
```

类型 `PipeDirection`：职责与用法见下列公开成员。

#### `In`（枚举值）

```cpp
In = 1
```

枚举值 `In`。

#### `Out`（枚举值）

```cpp
Out = 2
```

枚举值 `Out`。

#### `InOut`（枚举值）

```cpp
InOut = 3
```

枚举值 `InOut`。

#### `PipeTransmissionMode`（类型）

```cpp
enum class PipeTransmissionMode : UInt8 {
```

类型 `PipeTransmissionMode`：职责与用法见下列公开成员。

#### `Byte`（枚举值）

```cpp
Byte = 0
```

枚举值 `Byte`。

#### `Message`（枚举值）

```cpp
Message = 1
```

枚举值 `Message`。

#### `PipeOptions`（类型）

```cpp
enum class PipeOptions : Int32 {
```

类型 `PipeOptions`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Asynchronous`（枚举值）

```cpp
Asynchronous = 1
```

枚举值 `Asynchronous`。

#### `WriteThrough`（枚举值）

```cpp
WriteThrough = 2
```

枚举值 `WriteThrough`。

#### `PipeDirectionExtensions`（类型）

```cpp
class PipeDirectionExtensions {
```

类型 `PipeDirectionExtensions`：职责与用法见下列公开成员。

#### `PipeDirectionExtensions::CanRead`（方法）

```cpp
static inline bool CanRead(PipeDirection direction) noexcept
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 参数 `direction`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeDirectionExtensions::CanWrite`（方法）

```cpp
static inline bool CanWrite(PipeDirection direction) noexcept
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 参数 `direction`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeStream`（类型）

```cpp
class PipeStream : public Stream {
```

类型 `PipeStream`：职责与用法见下列公开成员。

#### `PipeStream::PipeStream`（方法）

```cpp
explicit PipeStream(PipeDirection direction) noexcept : nativeHandle(0) , pipeDirection(direction) , connected(false)
```

提供 `PipeStream` 相关的功能；具体语义见实现。

- 参数 `direction`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::~PipeStream`（方法）

```cpp
~PipeStream() override
```

提供 `~PipeStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::PipeStream`（方法）

```cpp
PipeStream(const PipeStream&)
```

构造 `PipeStream`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const PipeStream&`。
#### `PipeStream::operator`（方法）

```cpp
PipeStream& operator=(const PipeStream&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `PipeStream::Direction`（方法）

```cpp
PipeDirection Direction() const noexcept
```

提供 `Direction` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::IsConnected`（方法）

```cpp
bool IsConnected() const noexcept
```

判断 `IsConnected` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeStream::NativeHandle`（方法）

```cpp
IntPtr NativeHandle() const noexcept
```

提供 `NativeHandle` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::WaitForPipeDrain`（方法）

```cpp
void WaitForPipeDrain()
```

阻塞直到对端把缓冲区读空（Windows 语义；POSIX 上等同于 Flush）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::CloseHandle`（方法）

```cpp
void CloseHandle() noexcept
```

执行 `CloseHandle` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::CanRead`（方法）

```cpp
bool CanRead() const noexcept override
```

判断当前对象能否执行 `CanRead` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeStream::CanWrite`（方法）

```cpp
bool CanWrite() const noexcept override
```

判断当前对象能否执行 `CanWrite` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeStream::CanSeek`（方法）

```cpp
bool CanSeek() const noexcept override
```

判断当前对象能否执行 `CanSeek` 描述的操作。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PipeStream::Position`（方法）

```cpp
Int64 Position() const override
```

提供 `Position` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::SetPosition`（方法）

```cpp
bool SetPosition(Int64 /*position*/) override
```

函数 `SetPosition`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 position`。
- 返回：操作结果。
#### `PipeStream::Length`（方法）

```cpp
Int64 Length() const override
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `PipeStream::Read`（方法）

```cpp
Int64 Read(void* buffer, SizeType capacity) override
```

执行 `Read` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `capacity`：容量上限。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::Write`（方法）

```cpp
Int64 Write(const void* buffer, SizeType length) override
```

执行 `Write` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::Flush`（方法）

```cpp
bool Flush() override
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PipeStream::Seek`（方法）

```cpp
Int64 Seek(Int64 /*offset*/, int /*origin*/) override
```

函数 `Seek`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Int64 offset`。
- 参数 `arg2`：输入参数 `int origin`。
- 返回：操作结果。
#### `PipeStream::ReadBlock`（方法）

```cpp
Int64 ReadBlock(void* buffer, SizeType length)
```

读满 length 字节或对端关闭；返回实际读取数

- 参数 `buffer`：目标缓冲区。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousPipeServerStream`（类型）

```cpp
class AnonymousPipeServerStream final : public PipeStream {
```

类型 `AnonymousPipeServerStream`：职责与用法见下列公开成员。

#### `AnonymousPipeServerStream::AnonymousPipeServerStream`（方法）

```cpp
explicit AnonymousPipeServerStream(PipeDirection direction, SizeType bufferSize = 4096) : PipeStream(direction) , clientHandle(0) , clientHandleOwned(false)
```

direction 表示"服务端的方向"：Out = 服务端写、客户端读

#### `AnonymousPipeServerStream::~AnonymousPipeServerStream`（方法）

```cpp
~AnonymousPipeServerStream() override
```

提供 `~AnonymousPipeServerStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousPipeServerStream::GetClientHandleAsString`（方法）

```cpp
String GetClientHandleAsString() const
```

客户端句柄的字符串形式（可传给子进程）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousPipeServerStream::DisposeLocalCopyOfClientHandle`（方法）

```cpp
void DisposeLocalCopyOfClientHandle() noexcept
```

关闭服务端持有的客户端句柄副本；关掉之后管道只由客户端持有

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AnonymousPipeClientStream`（类型）

```cpp
class AnonymousPipeClientStream final : public PipeStream {
```

类型 `AnonymousPipeClientStream`：职责与用法见下列公开成员。

#### `AnonymousPipeClientStream::AnonymousPipeClientStream`（方法）

```cpp
AnonymousPipeClientStream(PipeDirection direction, const String& handleString) : PipeStream(direction)
```

提供 `AnonymousPipeClientStream` 相关的功能；具体语义见实现。

- 参数 `direction`：其类型与用途由方法签名决定。
- 参数 `handleString`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeServerStream`（类型）

```cpp
class NamedPipeServerStream final : public PipeStream {
```

类型 `NamedPipeServerStream`：职责与用法见下列公开成员。

#### `NamedPipeServerStream::NamedPipeServerStream`（方法）

```cpp
NamedPipeServerStream(const String& name, PipeDirection direction, Int32 maxInstances = 1, PipeTransmissionMode mode = PipeTransmissionMode::Byte, PipeOptions options = PipeOptions::None, SizeType inBufferSize = 4096, SizeType outBufferSize = 4096) : PipeStream(direction) , pipeName(name) , trans...
```

maxInstances = -1 表示系统上限（255）

#### `NamedPipeServerStream::~NamedPipeServerStream`（方法）

```cpp
~NamedPipeServerStream() override
```

提供 `~NamedPipeServerStream` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeServerStream::PipeName`（方法）

```cpp
const String& PipeName() const noexcept
```

提供 `PipeName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeServerStream::TransmissionMode`（方法）

```cpp
PipeTransmissionMode TransmissionMode() const noexcept
```

提供 `TransmissionMode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeServerStream::WaitForConnection`（方法）

```cpp
void WaitForConnection()
```

阻塞等待客户端连接

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeServerStream::WaitForConnection`（方法）

```cpp
bool WaitForConnection(Time::TimeSpan timeout)
```

带超时的等待；超时返回 false

- 参数 `timeout`：超时时长（毫秒）；超时后的返回口径见方法说明。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeServerStream::Disconnect`（方法）

```cpp
void Disconnect()
```

提供 `Disconnect` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeClientStream`（类型）

```cpp
class NamedPipeClientStream final : public PipeStream {
```

类型 `NamedPipeClientStream`：职责与用法见下列公开成员。

#### `NamedPipeClientStream::NamedPipeClientStream`（方法）

```cpp
NamedPipeClientStream(const String& serverName, const String& name, PipeDirection direction) : PipeStream(direction) , serverName(serverName.IsEmpty() ? String(".") : serverName) , pipeName(name)
```

serverName 为空或 "." 表示本机

#### `NamedPipeClientStream::NamedPipeClientStream`（方法）

```cpp
NamedPipeClientStream(const String& name, PipeDirection direction) : NamedPipeClientStream(String("."), name, direction)
```

提供 `NamedPipeClientStream` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 参数 `direction`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeClientStream::Connect`（方法）

```cpp
void Connect(Int64 timeoutMilliseconds = -1)
```

连接服务端；timeoutMilliseconds < 0 表示无限等待

- 参数 `timeoutMilliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## Extension/IO/Glob.h

#### `LowerAscii`（方法）

```cpp
inline char LowerAscii(char value) noexcept
```

把 ASCII 大写字母转成小写。

- 参数 `value`：输入字符。
- 返回：归一化后的字符。
#### `Normalize`（方法）

```cpp
inline char Normalize(char value, bool ignoreCase) noexcept
```

按大小写设置归一化字符。

- 参数 `value`：输入字符。
- 参数 `ignoreCase`：是否忽略大小写。
- 返回：归一化后的字符。
#### `IsSeparator`（方法）

```cpp
inline bool IsSeparator(char value) noexcept
```

判断是否为路径分隔符。

- 参数 `value`：输入字符。
- 返回：是 / 或 \ 时返回 true。
#### `MatchCharacterClass`（方法）

```cpp
inline bool MatchCharacterClass(const char* pattern, SizeType length, SizeType& index, char value, bool ignoreCase) noexcept
```

解析并匹配一个 [...] 字符类；成功时把 index 推进到 ']' 之后。

- 参数 `pattern`：模式串指针。
- 参数 `length`：模式串长度。
- 参数 `index`：进入时指向 '['；成功返回时指向 ']' 之后。
- 参数 `value`：待匹配字符。
- 参数 `ignoreCase`：是否忽略大小写。
- 返回：字符类匹配时返回 true；未闭合时返回 false 且不推进 index。
#### `GlobSolver`（类型）

```cpp
class GlobSolver final {
```

带记忆化的通配符匹配求解器。

#### `GlobSolver::GlobSolver`（方法）

```cpp
GlobSolver(const char* pattern, SizeType patternLength, const char* text, SizeType textLength, bool ignoreCase) : pattern_(pattern) , patternLength_(patternLength) , text_(text) , textLength_(textLength) , ignoreCase_(ignoreCase) , memo_(static_cast<size_t>((patternLength + 1) * (textLength + 1))...
```

构造求解器。

- 参数 `pattern`：模式串指针。
- 参数 `patternLength`：模式串长度。
- 参数 `text`：文本指针。
- 参数 `textLength`：文本长度。
- 参数 `ignoreCase`：是否忽略大小写。
#### `GlobSolver::Run`（方法）

```cpp
bool Run()
```

执行匹配。

- 返回：整串匹配时返回 true。
#### `MatchPattern`（方法）

```cpp
inline bool MatchPattern(const char* pattern, SizeType patternLength, const char* text, SizeType textLength, bool ignoreCase)
```

用指定模式匹配整段文本。

- 参数 `pattern`：模式串指针。
- 参数 `patternLength`：模式串长度。
- 参数 `text`：文本指针。
- 参数 `textLength`：文本长度。
- 参数 `ignoreCase`：是否忽略大小写。
- 返回：整串匹配时返回 true。
#### `GlobPattern`（类型）

```cpp
class GlobPattern final {
```

可复用的路径通配符模式。

#### `GlobPattern::GlobPattern`（方法）

```cpp
explicit GlobPattern(String pattern, bool ignoreCase = false) : pattern_(std::move(pattern)) , ignoreCase_(ignoreCase)
```

用模式串构造。

- 参数 `pattern`：通配符模式。
- 参数 `ignoreCase`：是否忽略 ASCII 大小写。
#### `GlobPattern::IsMatch`（方法）

```cpp
bool IsMatch(const String& text) const
```

判断文本是否整体匹配该模式。

- 参数 `text`：待匹配文本。
- 返回：匹配时返回 true。
#### `GlobPattern::Pattern`（方法）

```cpp
const String& Pattern() const noexcept
```

读取原始模式串。

- 返回：模式串常量引用。
#### `GlobPattern::Match`（方法）

```cpp
static bool Match(const String& pattern, const String& text, bool ignoreCase = false)
```

一次性匹配（无需构造对象）。

- 参数 `pattern`：通配符模式。
- 参数 `text`：待匹配文本。
- 参数 `ignoreCase`：是否忽略 ASCII 大小写。
- 返回：匹配时返回 true。