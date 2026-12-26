# ASL API 参考 · Imaging

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 30 |
| 类型 / 别名 | 74 |
| 方法 / 函数 | 316 |
| 字段 | 189 |
| 枚举值 | 48 |
| 符号总数 | 627 |
| 已文档化 | 627 |

## 头文件

- `ASL/Imaging/Analysis.h`
- `ASL/Imaging/ColorMixLite.h`
- `ASL/Imaging/Descriptors.h`
- `ASL/Imaging/Exif.h`
- `ASL/Imaging/Farbfeld.h`
- `ASL/Imaging/Features.h`
- `ASL/Imaging/Geometry.h`
- `ASL/Imaging/Hdr.h`
- `ASL/Imaging/HslApprox.h`
- `ASL/Imaging/Ico.h`
- `ASL/Imaging/Iff.h`
- `ASL/Imaging/ImageBuffer.h`
- `ASL/Imaging/Imaging.h`
- `ASL/Imaging/IsoSurface.h`
- `ASL/Imaging/Morphology.h`
- `ASL/Imaging/Netpbm.h`
- `ASL/Imaging/Pam.h`
- `ASL/Imaging/Pcx.h`
- `ASL/Imaging/Pfm.h`
- `ASL/Imaging/PixelRowPerfKernels.h`
- `ASL/Imaging/PngCodec.h`
- `ASL/Imaging/Processing.h`
- `ASL/Imaging/Qoi.h`
- `ASL/Imaging/RgbHexFormat.h`
- `ASL/Imaging/RgbHexParse.h`
- `ASL/Imaging/Segmentation.h`
- `ASL/Imaging/Sgi.h`
- `ASL/Imaging/Watershed.h`
- `ASL/Imaging/Xmp.h`
- `ASL/Imaging/Xwd.h`

## ASL/Imaging/Analysis.h

#### `ComponentStats`（类型）

```cpp
struct ComponentStats final {
```

单个连通区域的统计信息。

#### `ComponentStats::Label`（字段）

```cpp
SizeType Label
```

标签（1 起，与 `Labels` 中的值一致）。

#### `ComponentStats::Area`（字段）

```cpp
SizeType Area
```

像素个数。

#### `ComponentStats::Left`（字段）

```cpp
SizeType Left
```

包围盒左边界（含）。

#### `ComponentStats::Top`（字段）

```cpp
SizeType Top
```

包围盒上边界（含）。

#### `ComponentStats::Right`（字段）

```cpp
SizeType Right
```

包围盒右边界（含）。

#### `ComponentStats::Bottom`（字段）

```cpp
SizeType Bottom
```

包围盒下边界（含）。

#### `ComponentStats::CentroidX`（字段）

```cpp
Float64 CentroidX = 0.0
```

质心横坐标（像素中心为整数坐标）。

#### `ComponentStats::CentroidY`（字段）

```cpp
Float64 CentroidY = 0.0
```

质心纵坐标。

#### `ComponentStats::Width`（方法）

```cpp
SizeType Width() const noexcept
```

包围盒宽（像素个数）。

- 返回：Right - Left + 1。
#### `ComponentStats::Height`（方法）

```cpp
SizeType Height() const noexcept
```

包围盒高（像素个数）。

- 返回：Bottom - Top + 1。
#### `ComponentResult`（类型）

```cpp
struct ComponentResult final {
```

连通域标记结果。

#### `ComponentResult::Labels`（字段）

```cpp
Image<UInt32> Labels
```

标签图：0 为背景，1..N 对应 `Components[N-1]`。

#### `ComponentResult::Components`（字段）

```cpp
Collections::List<ComponentStats> Components
```

按扫描顺序排列的组件统计。

#### `ComponentResult::Count`（方法）

```cpp
SizeType Count() const noexcept
```

组件个数。

- 返回：Components 的长度。
#### `ConnectedComponents`（方法）

```cpp
inline ComponentResult ConnectedComponents(const GrayImage& binary, bool eightConnectivity = true)
```

连通域标记（输入按「非零即前景」处理）。

- 参数 `binary`：二值图（任意非零值都算前景）。
- 参数 `eightConnectivity`：true 用 8 邻接，false 用 4 邻接。
- 返回：标签图与组件统计；空输入返回空结果。
#### `BoundingBox`（类型）

```cpp
struct BoundingBox final {
```

包围盒（右/下边界为闭区间）。

#### `BoundingBox::Left`（字段）

```cpp
SizeType Left
```

左边界（含）。

#### `BoundingBox::Top`（字段）

```cpp
SizeType Top
```

上边界（含）。

#### `BoundingBox::Right`（字段）

```cpp
SizeType Right
```

右边界（含）。

#### `BoundingBox::Bottom`（字段）

```cpp
SizeType Bottom
```

下边界（含）。

#### `BoundingBox::Valid`（字段）

```cpp
bool Valid = false
```

是否存在非零像素。

#### `NonZeroBounds`（方法）

```cpp
inline BoundingBox NonZeroBounds(const GrayImage& source)
```

求所有非零像素的包围盒。

- 参数 `source`：源图。
- 返回：包围盒；没有非零像素时 `Valid` 为 false。
#### `CountNonZero`（方法）

```cpp
inline SizeType CountNonZero(const GrayImage& source)
```

非零像素个数。

- 参数 `source`：源图。
- 返回：非零像素数。
#### `Moments`（类型）

```cpp
struct Moments final {
```

图像矩（空间矩 + 中心矩）。

#### `Moments::M00`（字段）

```cpp
Float64 M00 = 0.0
```

零阶矩（权重和）。

#### `Moments::M10`（字段）

```cpp
Float64 M10 = 0.0
```

一阶矩 x。

#### `Moments::M01`（字段）

```cpp
Float64 M01 = 0.0
```

一阶矩 y。

#### `Moments::Mu20`（字段）

```cpp
Float64 Mu20 = 0.0
```

二阶中心矩 xx。

#### `Moments::Mu02`（字段）

```cpp
Float64 Mu02 = 0.0
```

二阶中心矩 yy。

#### `Moments::Mu11`（字段）

```cpp
Float64 Mu11 = 0.0
```

二阶中心矩 xy。

#### `Moments::CentroidX`（字段）

```cpp
Float64 CentroidX = 0.0
```

质心 x。

#### `Moments::CentroidY`（字段）

```cpp
Float64 CentroidY = 0.0
```

质心 y。

#### `ComputeMoments`（方法）

```cpp
inline Moments ComputeMoments(const GrayImage& source, bool binary = true)
```

计算图像矩。

- 参数 `source`：源图。
- 参数 `binary`：true 时每个非零像素权重为 1，false 时用 v/255 加权。
- 返回：矩；空图或权重和为 0 时各字段为 0。
#### `HuMoments`（方法）

```cpp
inline Collections::List<Float64> HuMoments(const GrayImage& source)
```

Hu 的 7 个不变矩（对平移、旋转、缩放不敏感）。

- 参数 `source`：源图。
- 返回：长度 7 的列表；空图或零阶矩为 0 时返回全 0。
#### `MeanStdDev`（方法）

```cpp
inline bool MeanStdDev(const GrayImage& source, Float64& mean, Float64& standardDeviation)
```

均值与标准差（总体标准差，除以 N）。

- 参数 `source`：源图。
- 参数 `mean`：均值输出。
- 参数 `standardDeviation`：标准差输出。
- 返回：源图非空时 true。
#### `TemplateMatch`（方法）

```cpp
inline bool TemplateMatch(const GrayImage& image, const GrayImage& pattern, SizeType& bestX, SizeType& bestY, Float64& bestScore)
```

归一化互相关（NCC）模板匹配。

- 参数 `image`：被搜索的图像。
- 参数 `pattern`：模板，尺寸不得大于图像。
- 参数 `bestX`：最佳位置左上角横坐标。
- 参数 `bestY`：最佳位置左上角纵坐标。
- 参数 `bestScore`：最佳得分（-1..1，1 表示完全一致）。
- 返回：找到可用位置时 true；尺寸非法或模板方差为 0 时 false。
## ASL/Imaging/ColorMixLite.h

#### `ColorMixLite`（类型）

```cpp
class ColorMixLite final {
```

RGB 颜色混合。

#### `ColorMixLite::ColorMixLite`（方法）

```cpp
ColorMixLite()
```

静态类，禁止实例化。

#### `ColorMixLite::Channel`（方法）

```cpp
static UInt8 Channel(UInt8 left, UInt8 right, UInt32 weight) noexcept
```

按权重混合单通道（weight 为 0 到 256，近似线性插值）。

- 参数 `left`：左侧通道。
- 参数 `right`：右侧通道。
- 参数 `weight`：右侧权重，0 到 256。
- 返回：混合结果。
#### `ColorMixLite::Packed`（方法）

```cpp
static UInt32 Packed(UInt32 a, UInt32 b, UInt32 weight) noexcept
```

混合两个 0xRRGGBB 打包颜色。

- 参数 `a`：左侧颜色。
- 参数 `b`：右侧颜色。
- 参数 `weight`：右侧权重，0 到 256。
- 返回：混合后的打包颜色。
#### `ColorMixLite::Scale`（方法）

```cpp
static UInt32 Scale(UInt32 rgb, UInt32 factor) noexcept
```

按比例缩放打包颜色（factor 为 0 到 256）。

- 参数 `rgb`：打包颜色。
- 参数 `factor`：缩放系数。
- 返回：缩放后的颜色。
#### `ColorMixLite::Invert`（方法）

```cpp
static UInt32 Invert(UInt32 rgb) noexcept
```

按位反转 24 位 RGB 颜色。

- 参数 `rgb`：打包颜色。
- 返回：反色。
## ASL/Imaging/Descriptors.h

#### `BriefDescriptor`（类型）

```cpp
struct BriefDescriptor final {
```

256 位二进制描述子。

#### `BriefDescriptor::BitCount`（字段）

```cpp
static constexpr SizeType BitCount = 256
```

描述子位数。

#### `BriefDescriptor::WordCount`（字段）

```cpp
static constexpr SizeType WordCount = 4
```

64 位字个数。

#### `BriefDescriptor::Words`（字段）

```cpp
UInt64 Words[WordCount] = { 0u, 0u, 0u, 0u }
```

位数据（低位在前）。

#### `BriefDescriptor::GetBit`（方法）

```cpp
bool GetBit(SizeType index) const noexcept
```

读取一位。

- 参数 `index`：位下标，取值 0..255。
- 返回：该位的值。
#### `BriefDescriptor::SetBit`（方法）

```cpp
void SetBit(SizeType index, bool value) noexcept
```

设置一位。

- 参数 `index`：位下标，取值 0..255。
- 参数 `value`：位值。
#### `BriefDescriptor::HammingDistance`（方法）

```cpp
UInt32 HammingDistance(const BriefDescriptor& other) const noexcept
```

汉明距离。

- 参数 `other`：另一个描述子。
- 返回：不同位的个数。
#### `DescriptorMatch`（类型）

```cpp
struct DescriptorMatch final {
```

一条描述子匹配。

#### `DescriptorMatch::QueryIndex`（字段）

```cpp
SizeType QueryIndex
```

查询集合中的下标。

#### `DescriptorMatch::TrainIndex`（字段）

```cpp
SizeType TrainIndex
```

训练集合中的下标。

#### `DescriptorMatch::Distance`（字段）

```cpp
UInt32 Distance
```

汉明距离。

#### `DescriptorMatch::Ratio`（字段）

```cpp
Float64 Ratio = 1.0
```

最近 / 次近距离之比。

#### `Descriptors`（类型）

```cpp
class Descriptors final {
```

ORB / BRIEF 描述子与匹配。

#### `Descriptors::Descriptors`（方法）

```cpp
Descriptors()
```

禁用实例化，全部是静态函数。

#### `Descriptors::ComputeAngle`（方法）

```cpp
static Float64 ComputeAngle(const GrayImage& source, SizeType x, SizeType y, SizeType radius = 15)
```

灰度质心法计算关键点主方向。

- 参数 `source`：灰度图。
- 参数 `x`：关键点列下标。
- 参数 `y`：关键点行下标。
- 参数 `radius`：矩窗口半径。
- 返回：弧度方向；图像为空或全黑窗口返回 0。
#### `Descriptors::ComputeBrief`（方法）

```cpp
static BriefDescriptor ComputeBrief(const GrayImage& source, SizeType x, SizeType y, Float64 angle = 0.0)
```

在指定角度下计算 256 位 BRIEF 描述子。

- 参数 `source`：灰度图。
- 参数 `x`：关键点列下标。
- 参数 `y`：关键点行下标。
- 参数 `angle`：主方向（弧度）。
- 返回：描述子；图像为空时全零。
#### `Descriptors::ComputeOrb`（方法）

```cpp
static BriefDescriptor ComputeOrb(const GrayImage& source, SizeType x, SizeType y)
```

旋转不变 ORB 描述子（自动求主方向）。

- 参数 `source`：灰度图。
- 参数 `x`：关键点列下标。
- 参数 `y`：关键点行下标。
- 返回：描述子。
#### `Descriptors::DescribeOrb`（方法）

```cpp
static Collections::List<BriefDescriptor> DescribeOrb( const GrayImage& source, const Collections::List<Corner>& corners, bool rotationInvariant = true)
```

为角点列表批量生成 ORB 描述子。

- 参数 `source`：灰度图。
- 参数 `corners`：角点列表。
- 参数 `rotationInvariant`：false 时使用固定 0 角度（纯 BRIEF）。
- 返回：与角点等长的描述子列表。
#### `Descriptors::Match`（方法）

```cpp
static Collections::List<DescriptorMatch> Match( const Collections::List<BriefDescriptor>& query, const Collections::List<BriefDescriptor>& train, Float64 ratioThreshold = 0.75, UInt32 maxDistance = 256)
```

暴力汉明匹配 + Lowe 比值检验。

- 参数 `query`：查询描述子集合。
- 参数 `train`：训练描述子集合。
- 参数 `ratioThreshold`：最近/次近距离的接受阈值，0 表示不做比值检验。
- 参数 `maxDistance`：允许的最大汉明距离。
- 返回：按查询下标升序的匹配列表。
## ASL/Imaging/Exif.h

#### `ExifMaxIfdDepth`（字段）

```cpp
inline constexpr SizeType ExifMaxIfdDepth = 4
```

IFD 递归深度上限：Exif 实际层级为 IFD0 → Exif IFD → (Interop IFD) 共 3 层，留一层余量即可，同时阻断环状引用。

#### `ExifHeaderLength`（字段）

```cpp
inline constexpr SizeType ExifHeaderLength = 6
```

APP1 负载前缀 "Exif\0\0" 的长度；TIFF 头紧随其后。

#### `ExifEntryLength`（字段）

```cpp
inline constexpr SizeType ExifEntryLength = 12
```

IFD 单个条目的固定长度（TIFF 6.0 §2）。

#### `ExifInlineCapacity`（字段）

```cpp
inline constexpr SizeType ExifInlineCapacity = 4
```

值字段本身的长度；值不超过它时内联存放。

#### `ExifEntry`（类型）

```cpp
struct ExifEntry {
```

单个解析条目：tag + TIFF 类型 + 元素个数 + 值的原始字节。

#### `ExifEntry::tagValue`（字段）

```cpp
UInt16 tagValue
```

条目标签号（TIFF / Exif 定义的 16 位标识）。

#### `ExifEntry::typeValue`（字段）

```cpp
UInt16 typeValue
```

TIFF 字段类型：1=BYTE 2=ASCII 3=SHORT 4=LONG 5=RATIONAL 7=UNDEFINED 9=SLONG 10=SRATIONAL。

#### `ExifEntry::elementCount`（字段）

```cpp
UInt32 elementCount
```

元素个数（不是字节数）。

#### `ExifEntry::bytes`（字段）

```cpp
Collections::List<Byte> bytes
```

值的原始字节，长度恰为 elementCount * 类型长度。

#### `ExifParseState`（类型）

```cpp
struct ExifParseState {
```

一次 TIFF 解析的上下文：输入视图、已确认的字节序、累积的条目表。

#### `ExifParseState::data`（字段）

```cpp
const Byte* data = nullptr
```

TIFF 头起始地址，不是 JPEG 文件起始地址。

#### `ExifParseState::length`（字段）

```cpp
SizeType length
```

从 TIFF 头起的可用字节数。

#### `ExifParseState::order`（字段）

```cpp
Endian order = Endian::Little
```

TIFF 头声明的字节序，目录内的所有整数都按它解释。

#### `ExifParseState::entries`（字段）

```cpp
Collections::List<ExifEntry> entries
```

已解析条目，按出现顺序追加。

#### `IsRangeInside`（方法）

```cpp
inline bool IsRangeInside(SizeType offset, SizeType size, SizeType total) noexcept
```

判断 [offset, offset + size) 是否完整落在 [0, total) 内，且不会因加法溢出而失效。

- 参数 `offset`：起始偏移。
- 参数 `size`：需要的字节数。
- 参数 `total`：缓冲区总长度。
- 返回：完全落界返回 true。
#### `ReadUInt16At`（方法）

```cpp
inline UInt16 ReadUInt16At(const Byte* buffer, SizeType offset, Endian order) noexcept
```

按 TIFF 字节序读取 16 位无符号整数；调用方必须已用 IsRangeInside 校验过 [offset, offset+2)。

- 参数 `buffer`：缓冲区起始地址。
- 参数 `offset`：相对缓冲区起始的偏移。
- 参数 `order`：文件字节序。
- 返回：主机序的 16 位值。
#### `ReadUInt32At`（方法）

```cpp
inline UInt32 ReadUInt32At(const Byte* buffer, SizeType offset, Endian order) noexcept
```

按 TIFF 字节序读取 32 位无符号整数；调用方必须已校验过 [offset, offset+4)。

- 参数 `buffer`：缓冲区起始地址。
- 参数 `offset`：相对缓冲区起始的偏移。
- 参数 `order`：文件字节序。
- 返回：主机序的 32 位值。
#### `ReadInt32At`（方法）

```cpp
inline Int32 ReadInt32At(const Byte* buffer, SizeType offset, Endian order) noexcept
```

按 TIFF 字节序读取 32 位有符号整数。

- 参数 `buffer`：缓冲区起始地址。
- 参数 `offset`：相对缓冲区起始的偏移。
- 参数 `order`：文件字节序。
- 返回：主机序的 32 位有符号值。
#### `TryGetTypeSize`（方法）

```cpp
inline bool TryGetTypeSize(UInt16 typeValue, SizeType& typeSize) noexcept
```

查询 TIFF 字段类型的单元素字节数；未定义类型返回 false（该条目整体跳过）。

- 参数 `typeValue`：TIFF type 字段。
- 参数 `typeSize`：输出：单元素字节数。
- 返回：类型受支持返回 true。
#### `ContainsTagValue`（方法）

```cpp
inline bool ContainsTagValue(const Collections::List<ExifEntry>& entries, UInt16 tagValue)
```

目录里是否已经收录过同一 tag：子 IFD 与 IFD0 理论上不冲突，真冲突时保留先出现的那个，避免 Contains 语义摇摆。

- 参数 `entries`：已解析条目表。
- 参数 `tagValue`：待检查的 tag 号。
- 返回：已存在返回 true。
#### `AppendUnsignedDecimal`（方法）

```cpp
inline void AppendUnsignedDecimal(String& text, UInt64 value)
```

把无符号整数以十进制追加到字符串末尾（不依赖 <cstdio>，保持头文件轻量）。

- 参数 `text`：目标字符串。
- 参数 `value`：待格式化的值。
#### `AppendTenths`（方法）

```cpp
inline void AppendTenths(String& text, Float64 value)
```

保留一位小数并把整数尾零去掉（2.8 → "2.8"，2.0 → "2"）。 只用于 f 值 / 秒数这类展示文本，因此不做往返可逆性保证。

- 参数 `text`：目标字符串。
- 参数 `value`：待格式化的非负值。
#### `ReadDirectory`（方法）

```cpp
inline bool ReadDirectory(ExifParseState& state, SizeType ifdOffset, SizeType depth)
```

读取单个 IFD 表并把条目合并进 state；子 IFD 指针在表扫完之后递归展开。

- 参数 `state`：解析上下文。
- 参数 `ifdOffset`：该 IFD 相对 TIFF 头的偏移。
- 参数 `depth`：当前递归深度，IFD0 为 0。
- 返回：目录结构完整（条目表与 next-IFD 偏移都在界内）返回 true。
#### `ParseTiff`（方法）

```cpp
inline bool ParseTiff(const Byte* tiff, SizeType length, ExifParseState& state)
```

解析从 TIFF 头开始的字节块（已跳过 JPEG 的 "Exif\0\0"）。

- 参数 `tiff`：TIFF 头地址。
- 参数 `length`：可用字节数。
- 参数 `state`：输出上下文。
- 返回：TIFF 头合法且 IFD0 完整返回 true。
#### `FindExifSegment`（方法）

```cpp
inline bool FindExifSegment(const Byte* jpeg, SizeType length, SizeType& tiffOffset, SizeType& tiffLength)
```

在整段 JPEG 里定位 APP1(Exif) 段，输出其内部 TIFF 块的位置。

- 参数 `jpeg`：JPEG 文件起始地址。
- 参数 `length`：文件字节数。
- 参数 `tiffOffset`：输出：TIFF 头相对 jpeg 的偏移。
- 参数 `tiffLength`：输出：TIFF 块可用字节数。
- 返回：找到 Exif APP1 返回 true。
#### `Exif`（类型）

```cpp
class Exif final {
```

只读的 Exif 元数据表：一次解析，多次按 tag 取值。

- 说明：解析成功后不再持有输入缓冲，条目值已拷贝到内部；因此可以安全地把 `Exif` 跨线程传递（只读），也可以立刻释放 JPEG 字节。
#### `Exif::Tag`（类型）

```cpp
enum class Tag : UInt16 {
```

本项目需要识别的 TIFF / Exif 标签子集（数值来自 Exif 2.32 标签表）。

#### `Exif::ImageWidth`（枚举值）

```cpp
ImageWidth = 0x0100
```

枚举值 `ImageWidth`。

#### `Exif::ImageLength`（枚举值）

```cpp
ImageLength = 0x0101
```

枚举值 `ImageLength`。

#### `Exif::BitsPerSample`（枚举值）

```cpp
BitsPerSample = 0x0102
```

枚举值 `BitsPerSample`。

#### `Exif::Compression`（枚举值）

```cpp
Compression = 0x0103
```

枚举值 `Compression`。

#### `Exif::Make`（枚举值）

```cpp
Make = 0x010F
```

枚举值 `Make`。

#### `Exif::Model`（枚举值）

```cpp
Model = 0x0110
```

枚举值 `Model`。

#### `Exif::Orientation`（枚举值）

```cpp
Orientation = 0x0112
```

枚举值 `Orientation`。

#### `Exif::XResolution`（枚举值）

```cpp
XResolution = 0x011A
```

枚举值 `XResolution`。

#### `Exif::YResolution`（枚举值）

```cpp
YResolution = 0x011B
```

枚举值 `YResolution`。

#### `Exif::ResolutionUnit`（枚举值）

```cpp
ResolutionUnit = 0x0128
```

枚举值 `ResolutionUnit`。

#### `Exif::Software`（枚举值）

```cpp
Software = 0x0131
```

枚举值 `Software`。

#### `Exif::DateTime`（枚举值）

```cpp
DateTime = 0x0132
```

枚举值 `DateTime`。

#### `Exif::ExifIfdPointer`（枚举值）

```cpp
ExifIfdPointer = 0x8769
```

Exif 子 IFD 的指针；解析时被展开，不进入条目表。

#### `Exif::GpsIfdPointer`（枚举值）

```cpp
GpsIfdPointer = 0x8825
```

GPS 子 IFD 的指针；解析时被展开，不进入条目表。

#### `Exif::ExposureTime`（枚举值）

```cpp
ExposureTime = 0x829A
```

枚举值 `ExposureTime`。

#### `Exif::FNumber`（枚举值）

```cpp
FNumber = 0x829D
```

枚举值 `FNumber`。

#### `Exif::IsoSpeedRatings`（枚举值）

```cpp
IsoSpeedRatings = 0x8827
```

枚举值 `IsoSpeedRatings`。

#### `Exif::DateTimeOriginal`（枚举值）

```cpp
DateTimeOriginal = 0x9003
```

枚举值 `DateTimeOriginal`。

#### `Exif::DateTimeDigitized`（枚举值）

```cpp
DateTimeDigitized = 0x9004
```

枚举值 `DateTimeDigitized`。

#### `Exif::ShutterSpeedValue`（枚举值）

```cpp
ShutterSpeedValue = 0x9201
```

枚举值 `ShutterSpeedValue`。

#### `Exif::ApertureValue`（枚举值）

```cpp
ApertureValue = 0x9202
```

枚举值 `ApertureValue`。

#### `Exif::FocalLength`（枚举值）

```cpp
FocalLength = 0x920A
```

枚举值 `FocalLength`。

#### `Exif::ColorSpace`（枚举值）

```cpp
ColorSpace = 0xA001
```

枚举值 `ColorSpace`。

#### `Exif::PixelXDimension`（枚举值）

```cpp
PixelXDimension = 0xA002
```

枚举值 `PixelXDimension`。

#### `Exif::PixelYDimension`（枚举值）

```cpp
PixelYDimension = 0xA003
```

枚举值 `PixelYDimension`。

#### `Exif::Exif`（方法）

```cpp
Exif()
```

构造空表（0 个条目）。

#### `Exif::TryParseJpeg`（方法）

```cpp
static bool TryParseJpeg(const Byte* jpeg, SizeType length, Exif& result)
```

从整段 JPEG 字节里找 APP1(Exif) 段并解析。

- 参数 `jpeg`：JPEG 文件起始地址（必须以 FF D8 开头）。
- 参数 `length`：文件字节数。
- 参数 `result`：输出：解析成功时被整体替换；失败时保持原样。
- 返回：找到并成功解析 Exif 返回 true。
#### `Exif::TryParseTiff`（方法）

```cpp
static bool TryParseTiff(const Byte* tiff, SizeType length, Exif& result)
```

直接从 "Exif\0\0" 之后的 TIFF 头开始解析（跳过了 JPEG 段扫描）。

- 参数 `tiff`：TIFF 头地址（"II"/"MM" 起始）。
- 参数 `length`：从 TIFF 头起的可用字节数。
- 参数 `result`：输出：解析成功时被整体替换；失败时保持原样。
- 返回：解析成功返回 true。
#### `Exif::TryGetString`（方法）

```cpp
bool TryGetString(Tag tag, String& value) const
```

读取 ASCII 类型标签（Make / Model / DateTime / Software 等）。

- 参数 `tag`：目标标签。
- 参数 `value`：输出：按首个 '\0' 截断的文本。
- 返回：条目存在且为文本类型返回 true。
#### `Exif::TryGetUInt32`（方法）

```cpp
bool TryGetUInt32(Tag tag, UInt32& value) const
```

读取单值无符号整数标签（Orientation / Compression / PixelXDimension 等）。

- 参数 `tag`：目标标签。
- 参数 `value`：输出：第一个元素的值；SHORT/LONG/BYTE/SLONG 均可。
- 返回：条目存在且类型可解释为整数返回 true。
#### `Exif::TryGetRational`（方法）

```cpp
bool TryGetRational(Tag tag, Float64& value) const
```

读取单值有理数标签（XResolution / ExposureTime / FNumber / FocalLength 等）。

- 参数 `tag`：目标标签。
- 参数 `value`：输出：分子 / 分母的浮点商；整数类型标签直接取整数值。
- 返回：条目存在、类型可解释且分母非零返回 true。
#### `Exif::TryGetInt32Array`（方法）

```cpp
bool TryGetInt32Array(Tag tag, Collections::List<Int32>& values) const
```

读取整数数组标签（BitsPerSample / IsoSpeedRatings / 各维度数组）。

- 参数 `tag`：目标标签。
- 参数 `values`：输出：按文件顺序展开的整数列表；失败时被清空。
- 返回：条目存在且为整数类型返回 true。
#### `Exif::Contains`（方法）

```cpp
bool Contains(Tag tag) const
```

判断某个标签是否被解析到。

- 参数 `tag`：目标标签。
- 返回：存在返回 true。
#### `Exif::EntryCount`（方法）

```cpp
SizeType EntryCount() const noexcept
```

已解析条目总数（含 Exif / GPS 子目录合并进来的条目）。

- 返回：条目个数。
#### `Exif::Tags`（方法）

```cpp
Collections::List<Tag> Tags() const
```

便于诊断：按解析顺序返回所有已解析条目的 tag 列表。

- 返回：tag 列表。
#### `Exif::GetExposureTimeText`（方法）

```cpp
String GetExposureTimeText() const
```

曝光时间格式化为 "1/250 s" / "2.5 s" 这类展示文本。

- 返回：文本；无 ExposureTime 时返回空串。
#### `Exif::GetApertureText`（方法）

```cpp
String GetApertureText() const
```

光圈格式化为 "f/2.8"（来自 FNumber，不带 APEX 换算）。

- 返回：文本；无 FNumber 时返回空串。
#### `TryParseJpeg`（方法）

```cpp
inline bool Exif::TryParseJpeg(const Byte* jpeg, SizeType length, Exif& result)
```

函数 `TryParseJpeg`：按参数完成对应操作。

- 参数 `jpeg`：输入参数 `jpeg`。
- 参数 `length`：输入参数 `length`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `TryParseTiff`（方法）

```cpp
inline bool Exif::TryParseTiff(const Byte* tiff, SizeType length, Exif& result)
```

函数 `TryParseTiff`：按参数完成对应操作。

- 参数 `tiff`：输入参数 `tiff`。
- 参数 `length`：输入参数 `length`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `TryGetString`（方法）

```cpp
inline bool Exif::TryGetString(Tag tag, String& value) const
```

函数 `TryGetString`：按参数完成对应操作。

- 参数 `tag`：输入参数 `tag`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `TryGetUInt32`（方法）

```cpp
inline bool Exif::TryGetUInt32(Tag tag, UInt32& value) const
```

函数 `TryGetUInt32`：按参数完成对应操作。

- 参数 `tag`：输入参数 `tag`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `TryGetRational`（方法）

```cpp
inline bool Exif::TryGetRational(Tag tag, Float64& value) const
```

函数 `TryGetRational`：按参数完成对应操作。

- 参数 `tag`：输入参数 `tag`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `TryGetInt32Array`（方法）

```cpp
inline bool Exif::TryGetInt32Array(Tag tag, Collections::List<Int32>& values) const
```

函数 `TryGetInt32Array`：按参数完成对应操作。

- 参数 `tag`：输入参数 `tag`。
- 参数 `values`：输入参数 `values`。
- 返回：操作结果。
#### `Contains`（方法）

```cpp
inline bool Exif::Contains(Tag tag) const
```

函数 `Contains`：按参数完成对应操作。

- 参数 `tag`：输入参数 `tag`。
- 返回：操作结果。
#### `Tags`（方法）

```cpp
inline Collections::List<Exif::Tag> Exif::Tags() const
```

函数 `Tags`：按参数完成对应操作。

- 返回：操作结果。
#### `GetExposureTimeText`（方法）

```cpp
inline String Exif::GetExposureTimeText() const
```

函数 `GetExposureTimeText`：按参数完成对应操作。

- 返回：操作结果。
#### `GetApertureText`（方法）

```cpp
inline String Exif::GetApertureText() const
```

函数 `GetApertureText`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Imaging/Farbfeld.h

#### `FarbfeldImage`（类型）

```cpp
struct FarbfeldImage final {
```

Farbfeld 图像（16 位 RGBA）。

#### `FarbfeldImage::Width`（字段）

```cpp
UInt32 Width
```

宽度。

#### `FarbfeldImage::Height`（字段）

```cpp
UInt32 Height
```

高度。

#### `FarbfeldImage::Pixels`（字段）

```cpp
std::vector<UInt16> Pixels
```

RGBA 交错像素（宽×高×4）。

#### `FarbfeldCodec`（类型）

```cpp
class FarbfeldCodec final {
```

Farbfeld 编解码器。

#### `FarbfeldCodec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 16
```

文件头长度。

#### `FarbfeldCodec::MaximumPixels`（字段）

```cpp
static constexpr UInt32 MaximumPixels = 1u << 28
```

最大像素数。

#### `FarbfeldCodec::FarbfeldCodec`（方法）

```cpp
FarbfeldCodec()
```

构造 `FarbfeldCodec`：按参数初始化实例。

#### `FarbfeldCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, FarbfeldImage& image)
```

解码 Farbfeld 数据。

- 参数 `data`：输入字节。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：魔数、尺寸与长度均合法时返回 true。
#### `FarbfeldCodec::Encode`（方法）

```cpp
static bool Encode(const FarbfeldImage& image, std::vector<UInt8>& output)
```

编码 Farbfeld 数据。

- 参数 `image`：图像。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸与像素数组长度一致时返回 true。
## ASL/Imaging/Features.h

#### `Corner`（类型）

```cpp
struct Corner final {
```

角点（整数坐标 + 响应强度）。

#### `Corner::X`（字段）

```cpp
SizeType X
```

列下标。

#### `Corner::Y`（字段）

```cpp
SizeType Y
```

行下标。

#### `Corner::Response`（字段）

```cpp
Float64 Response = 0.0
```

响应强度（Harris 的 R 或 FAST 的弧上梯度绝对值之和）。

#### `RectSum`（方法）

```cpp
inline Float64 RectSum(const std::vector<Float64>& prefix, SizeType width, SizeType left, SizeType top, SizeType right, SizeType bottom)
```

从积分图取矩形和（左闭右开）。

- 参数 `prefix`：(w+1)×(h+1) 的前缀和。
- 参数 `width`：图像宽。
- 参数 `left`：左边界。
- 参数 `top`：上边界。
- 参数 `right`：右边界（不含）。
- 参数 `bottom`：下边界（不含）。
- 返回：矩形内的和。
#### `BuildProductSums`（方法）

```cpp
inline void BuildProductSums(const FloatImage& gradientX, const FloatImage& gradientY, std::vector<Float64>& xx, std::vector<Float64>& yy, std::vector<Float64>& xy)
```

构造乘积的前缀和（用于块窗口求和）。

- 参数 `gradientX`：水平梯度。
- 参数 `gradientY`：垂直梯度。
- 参数 `xx`：输出 xx 前缀和。
- 参数 `yy`：输出 yy 前缀和。
- 参数 `xy`：输出 xy 前缀和。
#### `ExpandAxis`（方法）

```cpp
inline void ExpandAxis(const Float64* source, SizeType count, Float64* output)
```

沿一个方向做 2 倍扩张（偶数点 1-6-1，奇数点相邻均值）。

- 参数 `source`：源数据。
- 参数 `count`：源长度。
- 参数 `output`：输出，长度为 2*count。
#### `HarrisResponse`（方法）

```cpp
inline FloatImage HarrisResponse(const GrayImage& source, SizeType blockSize = 3, Float64 k = 0.04, BorderMode mode = BorderMode::Replicate)
```

Harris 角点响应图：`R = det(M) - k·trace(M)²`。

- 参数 `source`：源图。
- 参数 `blockSize`：窗口边长（奇数化向上取整），常用 3 或 5。
- 参数 `k`：经验系数，常用 0.04~0.06。
- 参数 `mode`：Sobel 的边界策略。
- 返回：响应图（可能为负）；空图返回空。
#### `ShiTomasiResponse`（方法）

```cpp
inline FloatImage ShiTomasiResponse(const GrayImage& source, SizeType blockSize = 3, BorderMode mode = BorderMode::Replicate)
```

Shi-Tomasi 响应图：`R = min(λ1, λ2)`。

- 参数 `source`：源图。
- 参数 `blockSize`：窗口边长。
- 参数 `mode`：Sobel 的边界策略。
- 返回：响应图（非负）；空图返回空。
#### `ExtractCorners`（方法）

```cpp
inline Collections::List<Corner> ExtractCorners(const FloatImage& response, SizeType radius, Float64 threshold, SizeType maxCorners = 0)
```

从响应图提取角点（非极大抑制 + 阈值 + 按强度截断）。

- 参数 `response`：响应图。
- 参数 `radius`：抑制半径：窗口边长为 2*radius+1。
- 参数 `threshold`：阈值（严格大于才算候选）。
- 参数 `maxCorners`：最多返回多少个，0 表示不限制。
- 返回：按响应强度降序排列的角点。
#### `HarrisCorners`（方法）

```cpp
inline Collections::List<Corner> HarrisCorners(const GrayImage& source, SizeType blockSize = 3, Float64 k = 0.04, SizeType radius = 2, Float64 threshold = 1e-4, SizeType maxCorners = 0)
```

Harris 角点（响应 + 提取一步到位）。

- 参数 `source`：源图。
- 参数 `blockSize`：窗口边长。
- 参数 `k`：Harris 经验系数。
- 参数 `radius`：非极大抑制半径。
- 参数 `threshold`：响应阈值。
- 参数 `maxCorners`：最多返回多少个，0 表示不限制。
- 返回：角点列表（按强度降序）。
#### `FastCorners`（方法）

```cpp
inline Collections::List<Corner> FastCorners(const GrayImage& source, UInt8 threshold = 20, bool nonMaxSuppression = true)
```

FAST-9 角点检测。

- 参数 `source`：源图。
- 参数 `threshold`：与中心像素的灰度差阈值（建议 10~30）。
- 参数 `nonMaxSuppression`：是否做 3×3 非极大抑制。
- 返回：角点列表（按强度降序）。
#### `PyrDown`（方法）

```cpp
inline GrayImage PyrDown(const GrayImage& source)
```

高斯金字塔下降（先 5 抽头平滑，再隔行隔列取样）。

- 参数 `source`：源图。
- 返回：尺寸为 `((w+1)/2, (h+1)/2)` 的缩小图。
#### `PyrUp`（方法）

```cpp
inline GrayImage PyrUp(const GrayImage& source)
```

高斯金字塔上升（每个方向放大 2 倍）。

- 参数 `source`：源图。
- 返回：尺寸为 `(2w, 2h)` 的放大图。
## ASL/Imaging/Geometry.h

#### `AffineMatrix`（类型）

```cpp
struct AffineMatrix final {
```

2×3 仿射变换矩阵。

- 说明：按行存两个方程： `x' = M00*x + M01*y + M02`、`y' = M10*x + M11*y + M12`。
#### `AffineMatrix::M00`（字段）

```cpp
Float64 M00 = 1.0
```

第 1 行第 1 列。

#### `AffineMatrix::M01`（字段）

```cpp
Float64 M01 = 0.0
```

第 1 行第 2 列。

#### `AffineMatrix::M02`（字段）

```cpp
Float64 M02 = 0.0
```

第 1 行第 3 列（平移 x）。

#### `AffineMatrix::M10`（字段）

```cpp
Float64 M10 = 0.0
```

第 2 行第 1 列。

#### `AffineMatrix::M11`（字段）

```cpp
Float64 M11 = 1.0
```

第 2 行第 2 列。

#### `AffineMatrix::M12`（字段）

```cpp
Float64 M12 = 0.0
```

第 2 行第 3 列（平移 y）。

#### `AffineMatrix::Identity`（方法）

```cpp
static AffineMatrix Identity() noexcept
```

单位矩阵。

- 返回：不做任何变换的矩阵。
#### `AffineMatrix::Translation`（方法）

```cpp
static AffineMatrix Translation(Float64 dx, Float64 dy) noexcept
```

平移矩阵。

- 参数 `dx`：x 方向位移。
- 参数 `dy`：y 方向位移。
- 返回：平移矩阵。
#### `AffineMatrix::Scaling`（方法）

```cpp
static AffineMatrix Scaling(Float64 scaleX, Float64 scaleY) noexcept
```

缩放矩阵（以原点为中心）。

- 参数 `scaleX`：x 方向缩放。
- 参数 `scaleY`：y 方向缩放。
- 返回：缩放矩阵。
#### `AffineMatrix::Rotation`（方法）

```cpp
static AffineMatrix Rotation(Float64 degrees) noexcept
```

旋转矩阵（以原点为中心，y 向下时正角度为顺时针）。

- 参数 `degrees`：角度（度）。
- 返回：旋转矩阵。
#### `AffineMatrix::Rotation`（方法）

```cpp
static AffineMatrix Rotation(Float64 degrees, Float64 centerX, Float64 centerY) noexcept
```

绕指定点旋转。

- 参数 `degrees`：角度（度）。
- 参数 `centerX`：旋转中心 x。
- 参数 `centerY`：旋转中心 y。
- 返回：旋转矩阵。
#### `AffineMatrix::Multiply`（方法）

```cpp
AffineMatrix Multiply(const AffineMatrix& other) const noexcept
```

矩阵乘法：先应用 ，再应用本单位矩阵。

- 参数 `other`：先应用的矩阵。
- 返回：复合矩阵。
#### `AffineMatrix::Determinant`（方法）

```cpp
Float64 Determinant() const noexcept
```

行列式（用于判断是否可逆）。

- 返回：2×2 部分的行列式。
#### `AffineMatrix::TryInvert`（方法）

```cpp
bool TryInvert(AffineMatrix& result) const noexcept
```

求逆矩阵。

- 参数 `result`：输出。
- 返回：行列式绝对值大于 1e-12 时 true。
#### `AffineMatrix::Apply`（方法）

```cpp
void Apply(Float64 x, Float64 y, Float64& outX, Float64& outY) const noexcept
```

把一个点变换到目标坐标。

- 参数 `x`：源 x。
- 参数 `y`：源 y。
- 参数 `outX`：目标 x 输出。
- 参数 `outY`：目标 y 输出。
#### `SampleAt`（方法）

```cpp
inline Float64 SampleAt(const GrayImage& source, Float64 x, Float64 y, InterpolationMode mode, BorderMode border, UInt8 fillValue)
```

双线性（或最近邻）采样一个浮点坐标。

- 参数 `source`：源图。
- 参数 `x`：源坐标 x（像素中心为整数）。
- 参数 `y`：源坐标 y。
- 参数 `mode`：插值方式。
- 参数 `border`：越界策略。
- 参数 `fillValue`：越界填充值（仅 Zero 策略生效）。
- 返回：采样结果。
#### `Remap`（方法）

```cpp
inline GrayImage Remap(const GrayImage& source, const FloatImage& mapX, const FloatImage& mapY, InterpolationMode mode = InterpolationMode::Bilinear, BorderMode border = BorderMode::Replicate, UInt8 fillValue = 0)
```

通用重映射：按坐标表逐像素采样。

- 参数 `source`：源图。
- 参数 `mapX`：目标每个像素对应的源 x 坐标，尺寸与输出一致。
- 参数 `mapY`：目标每个像素对应的源 y 坐标。
- 参数 `mode`：插值方式。
- 参数 `border`：越界策略。
- 参数 `fillValue`：越界填充值。
- 返回：重映射结果；坐标表尺寸不一致时返回空图。
#### `WarpAffine`（方法）

```cpp
inline GrayImage WarpAffine(const GrayImage& source, const AffineMatrix& matrix, SizeType outputWidth, SizeType outputHeight, InterpolationMode mode = InterpolationMode::Bilinear, BorderMode border = BorderMode::Replicate, UInt8 fillValue = 0)
```

仿射变换（逆向映射）。

- 参数 `source`：源图。
- 参数 `matrix`：源坐标 → 目标坐标的仿射矩阵。
- 参数 `outputWidth`：输出宽。
- 参数 `outputHeight`：输出高。
- 参数 `mode`：插值方式。
- 参数 `border`：越界策略。
- 参数 `fillValue`：越界填充值。
- 返回：变换结果；矩阵不可逆或参数非法时返回空图。
#### `Rotate`（方法）

```cpp
inline GrayImage Rotate(const GrayImage& source, Float64 degrees, bool expand = true, InterpolationMode mode = InterpolationMode::Bilinear, UInt8 fillValue = 0)
```

绕图像中心旋转任意角度。

- 参数 `source`：源图。
- 参数 `degrees`：角度（度），正值为顺时针（y 轴向下）。
- 参数 `expand`：是否放大画布以容纳旋转后的整幅图。
- 参数 `mode`：插值方式。
- 参数 `fillValue`：画布扩展处的填充值。
- 返回：旋转结果；角度为 0 且不扩展时返回原图。
#### `HomographyMatrix`（类型）

```cpp
struct HomographyMatrix final {
```

3×3 透视（单应）矩阵，`M22` 归一化为 1。

#### `HomographyMatrix::M`（字段）

```cpp
Float64 M[9] = {1.0, 0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0, 1.0}
```

按行优先排列的 9 个系数。

#### `HomographyMatrix::Identity`（方法）

```cpp
static HomographyMatrix Identity() noexcept
```

单位矩阵。

- 返回：不做任何变换的矩阵。
#### `HomographyMatrix::Apply`（方法）

```cpp
bool Apply(Float64 x, Float64 y, Float64& outX, Float64& outY) const noexcept
```

把一个点映射到目标坐标（含齐次除法）。

- 参数 `x`：源 x。
- 参数 `y`：源 y。
- 参数 `outX`：目标 x 输出。
- 参数 `outY`：目标 y 输出。
- 返回：齐次分量接近 0（映射到无穷远）时 false。
#### `HomographyMatrix::TryInvert`（方法）

```cpp
bool TryInvert(HomographyMatrix& result) const noexcept
```

求逆矩阵。

- 参数 `result`：输出。
- 返回：行列式绝对值大于 1e-12 时 true。
#### `TryComputeHomography`（方法）

```cpp
inline bool TryComputeHomography(const Float64 sourceX[4], const Float64 sourceY[4], const Float64 targetX[4], const Float64 targetY[4], HomographyMatrix& result)
```

由 4 组对应点求透视变换矩阵。

- 参数 `sourceX`：源点 x，长度 4。
- 参数 `sourceY`：源点 y，长度 4。
- 参数 `targetX`：目标点 x，长度 4。
- 参数 `targetY`：目标点 y，长度 4。
- 参数 `result`：输出矩阵（`M22` 固定为 1）。
- 返回：方程组不退化时 true。
#### `WarpPerspective`（方法）

```cpp
inline GrayImage WarpPerspective(const GrayImage& source, const HomographyMatrix& matrix, SizeType outputWidth, SizeType outputHeight, InterpolationMode mode = InterpolationMode::Bilinear, BorderMode border = BorderMode::Replicate, UInt8 fillValue = 0)
```

透视变换（逆向映射）。

- 参数 `source`：源图。
- 参数 `matrix`：源坐标 → 目标坐标的单应矩阵。
- 参数 `outputWidth`：输出宽。
- 参数 `outputHeight`：输出高。
- 参数 `mode`：插值方式。
- 参数 `border`：越界策略。
- 参数 `fillValue`：越界填充值。
- 返回：变换结果；矩阵不可逆或参数非法时返回空图。
## ASL/Imaging/Hdr.h

#### `HdrImage`（类型）

```cpp
struct HdrImage final {
```

解码后的 HDR 图像。

#### `HdrImage::Width`（字段）

```cpp
UInt32 Width
```

宽度。

#### `HdrImage::Height`（字段）

```cpp
UInt32 Height
```

高度。

#### `HdrImage::Rgb`（字段）

```cpp
std::vector<float> Rgb
```

浮点 RGB，长度恰为 宽*高*3。

#### `HdrCodec`（类型）

```cpp
class HdrCodec final {
```

Radiance HDR 编解码。

#### `HdrCodec::MaximumPixels`（字段）

```cpp
static constexpr SizeType MaximumPixels = 1u << 24
```

像素数上限。

#### `HdrCodec::MaximumWidth`（字段）

```cpp
static constexpr SizeType MaximumWidth = 32767
```

最大宽度。

#### `HdrCodec::HdrCodec`（方法）

```cpp
HdrCodec()
```

构造 `HdrCodec`：按参数初始化实例。

#### `HdrCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, HdrImage& image)
```

解码一个 Radiance HDR 文件。

- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：头、分辨率与像素数据都合法时返回 true。
#### `HdrCodec::Encode`（方法）

```cpp
static bool Encode(const HdrImage& image, std::vector<UInt8>& output)
```

编码一个 HDR 图像。

- 参数 `image`：浮点 RGB 图像。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸、浮点与像素数组长度合法时返回 true。
## ASL/Imaging/HslApprox.h

#### `HslApprox`（类型）

```cpp
class HslApprox final {
```

近似色相饱和度计算。

#### `HslApprox::HslApprox`（方法）

```cpp
HslApprox()
```

静态类，禁止实例化。

#### `HslApprox::HueApprox`（方法）

```cpp
static UInt8 HueApprox(UInt8 r, UInt8 g, UInt8 b) noexcept
```

粗略色相角映射到 0 到 255（允许色相量化误差）。

- 参数 `r`：红通道。
- 参数 `g`：绿通道。
- 参数 `b`：蓝通道。
- 返回：量化色相值。
#### `HslApprox::SaturationApprox`（方法）

```cpp
static UInt8 SaturationApprox(UInt8 r, UInt8 g, UInt8 b) noexcept
```

粗略饱和度（最大值与最小值之差）。

- 参数 `r`：红通道。
- 参数 `g`：绿通道。
- 参数 `b`：蓝通道。
- 返回：0 到 255 的饱和度。
#### `HslApprox::ValueApprox`（方法）

```cpp
static UInt8 ValueApprox(UInt8 r, UInt8 g, UInt8 b) noexcept
```

近似明度（三通道最大值）。

- 参数 `r`：红通道。
- 参数 `g`：绿通道。
- 参数 `b`：蓝通道。
- 返回：明度。
#### `HslApprox::IsGray`（方法）

```cpp
static bool IsGray(UInt8 r, UInt8 g, UInt8 b) noexcept
```

判定三通道是否相等。

- 参数 `r`：红通道。
- 参数 `g`：绿通道。
- 参数 `b`：蓝通道。
- 返回：灰度返回 true。
## ASL/Imaging/Ico.h

#### `IcoEntry`（类型）

```cpp
struct IcoEntry final {
```

一个 ICO/CUR 目录项。

#### `IcoEntry::Width`（字段）

```cpp
UInt32 Width
```

实际宽度（1..256）。

#### `IcoEntry::Height`（字段）

```cpp
UInt32 Height
```

实际高度（1..256）。

#### `IcoEntry::Planes`（字段）

```cpp
UInt16 Planes
```

图标为颜色平面数，光标为热点 X。

#### `IcoEntry::BitCount`（字段）

```cpp
UInt16 BitCount
```

图标为位深，光标为热点 Y。

#### `IcoEntry::BytesInRes`（字段）

```cpp
UInt32 BytesInRes
```

图像数据字节数。

#### `IcoEntry::Offset`（字段）

```cpp
UInt32 Offset
```

图像数据偏移。

#### `IcoEntry::IsPng`（字段）

```cpp
bool IsPng = false
```

数据是否为 PNG。

#### `IcoFile`（类型）

```cpp
struct IcoFile final {
```

ICO/CUR 目录。

#### `IcoFile::Type`（字段）

```cpp
UInt16 Type = 1
```

1 为图标，2 为光标。

#### `IcoFile::Entries`（字段）

```cpp
std::vector<IcoEntry> Entries
```

目录项。

#### `IcoImage`（类型）

```cpp
struct IcoImage final {
```

解码后的图标图像。

#### `IcoImage::Width`（字段）

```cpp
UInt32 Width
```

宽度（1..256）。

#### `IcoImage::Height`（字段）

```cpp
UInt32 Height
```

高度（1..256）。

#### `IcoImage::Rgba`（字段）

```cpp
std::vector<UInt8> Rgba
```

RGBA8 像素，长度恰为 宽*高*4。

#### `IcoCodec`（类型）

```cpp
class IcoCodec final {
```

ICO/CUR 编解码。

#### `IcoCodec::MaximumEntries`（字段）

```cpp
static constexpr SizeType MaximumEntries = 64
```

目录项数量上限。

#### `IcoCodec::DirectorySize`（字段）

```cpp
static constexpr SizeType DirectorySize = 6
```

目录头长度。

#### `IcoCodec::EntrySize`（字段）

```cpp
static constexpr SizeType EntrySize = 16
```

单个目录项长度。

#### `IcoCodec::IcoCodec`（方法）

```cpp
IcoCodec()
```

构造 `IcoCodec`：按参数初始化实例。

#### `IcoCodec::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, IcoFile& file)
```

解析 ICO/CUR 目录。

- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `file`：输出；失败时保持原值。
- 返回：目录与每项的偏移/长度都合法时返回 true。
#### `IcoCodec::Extract`（方法）

```cpp
static bool Extract(const IcoFile& file, const UInt8* data, SizeType size, SizeType index, std::vector<UInt8>& payload)
```

取出指定项的原始图像数据（PNG 或 DIB）。

- 参数 `file`：已解析的目录。
- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `index`：目录项下标。
- 参数 `payload`：输出字节（覆盖旧内容）。
- 返回：下标与范围合法时返回 true。
#### `IcoCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, SizeType index, IcoImage& image)
```

解码指定项的 DIB 图像。

- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `index`：目录项下标。
- 参数 `image`：输出；失败时保持原值。
- 返回：该文件可解析且该项为合法 DIB 时返回 true。
#### `IcoCodec::Encode`（方法）

```cpp
static bool Encode(const IcoImage& image, std::vector<UInt8>& output)
```

编码一个 32 位 BGRA 图标。

- 参数 `image`：RGBA 图像，宽高 1..256。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸与像素数组长度合法时返回 true。
## ASL/Imaging/Iff.h

#### `IffColor`（类型）

```cpp
struct IffColor final {
```

IFF 调色板颜色。

#### `IffColor::Red`（字段）

```cpp
UInt8 Red
```

红。

#### `IffColor::Green`（字段）

```cpp
UInt8 Green
```

绿。

#### `IffColor::Blue`（字段）

```cpp
UInt8 Blue
```

蓝。

#### `IffImage`（类型）

```cpp
struct IffImage final {
```

解码后的 ILBM 图像。

#### `IffImage::Width`（字段）

```cpp
UInt16 Width
```

宽度。

#### `IffImage::Height`（字段）

```cpp
UInt16 Height
```

高度。

#### `IffImage::Planes`（字段）

```cpp
UInt8 Planes
```

位平面数（1..8）。

#### `IffImage::Ham`（字段）

```cpp
bool Ham = false
```

是否为 HAM6/HAM8。

#### `IffImage::ExtraHalfBrite`（字段）

```cpp
bool ExtraHalfBrite = false
```

是否为 EHB 半亮模式。

#### `IffImage::TransparentColor`（字段）

```cpp
UInt16 TransparentColor
```

BMHD 中的透明色索引。

#### `IffImage::Masking`（字段）

```cpp
UInt8 Masking
```

BMHD 中的掩码方式（0..3）。

#### `IffImage::Palette`（字段）

```cpp
std::vector<IffColor> Palette
```

调色板（EHB 时已扩展到 64 色）。

#### `IffImage::Rgba`（字段）

```cpp
std::vector<UInt8> Rgba
```

RGBA8 像素，长度恰为 宽*高*4。

#### `IffCodec`（类型）

```cpp
class IffCodec final {
```

IFF ILBM 编解码。

#### `IffCodec::MaximumPixels`（字段）

```cpp
static constexpr SizeType MaximumPixels = 1u << 22
```

像素数上限。

#### `IffCodec::MaximumBodyBytes`（字段）

```cpp
static constexpr SizeType MaximumBodyBytes = 32u << 20
```

BODY 解码后字节数上限。

#### `IffCodec::MaximumChunks`（字段）

```cpp
static constexpr SizeType MaximumChunks = 64
```

块数量上限。

#### `IffCodec::IffCodec`（方法）

```cpp
IffCodec()
```

构造 `IffCodec`：按参数初始化实例。

#### `IffCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, IffImage& image)
```

解码一个 IFF ILBM 文件。

- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：容器、块与像素数据都合法时返回 true。
#### `IffCodec::EncodeIndexed`（方法）

```cpp
static bool EncodeIndexed( UInt16 width, UInt16 height, UInt8 planes, const std::vector<IffColor>& palette, const std::vector<UInt8>& indices, bool compress, std::vector<UInt8>& output)
```

编码一个索引色 ILBM 文件。

- 参数 `width`：宽度（1..65535）。
- 参数 `height`：高度（1..65535）。
- 参数 `planes`：位平面数（1..8）。
- 参数 `palette`：调色板（1..256 色，不得超过 2^planes）。
- 参数 `indices`：每个像素的调色板索引，长度恰为 宽*高。
- 参数 `compress`：是否使用 ByteRun1。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸、索引与调色板都合法时返回 true。
## ASL/Imaging/ImageBuffer.h

#### `Image`（类型）

```cpp
class Image final {
```

像素类型为 T 的二维图像，行优先连续存储。

- 类型参数 `T`：像素类型，常见为 `UInt8` 或 `Float32`。
#### `Image::Image`（方法）

```cpp
Image()
```

构造空图像（0×0）。

#### `Image::Image`（方法）

```cpp
Image(SizeType imageWidth, SizeType imageHeight)
```

构造指定尺寸并清零的图像。

- 参数 `imageWidth`：宽。
- 参数 `imageHeight`：高。
#### `Image::Image`（方法）

```cpp
Image(SizeType imageWidth, SizeType imageHeight, const T& fill)
```

构造指定尺寸并填充的图像。

- 参数 `imageWidth`：宽。
- 参数 `imageHeight`：高。
- 参数 `fill`：填充值。
#### `Image::Create`（方法）

```cpp
void Create(SizeType imageWidth, SizeType imageHeight)
```

重新分配为指定尺寸并清零；原有内容丢弃。

- 参数 `imageWidth`：宽。
- 参数 `imageHeight`：高。
#### `Image::Create`（方法）

```cpp
void Create(SizeType imageWidth, SizeType imageHeight, const T& fill)
```

重新分配为指定尺寸并填充；原有内容丢弃。

- 参数 `imageWidth`：宽。
- 参数 `imageHeight`：高。
- 参数 `fill`：填充值。
#### `Image::Clear`（方法）

```cpp
void Clear() noexcept
```

清空为 0×0 并释放像素内存。

#### `Image::Fill`（方法）

```cpp
void Fill(const T& fill)
```

把全部像素设为同一个值（尺寸不变）。

- 参数 `fill`：填充值。
#### `Image::Width`（方法）

```cpp
SizeType Width() const noexcept
```

宽（列数）。

- 返回：列数。
#### `Image::Height`（方法）

```cpp
SizeType Height() const noexcept
```

高（行数）。

- 返回：行数。
#### `Image::Count`（方法）

```cpp
SizeType Count() const noexcept
```

像素总数（等于 `Width() * Height()`）。

- 返回：像素个数。
#### `Image::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有像素。

- 返回：宽或高为 0 时 true。
#### `Image::SameSize`（方法）

```cpp
bool SameSize(const Image& other) const noexcept
```

两幅图尺寸是否一致。

- 参数 `other`：另一幅图。
- 返回：宽高都相同时 true。
#### `Image::Data`（方法）

```cpp
T* Data() noexcept
```

像素数据起始地址（可写）。

- 返回：连续缓冲首地址；空图返回 nullptr。
#### `Image::Data`（方法）

```cpp
const T* Data() const noexcept
```

像素数据起始地址（只读）。

- 返回：连续缓冲首地址；空图返回 nullptr。
#### `Image::At`（方法）

```cpp
T& At(SizeType x, SizeType y) noexcept
```

按 (x, y) 访问像素；不做边界检查。

- 参数 `x`：列下标。
- 参数 `y`：行下标。
- 返回：像素引用。
#### `Image::At`（方法）

```cpp
const T& At(SizeType x, SizeType y) const noexcept
```

按 (x, y) 访问像素（只读）；不做边界检查。

- 参数 `x`：列下标。
- 参数 `y`：行下标。
- 返回：像素常量引用。
#### `Image::Row`（方法）

```cpp
T* Row(SizeType y) noexcept
```

取某一行首地址（可写）；不做边界检查。

- 参数 `y`：行下标。
- 返回：该行首地址。
#### `Image::Row`（方法）

```cpp
const T* Row(SizeType y) const noexcept
```

取某一行首地址（只读）；不做边界检查。

- 参数 `y`：行下标。
- 返回：该行首地址。
#### `GrayImage`（别名）

```cpp
using GrayImage = Image<UInt8>
```

8 位灰度图（最常用的图像处理输入）。

#### `FloatImage`（别名）

```cpp
using FloatImage = Image<Float32>
```

32 位浮点图（梯度、卷积等中间结果）。

#### `ToGray`（方法）

```cpp
inline GrayImage ToGray(const UInt32* argb, SizeType width, SizeType height)
```

ARGB 像素数组转灰度图（BT.601 亮度，整数权重）。

- 参数 `argb`：0xAARRGGBB 像素，按行优先排列。
- 参数 `width`：宽。
- 参数 `height`：高。
- 返回：灰度图；参数非法时返回空图。
#### `ToArgb`（方法）

```cpp
inline void ToArgb(const GrayImage& gray, UInt32* argb)
```

灰度图转 ARGB 数组（alpha 固定 255）。

- 参数 `gray`：灰度图。
- 参数 `argb`：输出数组，容量至少为 `gray.Count()`。
#### `ToArgbList`（方法）

```cpp
inline Collections::List<UInt32> ToArgbList(const GrayImage& gray)
```

灰度图转 ARGB 列表（便于直接喂给 Bitmap）。

- 参数 `gray`：灰度图。
- 返回：0xFFRRGGBB 列表。
#### `ExtractChannel`（方法）

```cpp
inline GrayImage ExtractChannel(const UInt32* argb, SizeType width, SizeType height, UInt32 shift)
```

拆出 ARGB 的某一通道为灰度图。

- 参数 `argb`：0xAARRGGBB 像素。
- 参数 `width`：宽。
- 参数 `height`：高。
- 参数 `shift`：通道右移位数：24=alpha、16=红、8=绿、0=蓝。
- 返回：该通道的灰度图。
#### `Split`（方法）

```cpp
inline void Split(const GrayImage& gray, GrayImage& red, GrayImage& green, GrayImage& blue)
```

把灰度图合成到 RGB 三通道（三通道同值），用于彩色输出。

- 参数 `gray`：灰度图。
- 参数 `red`：红通道输出。
- 参数 `green`：绿通道输出。
- 参数 `blue`：蓝通道输出。
## ASL/Imaging/IsoSurface.h

#### `EdgeTable`（字段）

```cpp
static constexpr UInt16 EdgeTable[256] = { 0x000, 0x109, 0x203, 0x30A, 0x406, 0x50F, 0x605, 0x70C, 0x80C, 0x905, 0xA0F, 0xB06, 0xC0A, 0xD03, 0xE09, 0xF00, 0x190, 0x099, 0x393, 0x29A, 0x596, 0x49F, 0x795, 0x69C, 0x99C, 0x895, 0xB9F, 0xA96, 0xD9A, 0xC93, 0xF99, 0xE90, 0x230, 0x339, 0x033, 0x13A, 0x...
```

12 位棱掩码表：`EdgeTable[case]` 的第 e 位为 1 表示棱 e 被等值面穿过。

- 说明：与 `TriangleTable` 同源（同一个生成脚本），只用于快速跳过空单元与自检； 真正的拓扑由 `TriangleTable` 决定。
#### `CornerOffsetX`（字段）

```cpp
inline constexpr Int32 CornerOffsetX[8] = { 0, 1, 1, 0, 0, 1, 1, 0 }
```

顶点 i 相对单元基准点的整数偏移 (dx, dy, dz)。

#### `CornerOffsetY`（字段）

```cpp
inline constexpr Int32 CornerOffsetY[8] = { 0, 0, 1, 1, 0, 0, 1, 1 }
```

顶点 i 相对单元基准点的整数偏移（y 分量）。

#### `CornerOffsetZ`（字段）

```cpp
inline constexpr Int32 CornerOffsetZ[8] = { 0, 0, 0, 0, 1, 1, 1, 1 }
```

顶点 i 相对单元基准点的整数偏移（z 分量）。

#### `EdgeCornerA`（字段）

```cpp
inline constexpr Int32 EdgeCornerA[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 0, 1, 2, 3 }
```

棱 e 的第一个端点顶点号（即 `t = 0` 一端，用于插值参数的分母）。

#### `EdgeCornerB`（字段）

```cpp
inline constexpr Int32 EdgeCornerB[12] = { 1, 2, 3, 0, 5, 6, 7, 4, 4, 5, 6, 7 }
```

棱 e 的第二个端点顶点号（即 `t = 1` 一端）。注意 2/3/6/7 四条棱的 `A` 端在 **大** 坐标一侧，因此不能用它作为体素无关的唯一标识。

#### `EdgeLowCorner`（字段）

```cpp
inline constexpr Int32 EdgeLowCorner[12] = { 0, 1, 3, 0, 4, 5, 7, 4, 0, 1, 2, 3 }
```

棱 e 的**低坐标端点**顶点号：该端点在三个坐标上都取单元的 0/1 下界， 因此「单元基准体素 + 该偏移」在相邻单元间是同一个物理采样点， 可以直接用于顶点复用键（全局水密性依赖这一点）。

#### `EdgeAxis`（字段）

```cpp
inline constexpr Int32 EdgeAxis[12] = { 0, 1, 0, 1, 0, 1, 0, 1, 2, 2, 2, 2 }
```

棱 e 的轴向：0 = 沿 x，1 = 沿 y，2 = 沿 z（用于顶点复用键的打包）。

#### `KeyTable`（类型）

```cpp
class KeyTable final {
```

开放寻址哈希表：把 `Int64` 键映射到 `Int32` 值。

- 说明：热路径上不允许抛异常，也不用 std::unordered_map（它会为每个节点单独分配， 且 rehash 时抛 bad_alloc）。这里用 2 的幂容量 + 线性探测 + 0 表示空槽 （键统一以 `key + 1` 存储），负载因子超过 0.5 就翻倍。 只用于顶点去重与水密性统计，规模与网格顶点数同阶。
#### `KeyTable::KeyTable`（方法）

```cpp
KeyTable()
```

构造容量为 1024 个槽位的空表。

#### `KeyTable::Find`（方法）

```cpp
Int32 Find(Int64 key) const noexcept
```

按键查找值。

- 参数 `key`：要查找的键。
- 返回：已存储的值；键不存在时返回 -1。
#### `KeyTable::Insert`（方法）

```cpp
void Insert(Int64 key, Int32 value)
```

插入键值对；键已存在时不覆盖，由调用方先用 Find 判重。

- 参数 `key`：键。
- 参数 `value`：值（非负）。
#### `LinearIndex`（方法）

```cpp
inline Int64 LinearIndex(Int32 x, Int32 y, Int32 z, Int32 width, Int64 planeSize) noexcept
```

把三个下标压成单个体素线性下标（不检查越界）。

- 参数 `x`：列下标。
- 参数 `y`：行下标。
- 参数 `z`：层下标。
- 参数 `width`：宽。
- 参数 `planeSize`：宽 × 高。
- 返回：线性下标。
#### `NormalizeOrFallback`（方法）

```cpp
inline void NormalizeOrFallback(Float64& gx, Float64& gy, Float64& gz) noexcept
```

把梯度向量归一化；长度近似为 0 时退化为给定的兜底方向。

- 参数 `gx`：梯度 x 分量（就地归一化）。
- 参数 `gy`：梯度 y 分量（就地归一化）。
- 参数 `gz`：梯度 z 分量（就地归一化）。
#### `Volume`（类型）

```cpp
class Volume final {
```

稠密三维标量场（体数据）：行优先连续存储的 Float64 立方网格。

- 说明：存储约定 `index = x + width * (y + height * z)`：x 变化最快、z 最慢。 一个单元（cell）由 8 个相邻采样点构成，可提取等值面的单元数恒为 `(Width()-1) * (Height()-1) * (Depth()-1)`。
#### `Volume::Volume`（方法）

```cpp
Volume()
```

构造空体数据（0×0×0）。

#### `Volume::Volume`（方法）

```cpp
Volume(Int32 volumeWidth, Int32 volumeHeight, Int32 volumeDepth, Float64 fill = 0.0)
```

构造指定尺寸并填充的体数据。

- 参数 `volumeWidth`：宽（x 方向采样点数），负数按 0 处理。
- 参数 `volumeHeight`：高（y 方向采样点数），负数按 0 处理。
- 参数 `volumeDepth`：深（z 方向采样点数），负数按 0 处理。
- 参数 `fill`：所有采样点的初值。
#### `Volume::Width`（方法）

```cpp
Int32 Width() const noexcept
```

宽（x 方向采样点个数）。

- 返回：非负的采样点个数。
#### `Volume::Height`（方法）

```cpp
Int32 Height() const noexcept
```

高（y 方向采样点个数）。

- 返回：非负的采样点个数。
#### `Volume::Depth`（方法）

```cpp
Int32 Depth() const noexcept
```

深（z 方向采样点个数）。

- 返回：非负的采样点个数。
#### `Volume::Count`（方法）

```cpp
SizeType Count() const noexcept
```

采样点总数。

- 返回：宽 × 高 × 深。
#### `Volume::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

三个维度的尺寸是否都为正、且缓冲区长度自洽。

- 返回：可以参与任何三维运算时返回 true。
#### `Volume::At`（方法）

```cpp
Float64& At(Int32 x, Int32 y, Int32 z) noexcept
```

按 (x, y, z) 访问采样点；**不做边界检查**（越界为未定义行为， 与 `Image<T>::At` 一致）。调试构建下由 `assert` 拦住越界，Release 构建（NDEBUG）下没有任何检查。需要夹取语义时 改用 `AtClamped` 或 `SampleTrilinear`。

- 参数 `x`：列下标，取值 0..Width()-1。
- 参数 `y`：行下标，取值 0..Height()-1。
- 参数 `z`：层下标，取值 0..Depth()-1。
- 返回：采样点引用（可写）。
#### `Volume::At`（方法）

```cpp
const Float64& At(Int32 x, Int32 y, Int32 z) const noexcept
```

按 (x, y, z) 访问采样点（只读）；不做边界检查。

- 参数 `x`：列下标，取值 0..Width()-1。
- 参数 `y`：行下标，取值 0..Height()-1。
- 参数 `z`：层下标，取值 0..Depth()-1。
- 返回：采样点常量引用。
#### `Volume::AtClamped`（方法）

```cpp
Float64 AtClamped(Int32 x, Int32 y, Int32 z) const noexcept
```

按 (x, y, z) 访问采样点，越界下标**夹取到边界**（clamp-to-edge）。

- 参数 `x`：列下标，越界时夹到 0 或 Width()-1。
- 参数 `y`：行下标，越界时夹到 0 或 Height()-1。
- 参数 `z`：层下标，越界时夹到 0 或 Depth()-1。
- 返回：夹取后的采样点值；空体数据返回 0。
#### `Volume::SampleTrilinear`（方法）

```cpp
Float64 SampleTrilinear(Float64 x, Float64 y, Float64 z) const noexcept
```

三线性插值采样，坐标先夹取到 `[0, W-1] × [0, H-1] × [0, D-1]`。

- 参数 `x`：连续的 x 坐标（体素下标为单位）。
- 参数 `y`：连续的 y 坐标。
- 参数 `z`：连续的 z 坐标。
- 返回：插值结果；空体数据返回 0；坐标为 NaN 时按 0 处理。
#### `Volume::Minimum`（方法）

```cpp
Float64 Minimum() const noexcept
```

全部采样点中的最小值。

- 返回：最小值；空体数据返回 0。
#### `Volume::Maximum`（方法）

```cpp
Float64 Maximum() const noexcept
```

全部采样点中的最大值。

- 返回：最大值；空体数据返回 0。
#### `Volume::Mean`（方法）

```cpp
Float64 Mean() const noexcept
```

全部采样点的算术平均值。

- 返回：平均值；空体数据返回 0。
#### `Volume::Fill`（方法）

```cpp
void Fill(Float64 value)
```

把所有采样点设为同一个值（尺寸不变）。

- 参数 `value`：填充值。
#### `Volume::Data`（方法）

```cpp
Float64* Data() noexcept
```

连续缓冲起始地址（可写，行优先）。

- 返回：首地址；空体数据返回 nullptr。
#### `Volume::Data`（方法）

```cpp
const Float64* Data() const noexcept
```

连续缓冲起始地址（只读，行优先）。

- 返回：首地址；空体数据返回 nullptr。
#### `MeshVertex`（类型）

```cpp
struct MeshVertex final {
```

网格顶点：位置 + 单位法线，共 6 个 Float64。

#### `MeshVertex::X`（字段）

```cpp
Float64 X = 0.0
```

位置 x。

#### `MeshVertex::Y`（字段）

```cpp
Float64 Y = 0.0
```

位置 y。

#### `MeshVertex::Z`（字段）

```cpp
Float64 Z = 0.0
```

位置 z。

#### `MeshVertex::NormalX`（字段）

```cpp
Float64 NormalX = 0.0
```

单位法线 x 分量（指向场值增大的一侧）。

#### `MeshVertex::NormalY`（字段）

```cpp
Float64 NormalY = 0.0
```

单位法线 y 分量。

#### `MeshVertex::NormalZ`（字段）

```cpp
Float64 NormalZ = 0.0
```

单位法线 z 分量。

#### `Mesh`（类型）

```cpp
struct Mesh final {
```

三角网格：顶点数组 + 三角形索引列表。

- 说明：`Indices` 是三角形列表，长度恒为 `3 * TriangleCount()`，每个 三角形按右手定则逆时针存储（法线朝外）。
#### `Mesh::Vertices`（字段）

```cpp
Collections::List<MeshVertex> Vertices
```

顶点数组（位置 + 法线）。

#### `Mesh::Indices`（字段）

```cpp
Collections::List<Int32> Indices
```

三角形索引（每 3 个一组，指向 Vertices）。

#### `Mesh::TriangleCount`（方法）

```cpp
SizeType TriangleCount() const noexcept
```

三角形个数。

- 返回：索引个数除以 3（向下取整）。
#### `Mesh::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

网格是否为空。

- 返回：没有顶点或没有三角形时返回 true。
#### `MarchingCubes`（类型）

```cpp
class MarchingCubes final {
```

等值面提取（Lorensen-Cline marching cubes），纯静态工具类。

- 说明：输出的顶点坐标位于**体素下标空间**：`x ∈ [0, Width()-1]`，其余同理。 需要物理坐标时由调用方按体素间距缩放即可（本文件不做 anisotropy）。
#### `MarchingCubes::Extract`（方法）

```cpp
static Mesh Extract(const Volume& volume, Float64 isoValue)
```

提取等值面。

- 参数 `volume`：源体数据。
- 参数 `isoValue`：等值面的场值。
- 返回：三角网格；源体数据非法或没有完整单元时返回空网格。
#### `MarchingCubes::ExtractWithStats`（方法）

```cpp
static Mesh ExtractWithStats(const Volume& volume, Float64 isoValue, Int64& cellsVisited, Int64& cellsEmitted)
```

提取等值面，同时报告扫描过的单元数与产出三角形的单元数。

- 参数 `volume`：源体数据。
- 参数 `isoValue`：等值面的场值。
- 参数 `cellsVisited`：输出：实际扫描的单元数，恒等于 `(W-1)*(H-1)*(D-1)`（无完整单元时为 0）。
- 参数 `cellsEmitted`：输出：至少产出一个三角形的单元数。
- 返回：三角网格；源体数据非法时返回空网格且两个计数器都置 0。
#### `IsoSurfaceAnalysis`（类型）

```cpp
class IsoSurfaceAnalysis final {
```

面片几何量与后处理：面积、闭合体积、水密性、包围盒、拉普拉斯平滑。

- 说明：所有函数对空网格安全：面积 / 体积返回 0，水密性返回 false， 包围盒返回「空盒」记号（Min 全为 +∞、Max 全为 -∞）。
#### `IsoSurfaceAnalysis::BoundingBox3`（类型）

```cpp
struct BoundingBox3 final {
```

轴对齐包围盒（右/上/后边界为闭区间）。

#### `IsoSurfaceAnalysis::BoundingBox3::MinX`（字段）

```cpp
Float64 MinX = 0.0
```

最小 x。

#### `IsoSurfaceAnalysis::BoundingBox3::MinY`（字段）

```cpp
Float64 MinY = 0.0
```

最小 y。

#### `IsoSurfaceAnalysis::BoundingBox3::MinZ`（字段）

```cpp
Float64 MinZ = 0.0
```

最小 z。

#### `IsoSurfaceAnalysis::BoundingBox3::MaxX`（字段）

```cpp
Float64 MaxX = 0.0
```

最大 x。

#### `IsoSurfaceAnalysis::BoundingBox3::MaxY`（字段）

```cpp
Float64 MaxY = 0.0
```

最大 y。

#### `IsoSurfaceAnalysis::BoundingBox3::MaxZ`（字段）

```cpp
Float64 MaxZ = 0.0
```

最大 z。

#### `IsoSurfaceAnalysis::SurfaceArea`（方法）

```cpp
static Float64 SurfaceArea(const Mesh& mesh)
```

网格总表面积（三角形面积之和）。

- 参数 `mesh`：三角网格。
- 返回：面积；空网格或索引越界时只累计合法三角形（空网格得到 0）。
#### `IsoSurfaceAnalysis::VolumeEnclosed`（方法）

```cpp
static Float64 VolumeEnclosed(const Mesh& mesh)
```

闭合网格围出的体积（散度定理，对每个三角形累加 `(v0 · (v1 × v2)) / 6`）。

- 参数 `mesh`：三角网格。
- 返回：有向体积；法线朝外（本文件的 marching cubes 表即如此）时为正。 曲面不闭合时该值是「以原点为顶点的锥体代数和」，没有几何意义。
#### `IsoSurfaceAnalysis::IsWatertight`（方法）

```cpp
static bool IsWatertight(const Mesh& mesh)
```

判断网格是否水密：每条有向边 `(a,b)` 恰好被一条 `(b,a)` 抵消。

- 参数 `mesh`：三角网格。
- 返回：严格闭合且定向一致时返回 true；空网格返回 false（没有面就谈不上闭合）。
- 说明：这是检验查表正确性的硬指标：三角表里任何一处方向错或漏三角形， 都会留下只出现一次（或同向出现两次）的边。
#### `IsoSurfaceAnalysis::Bounds`（方法）

```cpp
static BoundingBox3 Bounds(const Mesh& mesh)
```

网格的轴对齐包围盒。

- 参数 `mesh`：三角网格。
- 返回：包围盒；空网格返回 Min 为 +∞、Max 为 -∞ 的空盒记号。
#### `IsoSurfaceAnalysis::Smooth`（方法）

```cpp
static Mesh Smooth(const Mesh& mesh, Int32 iterations, Float64 factor)
```

拉普拉斯平滑：把每个顶点向其一环邻域的质心移动 `factor` 比例，迭代 `iterations` 次。

- 参数 `mesh`：源网格。
- 参数 `iterations`：迭代次数；≤ 0 时原样返回。
- 参数 `factor`：每次迭代的移动比例，取值 (0, 1]；≤ 0 或 NaN 时原样返回，> 1 时按 1 处理。
- 返回：平滑后的网格：顶点数与索引不变，位置改变，法线由相邻三角形法线重新平均 得到（平滑后的面片已不是某个标量场的等值面，梯度法线不再有意义）。
#### `VolumeFilters`（类型）

```cpp
class VolumeFilters final {
```

三维体滤波：可分离高斯模糊、二值阈值、梯度幅值。

- 说明：全部算子都是「输入不变、返回新 Volume」，边界一律 clamp-to-edge， 与 `Volume::AtClamped` 的语义一致。输入非法时返回空 Volume。
#### `VolumeFilters::GaussianBlur`（方法）

```cpp
static Volume GaussianBlur(const Volume& volume, Float64 sigma)
```

可分离三维高斯模糊（三次一维卷积，边界 clamp-to-edge）。

- 参数 `volume`：源体数据。
- 参数 `sigma`：高斯标准差（以体素为单位）；≤ 0 或 NaN 时返回原样副本。
- 返回：模糊后的体数据；源非法时返回空 Volume。
#### `VolumeFilters::Threshold`（方法）

```cpp
static Volume Threshold(const Volume& volume, Float64 low, Float64 high)
```

二值阈值：落在闭区间 `[low, high]` 内的采样点输出 1，其余输出 0。

- 参数 `volume`：源体数据。
- 参数 `low`：下界（含）。
- 参数 `high`：上界（含）；小于 low 时全部输出 0。
- 返回：0/1 体数据；源非法时返回空 Volume。
#### `VolumeFilters::GradientMagnitude`（方法）

```cpp
static Volume GradientMagnitude(const Volume& volume)
```

梯度幅值：中心差分（边界 clamp-to-edge），输出 `sqrt(gx² + gy² + gz²)`。

- 参数 `volume`：源体数据。
- 返回：梯度幅值体数据（各维只有 1 个体素时该方向导数为 0）。
## ASL/Imaging/Morphology.h

#### `MorphologyShape`（类型）

```cpp
enum class MorphologyShape : UInt8 {
```

结构元形状。

#### `Rectangle`（枚举值）

```cpp
Rectangle = 0
```

全矩形（所有元素都为 1）。

#### `Cross`（枚举值）

```cpp
Cross
```

十字（只保留中心行与中心列）。

#### `Ellipse`（枚举值）

```cpp
Ellipse
```

内接椭圆。

#### `MakeStructuringElement`（方法）

```cpp
inline GrayImage MakeStructuringElement(MorphologyShape shape, SizeType width, SizeType height)
```

构造结构元（非零即属于邻域）。

- 参数 `shape`：形状。
- 参数 `width`：宽，偶数会向上取奇。
- 参数 `height`：高，偶数会向上取奇。
- 返回：结构元；参数为 0 时返回空图。
#### `Subtract`（方法）

```cpp
inline GrayImage Subtract(const GrayImage& a, const GrayImage& b)
```

逐像素做 `a - b`，负值夹到 0。

- 参数 `a`：被减图。
- 参数 `b`：减数图。
- 返回：差值图；尺寸不一致时返回空图。
#### `Invert`（方法）

```cpp
inline GrayImage Invert(const GrayImage& source)
```

按位取反（`255 - v`），把背景变成前景。

- 参数 `source`：源图。
- 返回：取反结果。
#### `Intersect`（方法）

```cpp
inline GrayImage Intersect(const GrayImage& a, const GrayImage& b)
```

逐像素求交（都非零才为 255）。

- 参数 `a`：图 a。
- 参数 `b`：图 b。
- 返回：交集图；尺寸不一致时返回空图。
#### `MorphologyGradient`（方法）

```cpp
inline GrayImage MorphologyGradient(const GrayImage& source, SizeType radius = 1)
```

形态学梯度：膨胀减腐蚀。

- 参数 `source`：源图。
- 参数 `radius`：结构元半径。
- 返回：梯度图。
#### `TopHat`（方法）

```cpp
inline GrayImage TopHat(const GrayImage& source, SizeType radius = 1)
```

顶帽变换：原图减去开运算结果，突出比周围亮的细节。

- 参数 `source`：源图。
- 参数 `radius`：结构元半径，应大于待提取细节的尺度。
- 返回：顶帽结果。
#### `BlackHat`（方法）

```cpp
inline GrayImage BlackHat(const GrayImage& source, SizeType radius = 1)
```

黑帽变换：闭运算结果减去原图，突出比周围暗的细节。

- 参数 `source`：源图。
- 参数 `radius`：结构元半径。
- 返回：黑帽结果。
#### `HitOrMiss`（方法）

```cpp
inline GrayImage HitOrMiss(const GrayImage& source, const GrayImage& foregroundKernel, const GrayImage& backgroundKernel)
```

击中击不中变换（形状检测）。

- 参数 `source`：二值源图。
- 参数 `foregroundKernel`：前景核：非零处要求源图为前景。
- 参数 `backgroundKernel`：背景核：非零处要求源图为背景。
- 返回：命中位置为 255 的二值图；核为空时返回原图。
- 说明：两个核尺寸应相同；前景核与背景核在同一位置同时非零是矛盾的， 该位置永远不会命中（结果自然为 0，不需要特殊处理）。
#### `Skeleton`（方法）

```cpp
inline GrayImage Skeleton(const GrayImage& source, SizeType maxIterations = 0)
```

Zhang-Suen 细化（骨架提取）。

- 参数 `source`：二值图（非零即前景）。
- 参数 `maxIterations`：最大迭代轮数，0 表示直到收敛（内部上限 1000）。
- 返回：骨架图（0/255）；空图返回空。
- 说明：每轮分两个子步：子步 1 删除东南向边界点，子步 2 删除西北向边界点。 两个子步的条件互补，因此不会把一条直线整条吃掉——这是 Zhang-Suen 相对朴素细化的关键，也是实现里最容易写反的地方。
#### `DistanceTransform`（方法）

```cpp
inline FloatImage DistanceTransform(const GrayImage& binary)
```

精确欧氏距离变换（前景到最近背景的平方距离开方）。

- 参数 `binary`：二值图，非零为前景。
- 返回：距离图；背景像素距离为 0，空图返回空。
## ASL/Imaging/Netpbm.h

#### `PnmFormat`（类型）

```cpp
enum class PnmFormat : UInt8 {
```

Netpbm 格式。

#### `PbmAscii`（枚举值）

```cpp
PbmAscii = 1
```

枚举值 `PbmAscii`。

#### `PgmAscii`（枚举值）

```cpp
PgmAscii = 2
```

枚举值 `PgmAscii`。

#### `PpmAscii`（枚举值）

```cpp
PpmAscii = 3
```

枚举值 `PpmAscii`。

#### `PbmBinary`（枚举值）

```cpp
PbmBinary = 4
```

枚举值 `PbmBinary`。

#### `PgmBinary`（枚举值）

```cpp
PgmBinary = 5
```

枚举值 `PgmBinary`。

#### `PpmBinary`（枚举值）

```cpp
PpmBinary = 6
```

枚举值 `PpmBinary`。

#### `PnmImage`（类型）

```cpp
struct PnmImage final {
```

Netpbm 图像。

#### `PnmImage::Format`（字段）

```cpp
PnmFormat Format = PnmFormat::PpmBinary
```

格式。

#### `PnmImage::Width`（字段）

```cpp
UInt32 Width
```

宽。

#### `PnmImage::Height`（字段）

```cpp
UInt32 Height
```

高。

#### `PnmImage::MaxValue`（字段）

```cpp
UInt32 MaxValue = 255
```

最大样本值（1..255）。

#### `PnmImage::Pixels`（字段）

```cpp
std::vector<UInt8> Pixels
```

像素（PBM 每像素 1 字节 0/1；PGM 1 通道；PPM RGB）。

#### `Netpbm`（类型）

```cpp
class Netpbm final {
```

Netpbm 编解码。

#### `Netpbm::Netpbm`（方法）

```cpp
Netpbm()
```

构造 `Netpbm`：按参数初始化实例。

#### `Netpbm::Parse`（方法）

```cpp
static bool Parse(const UInt8* data, SizeType size, PnmImage& image, SizeType& consumed)
```

解析一张图像。

#### `Netpbm::Write`（方法）

```cpp
static std::vector<UInt8> Write(const PnmImage& image)
```

写出二进制 Netpbm。

#### `Netpbm::Parse`（方法）

```cpp
static bool Parse(const std::vector<UInt8>& bytes, PnmImage& image, SizeType& consumed)
```

vector 版本。

## ASL/Imaging/Pam.h

#### `PamImage`（类型）

```cpp
struct PamImage final {
```

PAM 图像。

#### `PamImage::Width`（字段）

```cpp
UInt32 Width
```

宽度。

#### `PamImage::Height`（字段）

```cpp
UInt32 Height
```

高度。

#### `PamImage::Depth`（字段）

```cpp
UInt8 Depth
```

每像素通道数。

#### `PamImage::MaxVal`（字段）

```cpp
UInt16 MaxVal = 255
```

最大样本值（1..255）。

#### `PamImage::TupleType`（字段）

```cpp
std::string TupleType
```

元组类型（可为空）。

#### `PamImage::Data`（字段）

```cpp
std::vector<UInt8> Data
```

交错样本数据。

#### `PamCodec`（类型）

```cpp
class PamCodec final {
```

PAM 编解码器。

#### `PamCodec::MaximumPixels`（字段）

```cpp
static constexpr UInt32 MaximumPixels = 1u << 28
```

最大像素数。

#### `PamCodec::PamCodec`（方法）

```cpp
PamCodec()
```

构造 `PamCodec`：按参数初始化实例。

#### `PamCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, PamImage& image)
```

解码 PAM 数据。

- 参数 `data`：输入字节。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：头部与数据长度均合法时返回 true。
#### `PamCodec::Encode`（方法）

```cpp
static bool Encode(const PamImage& image, std::vector<UInt8>& output)
```

编码 PAM 数据。

- 参数 `image`：图像。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：字段与数据长度合法时返回 true。
## ASL/Imaging/Pcx.h

#### `PcxImage`（类型）

```cpp
struct PcxImage final {
```

PCX 图像（RGB 8 位）。

#### `PcxImage::Width`（字段）

```cpp
UInt16 Width
```

宽度。

#### `PcxImage::Height`（字段）

```cpp
UInt16 Height
```

高度。

#### `PcxImage::Pixels`（字段）

```cpp
std::vector<UInt8> Pixels
```

RGB 像素（宽×高×3）。

#### `PcxCodec`（类型）

```cpp
class PcxCodec final {
```

PCX 编解码器。

#### `PcxCodec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 128
```

文件头长度。

#### `PcxCodec::PaletteSize`（字段）

```cpp
static constexpr SizeType PaletteSize = 768
```

VGA 调色板长度。

#### `PcxCodec::MaximumPixels`（字段）

```cpp
static constexpr UInt32 MaximumPixels = 1u << 28
```

最大像素数。

#### `PcxCodec::PcxCodec`（方法）

```cpp
PcxCodec()
```

构造 `PcxCodec`：按参数初始化实例。

#### `PcxCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, PcxImage& image)
```

解码 PCX 数据。

- 参数 `data`：输入字节。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：头部、RLE 与调色板均合法时返回 true。
#### `PcxCodec::Encode`（方法）

```cpp
static bool Encode(const PcxImage& image, std::vector<UInt8>& output)
```

编码为三平面 PCX。

- 参数 `image`：RGB 图像。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸与像素数组一致时返回 true。
## ASL/Imaging/Pfm.h

#### `PfmImage`（类型）

```cpp
struct PfmImage final {
```

解码后的 PFM 图像。

#### `PfmImage::Width`（字段）

```cpp
UInt32 Width
```

宽度。

#### `PfmImage::Height`（字段）

```cpp
UInt32 Height
```

高度。

#### `PfmImage::Color`（字段）

```cpp
bool Color = true
```

是否彩色（PF）。

#### `PfmImage::Scale`（字段）

```cpp
float Scale = 1.0f
```

scale 绝对值。

#### `PfmImage::Rgb`（字段）

```cpp
std::vector<float> Rgb
```

浮点 RGB，长度恰为 宽*高*3。

#### `PfmCodec`（类型）

```cpp
class PfmCodec final {
```

PFM 编解码。

#### `PfmCodec::MaximumPixels`（字段）

```cpp
static constexpr SizeType MaximumPixels = 1u << 24
```

像素数上限。

#### `PfmCodec::MaximumDimension`（字段）

```cpp
static constexpr SizeType MaximumDimension = 1000000
```

单边长度上限。

#### `PfmCodec::PfmCodec`（方法）

```cpp
PfmCodec()
```

构造 `PfmCodec`：按参数初始化实例。

#### `PfmCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, PfmImage& image)
```

解码一个 PFM 文件。

- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：头、尺寸与样本都合法时返回 true。
#### `PfmCodec::Encode`（方法）

```cpp
static bool Encode(const PfmImage& image, std::vector<UInt8>& output)
```

编码一个 PFM 文件（小端）。

- 参数 `image`：浮点 RGB 图像；Color=false 时只写红通道。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸、样本与数组长度合法时返回 true。
## ASL/Imaging/PixelRowPerfKernels.h

#### `PixelRowPerfKernels`（类型）

```cpp
class PixelRowPerfKernels final {
```

像素行处理与编码内核。

#### `PixelRowPerfKernels::PixelRowPerfKernels`（方法）

```cpp
PixelRowPerfKernels()
```

静态类，禁止实例化。

#### `PixelRowPerfKernels::PixelRowPerfKernelsPrefixSum`（方法）

```cpp
static void PixelRowPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
#### `PixelRowPerfKernels::PixelRowPerfKernelsEncodeHex`（方法）

```cpp
static void PixelRowPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `PixelRowPerfKernels::PixelRowPerfKernelsSlidingSum`（方法）

```cpp
static void PixelRowPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
## ASL/Imaging/PngCodec.h

#### `PngColorType`（类型）

```cpp
enum class PngColorType : UInt8 {
```

PNG 的 IHDR 颜色类型字段（规范第 11.2.2 节，取值 0/2/3/4/6）。

- 说明：数值与文件里的字节完全一致，可以安全地 static_cast 到 UInt8 用于写 IHDR； 反方向必须先校验取值，1 与 5 在规范里是保留值，直接强转会把非法文件 当成合法颜色类型继续解。
#### `Grayscale`（枚举值）

```cpp
Grayscale = 0
```

单通道灰度，允许位深 1/2/4/8/16。

#### `Rgb`（枚举值）

```cpp
Rgb = 2
```

红绿蓝三通道，允许位深 8/16。

#### `Palette`（枚举值）

```cpp
Palette = 3
```

调色板索引，每像素一个索引样本，允许位深 1/2/4/8，必须有 PLTE。

#### `GrayscaleAlpha`（枚举值）

```cpp
GrayscaleAlpha = 4
```

灰度 + 独立 alpha，允许位深 8/16，不允许 tRNS。

#### `Rgba`（枚举值）

```cpp
Rgba = 6
```

红绿蓝 + 独立 alpha，允许位深 8/16，不允许 tRNS，编码端固定用这一种。

#### `Signature`（字段）

```cpp
inline constexpr UInt8 Signature[8] = {0x89u, 0x50u, 0x4Eu, 0x47u, 0x0Du, 0x0Au, 0x1Au, 0x0Au}
```

8 字节文件签名：0x89 后接 "PNG" 与 CRLF、SUB、LF。

- 说明：0x89 的最高位为 1，用来让 7 位传输通道（当年的邮件网关）能识别出 "这不是文本"；后面 0x0D 0x0A 被换成 0x0A 时签名必定不匹配， 因此这段同时兼任换行转换检测器。
#### `SignatureSize`（字段）

```cpp
inline constexpr SizeType SignatureSize = 8
```

签名长度，解析 chunk 的起始偏移。

#### `ChunkOverhead`（字段）

```cpp
inline constexpr SizeType ChunkOverhead = 12
```

单个 chunk 的最小开销：Length + Type + Crc。

#### `IhdrLength`（字段）

```cpp
inline constexpr SizeType IhdrLength = 13
```

IHDR 的固定数据长度，规范规定必须是 13。

#### `MaxDimension`（字段）

```cpp
inline constexpr UInt32 MaxDimension = 0x7FFFFFFFu
```

IHDR 里宽高的规范上限（2^31 - 1），超过即视为伪造。

#### `MaxRawBytes`（字段）

```cpp
inline constexpr UInt64 MaxRawBytes = 1ull << 30
```

解码时允许的最大解压缓冲（1 GiB）。超出直接拒绝而不是尝试分配： 一个 200 字节的 IDAT 可以合法地声明 6 万 x 6 万像素，先分配再失败 等于把拒绝服务的机会交给输入。

#### `AppendUnsigned`（方法）

```cpp
inline void AppendUnsigned(String& target, UInt64 value)
```

把无符号整数按十进制追加到 String（错误信息里要带数值）。

- 参数 `target`：目标字符串，内容被保留。
- 参数 `value`：待追加的非负整数。
- 说明：不用 String::Format 是为了让本头文件不依赖 Text/StringFormat.h —— 那个 文件为了抛 FormatException 引入了异常头，而本模块明确不抛异常。
#### `ReadU32Be`（方法）

```cpp
inline UInt32 ReadU32Be(const UInt8* data) noexcept
```

读大端 32 位；调用方必须保证 后可读 4 字节。

- 参数 `data`：指向 4 字节区间的首字节，按最高有效字节在前的顺序排列。
- 返回：按大端拼出的值。
#### `ReadU16Be`（方法）

```cpp
inline UInt16 ReadU16Be(const UInt8* data) noexcept
```

读大端 16 位；用于 tRNS 里的样本值与 16 位像素通道。

- 参数 `data`：指向 2 字节区间的首字节，高字节在前。
- 返回：按大端拼出的值。
#### `TypeEquals`（方法）

```cpp
inline bool TypeEquals(const UInt8* type, const char* name) noexcept
```

比较 chunk 类型名与 4 字母字面量。

- 参数 `type`：文件里的 4 字节类型，不要求以 0 结尾。
- 参数 `name`：以 0 结尾的 4 字母名字（如 "IDAT"）。
- 返回：四个字节全部相同时返回 true。
#### `HasSignature`（方法）

```cpp
inline bool HasSignature(const UInt8* data, SizeType size) noexcept
```

判断 8 字节签名是否匹配。

- 参数 `data`：指向 PNG 文件首字节，也就是 8 字节签名的起点。
- 参数 `size`：可读字节数；不足 8 时直接返回 false。
- 返回：逐字节相等时返回 true。
#### `IsAncillary`（方法）

```cpp
inline bool IsAncillary(const UInt8* type) noexcept
```

chunk 类型名是否为首字母小写（辅助块）。

- 参数 `type`：4 字节类型名。
- 返回：首字节的第 5 位为 1 时返回 true（即 a-z）。
- 说明：规范用"首字母大小写"区分关键/辅助：关键块的语义必须被实现理解， 辅助块可以安全跳过。这里不检查其余三个字母，因为对"能否跳过"而言 只有首字母有意义。
#### `IsValidChunkType`（方法）

```cpp
inline bool IsValidChunkType(const UInt8* type) noexcept
```

判断 4 字节类型名是否全部为 ASCII 字母。

- 参数 `type`：4 字节类型名。
- 返回：四字节都落在 A-Z 或 a-z 时返回 true。
- 说明：规范要求类型名只能由字母组成。校验它能顺带把"文件长度字段错位导致 把图像数据当 chunk 头解析"这种情形拦下来，否则后面会读到一个荒唐的 Length 再触发一次误报。
#### `ChunkView`（类型）

```cpp
struct ChunkView final {
```

一个 chunk 的只读视图，Data 指向文件内部而非副本。

- 说明：不拷贝数据是刻意的：IDAT 可能有几十 MB，逐块拷贝等于把峰值内存翻倍。 视图只在 `NextChunk` 返回后到下一个 chunk 被解析前有效， 底层文件缓冲必须在此期间保持存活。
#### `ChunkView::Type`（字段）

```cpp
const UInt8* Type = nullptr
```

指向 4 字节类型名的起点。

#### `ChunkView::Data`（字段）

```cpp
const UInt8* Data = nullptr
```

指向数据区起点；Length 为 0 时仍然指向合法位置。

#### `ChunkView::Length`（字段）

```cpp
SizeType Length
```

数据区字节数（大端 Length 字段的值，已校验不越界）。

#### `NextChunk`（方法）

```cpp
inline bool NextChunk(const UInt8* fileData, SizeType fileSize, SizeType offset, ChunkView& chunk, SizeType& nextOffset, String& error)
```

从 处解析下一个 chunk 并校验其 CRC。

- 参数 `fileData`：整个文件缓冲起点。
- 参数 `fileSize`：文件缓冲的总字节数，所有"剩余空间"校验都以它为界。
- 参数 `offset`：当前 chunk 起点，必须已按 12 + 上一块 Length 推进。
- 参数 `chunk`：成功时填入该 chunk 的视图。
- 参数 `nextOffset`：成功时填入下一个 chunk 的起点。
- 参数 `error`：失败原因；成功时被清空。
- 返回：长度字段、类型名与 CRC 全部合法时返回 true。
- 说明：这是整个解码器唯一的越界入口，因此校验顺序是刻意安排的： 1) 先确认"还够不够 12 字节"（Length + Type + Crc 的固定开销）； 2) 再把 Length 与"扣掉固定开销后的剩余字节"比较，先减后比， 不会出现 `offset + 12 + length` 溢出回绕； 3) Length 上限 2^31-1，超了按伪造处理（规范规定）； 4) 类型名必须是 4 个字母； 5) 最后才算 CRC —— 前面任何一步失败都不该去摸数据区。 CRC 复用了文件里的连续性：Type 与 Data 在文件中相邻，所以一次 `Crc32(fileData + offset + 4, 4 + Length)` 就覆盖了 Type + Data。
#### `PaethPredictor`（方法）

```cpp
inline UInt8 PaethPredictor(UInt32 left, UInt32 above, UInt32 upperLeft) noexcept
```

Paeth 预测器（规范第 9.4 节），返回三个邻居中最接近 p 的那个。

- 参数 `left`：a，左侧已还原字节。
- 参数 `above`：b，上一行同位置字节。
- 参数 `upperLeft`：c，左上角字节。
- 返回：a / b / c 之一。
- 说明：用有符号 Int32 算 p 与三个距离：a+b-c 的取值范围是 -255..510， 用 UInt32 会让负数回绕，比较结果完全错乱（这是 Paeth 最常见的写错点）。 平局规则：pa 与 pb/pc 相等时优先 a，pb 与 pc 相等时优先 b。
#### `ChannelCount`（方法）

```cpp
inline UInt32 ChannelCount(PngColorType type) noexcept
```

颜色类型对应的通道数（调色板按 1 个索引样本计）。

- 参数 `type`：待求通道数的颜色类型，取值已由 IHDR 校验过。
- 返回：灰度 1、RGB 3、调色板 1、灰度+alpha 2、RGBA 4；未知值返回 0。
#### `ColorTypeName`（方法）

```cpp
inline const char* ColorTypeName(PngColorType type) noexcept
```

颜色类型名，用于 ToText 与错误信息。

- 参数 `type`：待取名字的颜色类型，未知取值会落到 "Unknown"。
- 返回：可读名字；未知取值返回 "Unknown"。
#### `ScaleToByte`（方法）

```cpp
inline UInt8 ScaleToByte(UInt32 sample, UInt8 bitDepth) noexcept
```

把某一位深的样本值线性映射到 8 位。

- 参数 `sample`：原始样本值，范围 0..(2^bitDepth - 1)。
- 参数 `bitDepth`：位深 1/2/4/8/16。
- 返回：8 位值。16 位取高字节（截断），低位直接丢弃。
- 说明：低位深用 `sample * 255 / max` 而不是左移补零：2 位深的最大值 3 左移 6 位只能到 192，全白会变成浅灰；线性映射才能让 3 映射到 255。 16 位取高字节是规范允许的近似（相当于除以 257 再截断），不做舍入 会让 0xFFFF 与 0xFF00 都落到 255，这在"够用就好"的 8 位目标下可接受。
#### `SampleAt`（方法）

```cpp
inline UInt32 SampleAt(const UInt8* row, SizeType index, UInt8 bitDepth) noexcept
```

从一行已还原的扫描线里取第 index 个样本（按位深解包）。

- 参数 `row`：该行像素起点（不含过滤器字节）。
- 参数 `index`：样本序号，0 起，按通道顺序排列。
- 参数 `bitDepth`：位深 1/2/4/8/16。
- 返回：原始样本值：8 位返回 0..255，16 位返回 0..65535，低位深返回未缩放的原始值。
- 说明：低位深按"高位在前"打包：第 0 个样本占首字节的最高 bitDepth 位。 16 位按大端存放（PNG 所有多字节整数都是网络序），这一点和第 6 个字节 之后的数据混在一起时极易写反，写反的表现是整张图偏色但不崩。
#### `IsBitDepthValid`（方法）

```cpp
inline bool IsBitDepthValid(PngColorType type, UInt8 bitDepth) noexcept
```

IHDR 声明的位深是否与颜色类型匹配（规范第 11.2.2 节的组合表）。

- 参数 `type`：IHDR 里声明的颜色类型。
- 参数 `bitDepth`：IHDR 里声明的位深，取值只能是 1/2/4/8/16。
- 返回：组合合法时返回 true。
- 说明：合法组合只有：灰度 1/2/4/8/16、RGB 8/16、调色板 1/2/4/8、GA 8/16、RGBA 8/16。 校验它的意义在于：行字节数完全由 (宽 × 通道 × 位深) 推出，一个非法位深 会让后续所有偏移都错位，最终表现是"解出来了但图像斜着花"，比直接报错 难排查得多。
#### `LevelFromInt`（方法）

```cpp
inline Compression::DeflateLevel LevelFromInt(Int32 level) noexcept
```

把 0..9 的压缩等级映射到本库 DEFLATE 的枚举档位。

- 参数 `level`：压缩等级，超出 0..9 时按端点夹取。
- 返回：对应的 DeflateLevel。
- 说明：0 走 Store（不压缩，只加块头），1..3 走 Fast，4..7 走 Default，8..9 走 Best。 夹取而不是报错：等级只是性能提示，调用方传了 12 也应该是"尽力压缩" 而不是让整张图存不下来。
#### `PngInfo`（类型）

```cpp
struct PngInfo final {
```

IHDR 的解析结果：尺寸、位深、颜色类型、是否隔行。

- 说明：只描述文件头声明的内容，不保证后续数据真的能解出来；要确认可解码请用 `PngDecoder::Decode`。默认值（0x0、8 位、RGBA、非隔行）对应本库 编码器的输出，也是"空信息"最不意外的形态。
#### `PngInfo::Width`（字段）

```cpp
UInt32 Width
```

宽（像素），规范要求 1..2^31-1。

#### `PngInfo::Height`（字段）

```cpp
UInt32 Height
```

高（像素），规范要求 1..2^31-1。

#### `PngInfo::BitDepth`（字段）

```cpp
UInt8 BitDepth = 8
```

每通道位深：1/2/4/8/16，与颜色类型的合法组合见 IsBitDepthValid。

#### `PngInfo::ColorType`（字段）

```cpp
PngColorType ColorType = PngColorType::Rgba
```

颜色类型，决定通道数与 PLTE/tRNS 是否允许出现。

#### `PngInfo::Interlaced`（字段）

```cpp
bool Interlaced = false
```

true 表示文件采用 Adam7 七遍扫描线存储。

#### `PngInfo::ChannelCount`（方法）

```cpp
UInt32 ChannelCount() const noexcept
```

每个像素的通道数（调色板按 1 个索引样本计）。

- 返回：灰度 1、RGB 3、调色板 1、灰度+alpha 2、RGBA 4；未知类型返回 0。
#### `PngInfo::ToText`（方法）

```cpp
String ToText() const
```

生成便于日志输出的单行描述，字段依次为宽、高、位深、颜色类型、隔行状态。

- 返回：形如 `1920x1080, 8-bit, RGBA, non-interlaced` 的字符串。
#### `PngDecodeOptions`（类型）

```cpp
struct PngDecodeOptions final {
```

PNG 解码的可选色彩处理策略；默认保持文件样本字节原样。

- 说明：gAMA 校正只在请求时执行，并把 PNG 声明的图像 gamma 映射到标准输出 gamma 0.45455；alpha 通道不作 gamma 变换。sRGB/iCCP 色彩管理不在本选项范围内，且优先级高于 gAMA。
#### `PngDecodeOptions::ApplyGammaCorrection`（字段）

```cpp
bool ApplyGammaCorrection = false
```

是否应用 gAMA 校正；false 时行为与原解码器完全一致。

#### `RgbaImage`（类型）

```cpp
class RgbaImage final {
```

行主序的 8 位 RGBA 图像：宽、高、以及长度为 width*height*4 的连续缓冲。

- 说明：之所以不复用 `Image<UInt32>` 之类的既有类型： 1. ImageBuffer.h 整体被 ASL_ENABLE_DRAWING 包住，默认关闭时该类型不存在， PNG 编解码不该跟着 Drawing 门类的开关一起消失； 2. Image<T> 是每像素一个 T 的单通道容器，装 RGBA 要么用 UInt32 打包 （与 PNG 的字节序约定纠缠，容易在 alpha 位置写反），要么扩成多通道模板 （改动的是另一个文件的公共 API，本次不允许）； 3. 解码器直接产出字节流，与 PNG 的"每像素 4 字节、R/G/B/A 顺序"一一对应， 零转换、零假设，对接任何外部图形 API 时只需一次内存拷贝。 需要落到 Drawing 的容器时，用 MapToArgb / MapToGray 显式搬运。
#### `RgbaImage::Width`（字段）

```cpp
UInt32 Width
```

宽（像素数）；与 Height 一起决定 Pixels 的字节数。

#### `RgbaImage::Height`（字段）

```cpp
UInt32 Height
```

高（像素数）；与 Width 一起决定 Pixels 的字节数。

#### `RgbaImage::Pixels`（字段）

```cpp
Collections::List<UInt8> Pixels
```

像素字节，长度恒为 Width*Height*4，顺序为 R,G,B,A。

#### `RgbaImage::Create`（方法）

```cpp
bool Create(UInt32 imageWidth, UInt32 imageHeight)
```

重新分配为指定尺寸并把所有字节清零（等价于全透明黑）。

- 参数 `imageWidth`：宽，0 表示空图。
- 参数 `imageHeight`：高，0 表示空图。
- 返回：尺寸非零且分配成功时返回 true；宽或高为 0 时清空并返回 false。
#### `RgbaImage::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否没有像素（宽或高为 0，或缓冲长度与尺寸不符）。

- 返回：不能安全按 (x, y) 寻址时返回 true。
#### `RgbaImage::Row`（方法）

```cpp
UInt8* Row(UInt32 y) noexcept
```

取第 y 行的首地址（可写）。

- 参数 `y`：行下标，调用方保证小于 Height。
- 返回：该行第一个像素的 R 通道地址；空图返回 nullptr。
#### `RgbaImage::Row`（方法）

```cpp
const UInt8* Row(UInt32 y) const noexcept
```

取第 y 行的首地址（只读）。

- 参数 `y`：行下标，调用方保证小于 Height。
- 返回：该行第一个像素的 R 通道地址；空图返回 nullptr。
#### `PngDecoder`（类型）

```cpp
class PngDecoder final {
```

PNG 解码器：把文件字节还原成行主序 RGBA8，不做任何隐式色彩变换。

- 说明：所有函数都是静态的、无状态、线程安全（只在栈和输出容器上工作）。 输入按"不可信字节流"对待：每个长度字段先与剩余字节数比较再使用， 解压时给 zlib 一个等于"按 IHDR 算出的应有长度"的上限，从而同时挡住 越界读与解压炸弹。
#### `PngDecoder::PngDecoder`（方法）

```cpp
PngDecoder()
```

禁用实例化：解码过程不持有跨调用的状态。

#### `PngDecoder::ReadInfo`（方法）

```cpp
static bool ReadInfo(const UInt8* data, SizeType size, PngInfo& out, String& error)
```

只解析 IHDR 与必要的前置校验，不解压 IDAT（用于快速探测尺寸）。

- 参数 `data`：指向完整文件缓冲的首字节，签名必须位于该位置。
- 参数 `size`：文件缓冲的字节数，chunk 读取一律以此为界。
- 参数 `out`：成功时填入 IHDR 内容；失败时恢复为默认值。
- 参数 `error`：失败原因；成功时被清空。
- 返回：签名正确、首个 chunk 是合法 IHDR 且其 CRC 通过时返回 true。
- 说明：只走一遍 chunk 头链，遇到 IDAT 立刻停：探测尺寸不需要解压，也就不该 为一张 100 MB 的图付出解压代价。但"能读出信息"不等于"能解码"—— 后面的 PLTE 缺失、IDAT 截断、过滤器非法都还要靠 Decode 才能发现。
#### `PngDecoder::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, PngInfo& info, Collections::List<UInt8>& rgba, String& error, const PngDecodeOptions& options = PngDecodeOptions{})
```

解码为 8 位 RGBA：行主序，每像素 4 字节，顺序 R,G,B,A。

- 参数 `data`：指向完整文件缓冲的首字节，必须先匹配 8 字节签名。
- 参数 `size`：文件缓冲字节数，越界读取一律按"被截断"拒绝。
- 参数 `info`：成功时填入 IHDR 内容；失败时恢复为默认值。
- 参数 `rgba`：输出缓冲，成功时长度恰为 width*height*4；失败时被清空。
- 参数 `error`：失败原因（含具体 chunk 名或坐标）；成功时被清空。
- 参数 `options`：可选 gAMA 校正；默认选项保持既有像素字节值。
- 返回：整条流水线（签名、chunk 链、PLTE/tRNS、zlib、过滤器、展开）全部通过时返回 true。
- 说明：处理顺序与失败点： 1. 签名与 chunk 链（含每块 CRC）； 2. IHDR：尺寸上限、位深与颜色类型组合、压缩/过滤/隔行字段； 3. PLTE / tRNS 的存在性与长度（调色板图缺 PLTE 直接拒绝）； 4. 拼接全部 IDAT 作为一条 zlib 流解压 —— zlib 的 Adler-32 会覆盖 全部解压结果，因此 IDAT 里任何一个字节被改写都会在这里失败； 5. 解压长度必须**恰好**等于非交错行或七个 Adam7 pass 的扫描线总长； 6. 每个 pass 独立去过滤（pass 边界重置上行历史），再按网格散布到 RGBA8； 7. 展开颜色样本（16 位取高字节、低位深线性映射、调色板查表），可选 gAMA。 调色板索引越界按错误处理而不是夹取到黑色：索引越界说明 PLTE 与 IDAT 不匹配，静默产出"少数像素变黑"的图比失败更难发现。
#### `PngEncoder`（类型）

```cpp
class PngEncoder final {
```

PNG 编码器：从行主序 RGBA8 生成合法的 PNG 字节流。

- 说明：输出固定为 8 位 RGBA（颜色类型 6、非隔行），因此解码端只需要一条路径。 全部 chunk 都带正确的 CRC32；IDAT 超过 1 MiB 时按 1 MiB 拆块，小于等于 1 MiB 时只有一个 IDAT。
#### `PngEncoder::FilterStrategy`（类型）

```cpp
enum class FilterStrategy : UInt8 {
```

逐行过滤器策略。

#### `PngEncoder::None`（枚举值）

```cpp
None = 0
```

每行都用 None（过滤器 0）：输出体积最大，但压缩前不做任何计算，最快。

#### `PngEncoder::Paeth`（枚举值）

```cpp
Paeth = 1
```

每行都用 Paeth（过滤器 4）：对照片与渐变通常最省字节，固定开销也固定。

#### `PngEncoder::Adaptive`（枚举值）

```cpp
Adaptive = 2
```

逐行在五种过滤器里选"绝对值和最小"的那个：压缩率最好，代价是每行多算四遍。

#### `PngEncoder::PngEncoder`（方法）

```cpp
PngEncoder()
```

禁用实例化：编码过程不持有跨调用的状态。

#### `PngEncoder::EncodeRgba8`（方法）

```cpp
static bool EncodeRgba8(const UInt8* rgba, UInt32 width, UInt32 height, Collections::List<UInt8>& out, Int32 compressionLevel, String& error)
```

用自适应过滤策略编码 RGBA8。

- 参数 `rgba`：输入像素，长度必须为 width*height*4，顺序 R,G,B,A。
- 参数 `width`：宽，1..2^31-1。
- 参数 `height`：高，1..2^31-1。
- 参数 `out`：输出容器；成功时被覆写为完整 PNG 文件字节。
- 参数 `compressionLevel`：zlib 压缩等级 0..9，超出按端点夹取；默认 6。
- 参数 `error`：失败原因；成功时被清空。
- 返回：参数合法且 zlib 压缩成功时返回 true。
#### `PngEncoder::EncodeRgba8`（方法）

```cpp
static bool EncodeRgba8(const UInt8* rgba, UInt32 width, UInt32 height, Collections::List<UInt8>& out, FilterStrategy strategy, Int32 compressionLevel, String& error)
```

用指定过滤策略编码 RGBA8。

- 参数 `rgba`：输入像素，长度必须为 width*height*4，顺序 R,G,B,A。
- 参数 `width`：宽，1..2^31-1。
- 参数 `height`：高，1..2^31-1。
- 参数 `out`：输出容器；成功时被覆写为完整 PNG 文件字节。
- 参数 `strategy`：逐行过滤器策略。
- 参数 `compressionLevel`：zlib 压缩等级 0..9，超出按端点夹取。
- 参数 `error`：失败原因；成功时被清空。
- 返回：参数合法且 zlib 压缩成功时返回 true。
- 说明：过滤只影响压缩率，不影响可解性：任何标准解码器都会按行首的过滤器 编号还原，所以三种策略产生的文件在语义上完全等价。
#### `PngFile`（类型）

```cpp
class PngFile final {
```

把 PNG 编解码接到整文件读写上（内部走 `IO::File`）。

- 说明：刻意不在这里做流式或 mmap：PNG 的 IDAT 需要先拼齐全量再解压，逐块读文件 并不能省下内存，反而多一层状态机。真要处理超大图，应该走"分块解码 + 增量输出"的专用接口，而不是在这个便捷层里塞半成品。
#### `PngFile::PngFile`（方法）

```cpp
PngFile()
```

禁用实例化：只有两个静态函数。

#### `PngFile::Load`（方法）

```cpp
static bool Load(const String& path, PngInfo& info, Collections::List<UInt8>& rgba, String& error)
```

读取并解码一个 PNG 文件。

- 参数 `path`：文件路径（UTF-8）。
- 参数 `info`：成功时填入 IHDR 内容；失败时恢复为默认值。
- 参数 `rgba`：成功时为 width*height*4 字节的 RGBA8；失败时被清空。
- 参数 `error`：失败原因，包含路径或 chunk 级细节；成功时被清空。
- 返回：文件可读且内容可解码时返回 true。
- 说明：文件读失败与解码失败被区分开（错误信息前缀不同），因为两者的处理方式 完全不同：前者是路径/权限问题，后者要么换实现要么放弃这张图。
#### `PngFile::Save`（方法）

```cpp
static bool Save(const String& path, const UInt8* rgba, UInt32 width, UInt32 height, Int32 compressionLevel, String& error)
```

把 RGBA8 编码并写入文件（覆盖已存在的内容）。

- 参数 `path`：目标路径（UTF-8），目录必须已存在。
- 参数 `rgba`：输入像素，长度必须为 width*height*4。
- 参数 `width`：宽（像素数），为 0 时编码阶段直接失败。
- 参数 `height`：高（像素数），为 0 时编码阶段直接失败。
- 参数 `compressionLevel`：zlib 压缩等级 0..9，超出按端点夹取。
- 参数 `error`：失败原因；成功时被清空。
- 返回：编码成功且全部字节落盘时返回 true。
- 说明：先完整编码到内存再写文件：这样写失败时不会留下半截 PNG（那比完全不写 更糟，因为下游会把它当成"文件损坏"）。需要原子写请叠加 IO::AtomicFile。
## ASL/Imaging/Processing.h

#### `BorderMode`（类型）

```cpp
enum class BorderMode : UInt8 {
```

边界外像素的取值策略。

#### `Zero`（枚举值）

```cpp
Zero = 0
```

越界按 0 处理（图像外是黑色）。

#### `Replicate`（枚举值）

```cpp
Replicate
```

越界复制最近的边缘像素（OpenCV 的 BORDER_REPLICATE）。

#### `Reflect`（枚举值）

```cpp
Reflect
```

越界按边缘镜像（OpenCV 的 BORDER_REFLECT）。

#### `InterpolationMode`（类型）

```cpp
enum class InterpolationMode : UInt8 {
```

缩放插值方式。

#### `Nearest`（枚举值）

```cpp
Nearest = 0
```

最近邻，最快，放大有锯齿。

#### `Bilinear`（枚举值）

```cpp
Bilinear
```

双线性，平滑但会轻微模糊。

#### `Area`（枚举值）

```cpp
Area
```

面积平均，缩小时抗混叠效果最好。

#### `BorderIndex`（方法）

```cpp
inline SizeType BorderIndex(Int64 index, SizeType length, BorderMode mode)
```

把可能越界的下标按策略映射到 [0, length)。

- 参数 `index`：原始下标，可为负。
- 参数 `length`：该维长度，必须大于 0。
- 参数 `mode`：边界策略。
- 返回：合法下标。
#### `Sample`（方法）

```cpp
inline Float64 Sample(const GrayImage& image, Int64 x, Int64 y, BorderMode mode)
```

取像素，越界按策略处理。

- 参数 `image`：源图。
- 参数 `x`：列下标，可为越界值。
- 参数 `y`：行下标，可为越界值。
- 参数 `mode`：边界策略。
- 返回：像素值；Zero 策略下越界返回 0。
#### `Saturate`（方法）

```cpp
inline UInt8 Saturate(Float64 value)
```

把浮点结果四舍五入并夹到 [0, 255]。

- 参数 `value`：浮点值。
- 返回：8 位像素。
#### `Resize`（方法）

```cpp
inline GrayImage Resize(const GrayImage& source, SizeType newWidth, SizeType newHeight, InterpolationMode mode)
```

缩放图像。

- 参数 `source`：源图。
- 参数 `newWidth`：目标宽，必须大于 0。
- 参数 `newHeight`：目标高，必须大于 0。
- 参数 `mode`：插值方式。
- 返回：缩放结果；参数非法时返回空图。
#### `Convolve`（方法）

```cpp
inline GrayImage Convolve(const GrayImage& source, const Float64* kernel, SizeType size, BorderMode mode, bool normalize = false)
```

通用二维卷积。

- 参数 `source`：源图。
- 参数 `kernel`：行优先的 size×size 卷积核。
- 参数 `size`：核边长，必须是大于 0 的奇数。
- 参数 `mode`：边界策略。
- 参数 `normalize`：是否按核元素和归一化（边缘检测核必须传 false）。
- 返回：卷积结果；参数非法时返回空图。
#### `ConvolveSeparable`（方法）

```cpp
inline GrayImage ConvolveSeparable(const GrayImage& source, const Float64* kernel, SizeType size, BorderMode mode, bool normalize = true)
```

可分离卷积：先横向再用同一长度的纵向核卷积。

- 参数 `source`：源图。
- 参数 `kernel`：长度为 size 的一维核（横纵共用）。
- 参数 `size`：核长度，必须是大于 0 的奇数。
- 参数 `mode`：边界策略。
- 参数 `normalize`：是否按核元素和归一化。
- 返回：卷积结果；参数非法时返回空图。
#### `BoxBlur`（方法）

```cpp
inline GrayImage BoxBlur(const GrayImage& source, SizeType radius, BorderMode mode = BorderMode::Replicate)
```

盒式模糊（均值滤波）。

- 参数 `source`：源图。
- 参数 `radius`：半径，窗口边长为 2*radius+1；0 表示原图。
- 参数 `mode`：边界策略。
- 返回：模糊结果。
#### `GaussianKernel`（方法）

```cpp
inline std::vector<Float64> GaussianKernel(Float64 sigma, Int32 radius = 0)
```

生成归一化的高斯一维核。

- 参数 `sigma`：标准差，必须大于 0。
- 参数 `radius`：输出半径（核长度为 2*radius+1）；小于 1 时按 3σ 自动取值。
- 返回：核系数，和为 1；sigma 非法时返回空。
#### `GaussianBlur`（方法）

```cpp
inline GrayImage GaussianBlur(const GrayImage& source, Float64 sigma, BorderMode mode = BorderMode::Replicate)
```

高斯模糊（可分离实现）。

- 参数 `source`：源图。
- 参数 `sigma`：标准差，必须大于 0。
- 参数 `mode`：边界策略。
- 返回：模糊结果；sigma 非法时返回原图。
#### `MedianBlur`（方法）

```cpp
inline GrayImage MedianBlur(const GrayImage& source, SizeType radius, BorderMode mode = BorderMode::Replicate)
```

中值滤波（对椒盐噪声最有效）。

- 参数 `source`：源图。
- 参数 `radius`：半径，窗口边长为 2*radius+1；0 表示原图。
- 参数 `mode`：边界策略。
- 返回：滤波结果。
#### `Sobel`（方法）

```cpp
inline void Sobel(const GrayImage& source, FloatImage& gradientX, FloatImage& gradientY, BorderMode mode = BorderMode::Replicate)
```

Sobel 梯度（3×3，未归一化，结果可为负）。

- 参数 `source`：源图。
- 参数 `gradientX`：水平梯度输出。
- 参数 `gradientY`：垂直梯度输出。
- 参数 `mode`：边界策略。
#### `Scharr`（方法）

```cpp
inline void Scharr(const GrayImage& source, FloatImage& gradientX, FloatImage& gradientY, BorderMode mode = BorderMode::Replicate)
```

Scharr 梯度（3×3，比 Sobel 更精确的旋转对称近似）。

- 参数 `source`：源图。
- 参数 `gradientX`：水平梯度输出。
- 参数 `gradientY`：垂直梯度输出。
- 参数 `mode`：边界策略。
#### `GradientMagnitude`（方法）

```cpp
inline GrayImage GradientMagnitude(const FloatImage& gradientX, const FloatImage& gradientY)
```

梯度幅值图（`sqrt(gx² + gy²)`，夹到 0..255）。

- 参数 `gradientX`：水平梯度。
- 参数 `gradientY`：垂直梯度。
- 返回：幅值图；尺寸不一致时返回空图。
#### `SobelMagnitude`（方法）

```cpp
inline GrayImage SobelMagnitude(const GrayImage& source, BorderMode mode = BorderMode::Replicate)
```

Sobel 梯度幅值（一步得到结果）。

- 参数 `source`：源图。
- 参数 `mode`：边界策略。
- 返回：幅值图。
#### `Threshold`（方法）

```cpp
inline GrayImage Threshold(const GrayImage& source, UInt8 threshold, bool invert = false)
```

全局二值化（严格大于阈值判为前景，与 OpenCV 的 THRESH_BINARY 一致）。

- 参数 `source`：源图。
- 参数 `threshold`：阈值：大于该值的像素置 255，其余置 0。
- 参数 `invert`：是否反转（不大于阈值置 255）。
- 返回：二值图。
#### `OtsuThreshold`（方法）

```cpp
inline UInt8 OtsuThreshold(const GrayImage& source)
```

Otsu 自动阈值（最大化类间方差）。

- 参数 `source`：源图。
- 返回：阈值（0..255）；空图返回 0。
#### `ThresholdOtsu`（方法）

```cpp
inline GrayImage ThresholdOtsu(const GrayImage& source, bool invert = false)
```

用 Otsu 阈值做二值化。

- 参数 `source`：源图。
- 参数 `invert`：是否反转。
- 返回：二值图。
#### `Integral`（方法）

```cpp
inline Image<UInt64> Integral(const GrayImage& source)
```

积分图（求和面积表），尺寸为 (width+1)×(height+1)，首行首列为 0。

- 参数 `source`：源图。
- 返回：积分图；空图返回空。
#### `IntegralSum`（方法）

```cpp
inline UInt64 IntegralSum(const Image<UInt64>& integral, SizeType left, SizeType top, SizeType right, SizeType bottom)
```

用积分图求任意矩形内的像素和（矩形按左闭右开）。

- 参数 `integral`：`Integral` 的结果。
- 参数 `left`：左边界（含）。
- 参数 `top`：上边界（含）。
- 参数 `right`：右边界（不含）。
- 参数 `bottom`：下边界（不含）。
- 返回：矩形内像素和；参数越界时按积分图边界裁剪。
#### `AdaptiveThresholdMean`（方法）

```cpp
inline GrayImage AdaptiveThresholdMean(const GrayImage& source, SizeType blockSize, Int32 constant, bool invert = false)
```

自适应均值阈值：像素低于「邻域均值 - 常数」时判为前景。

- 参数 `source`：源图。
- 参数 `blockSize`：邻域边长，必须为正奇数（偶数会向下取奇）。
- 参数 `constant`：常数偏移，越大越少像素被判为前景。
- 参数 `invert`：是否反转输出。
- 返回：二值图；参数非法时返回空图。
#### `Histogram`（方法）

```cpp
inline Collections::List<SizeType> Histogram(const GrayImage& source)
```

直方图（256 bin）。

- 参数 `source`：源图。
- 返回：每个灰度级的像素数；空图返回全 0。
#### `EqualizeHist`（方法）

```cpp
inline GrayImage EqualizeHist(const GrayImage& source)
```

直方图均衡化（提升低对比度图像的可用动态范围）。

- 参数 `source`：源图。
- 返回：均衡化结果；空图返回空。
#### `Normalize`（方法）

```cpp
inline GrayImage Normalize(const GrayImage& source, UInt8 low = 0, UInt8 high = 255)
```

线性拉伸到指定区间（按当前最小/最大值映射）。

- 参数 `source`：源图。
- 参数 `low`：目标下界。
- 参数 `high`：目标上界。
- 返回：拉伸结果；图像完全平坦时返回原图。
#### `MinFilter`（方法）

```cpp
inline GrayImage MinFilter(const GrayImage& source, SizeType radius)
```

方形结构元的极小值滤波，等价于腐蚀。

- 参数 `source`：源图。
- 参数 `radius`：半径；0 表示原图。
- 返回：滤波结果。
#### `MaxFilter`（方法）

```cpp
inline GrayImage MaxFilter(const GrayImage& source, SizeType radius)
```

方形结构元的极大值滤波，等价于膨胀。

- 参数 `source`：源图。
- 参数 `radius`：半径；0 表示原图。
- 返回：滤波结果。
#### `Erode`（方法）

```cpp
inline GrayImage Erode(const GrayImage& source, SizeType radius = 1)
```

腐蚀（默认 3×3 方形结构元）。

- 参数 `source`：源图。
- 参数 `radius`：半径；0 表示原图。
- 返回：腐蚀结果。
#### `Dilate`（方法）

```cpp
inline GrayImage Dilate(const GrayImage& source, SizeType radius = 1)
```

膨胀（默认 3×3 方形结构元）。

- 参数 `source`：源图。
- 参数 `radius`：半径；0 表示原图。
- 返回：膨胀结果。
#### `Erode`（方法）

```cpp
inline GrayImage Erode(const GrayImage& source, const GrayImage& kernel)
```

用任意结构元腐蚀（核非零处视为邻域）。

- 参数 `source`：源图。
- 参数 `kernel`：结构元，非零元素参与取极小。
- 返回：腐蚀结果；结构元为空时返回原图。
#### `Dilate`（方法）

```cpp
inline GrayImage Dilate(const GrayImage& source, const GrayImage& kernel)
```

用任意结构元膨胀（核非零处视为邻域）。

- 参数 `source`：源图。
- 参数 `kernel`：结构元，非零元素参与取极大。
- 返回：膨胀结果；结构元为空时返回原图。
#### `Open`（方法）

```cpp
inline GrayImage Open(const GrayImage& source, SizeType radius = 1)
```

开运算（先腐蚀后膨胀），去掉小亮点。

- 参数 `source`：源图。
- 参数 `radius`：半径。
- 返回：开运算结果。
#### `Close`（方法）

```cpp
inline GrayImage Close(const GrayImage& source, SizeType radius = 1)
```

闭运算（先膨胀后腐蚀），填掉小孔洞。

- 参数 `source`：源图。
- 参数 `radius`：半径。
- 返回：闭运算结果。
#### `Canny`（方法）

```cpp
inline GrayImage Canny(const GrayImage& source, Float64 lowThreshold, Float64 highThreshold, Float64 sigma = 1.4)
```

Canny 边缘检测（高斯平滑 + Sobel + 非极大抑制 + 双阈值滞后）。

- 参数 `source`：源图。
- 参数 `lowThreshold`：弱边缘阈值（作用于梯度幅值）。
- 参数 `highThreshold`：强边缘阈值。
- 参数 `sigma`：平滑用的高斯标准差。
- 返回：边缘图（0 或 255）；阈值倒置时自动交换。
#### `FlipHorizontal`（方法）

```cpp
inline GrayImage FlipHorizontal(const GrayImage& source)
```

水平翻转（左右镜像）。

- 参数 `source`：源图。
- 返回：翻转结果。
#### `FlipVertical`（方法）

```cpp
inline GrayImage FlipVertical(const GrayImage& source)
```

垂直翻转（上下镜像）。

- 参数 `source`：源图。
- 返回：翻转结果。
#### `Transpose`（方法）

```cpp
inline GrayImage Transpose(const GrayImage& source)
```

转置（宽高互换）。

- 参数 `source`：源图。
- 返回：转置结果。
#### `Rotate90`（方法）

```cpp
inline GrayImage Rotate90(const GrayImage& source, Int32 times)
```

顺时针旋转 90° 的整数倍。

- 参数 `source`：源图。
- 参数 `times`：旋转次数，按 90° 为单位取模 4。
- 返回：旋转结果。
#### `Crop`（方法）

```cpp
inline GrayImage Crop(const GrayImage& source, SizeType left, SizeType top, SizeType width, SizeType height)
```

裁剪矩形区域（右/下边界以图像边界为限）。

- 参数 `source`：源图。
- 参数 `left`：左边界（含）。
- 参数 `top`：上边界（含）。
- 参数 `width`：宽。
- 参数 `height`：高。
- 返回：裁剪结果；区域为空时返回空图。
#### `MinMax`（方法）

```cpp
inline bool MinMax(const GrayImage& source, UInt8& minimum, UInt8& maximum)
```

同时求最小与最大像素值。

- 参数 `source`：源图。
- 参数 `minimum`：最小值的输出。
- 参数 `maximum`：最大值的输出。
- 返回：源图非空时 true；空图时不修改输出并返回 false。
#### `Mean`（方法）

```cpp
inline Float64 Mean(const GrayImage& source)
```

像素均值。

- 参数 `source`：源图。
- 返回：算术平均；空图返回 0。
## ASL/Imaging/Qoi.h

#### `QoiImage`（类型）

```cpp
struct QoiImage final {
```

QOI 图像（RGBA 8 位）。

#### `QoiImage::Width`（字段）

```cpp
UInt32 Width
```

宽度。

#### `QoiImage::Height`（字段）

```cpp
UInt32 Height
```

高度。

#### `QoiImage::Channels`（字段）

```cpp
UInt8 Channels = 4
```

原始通道数（3 或 4）。

#### `QoiImage::ColorSpace`（字段）

```cpp
UInt8 ColorSpace
```

色彩空间（0 sRGB，1 linear）。

#### `QoiImage::Pixels`（字段）

```cpp
std::vector<UInt8> Pixels
```

RGBA 像素（宽×高×4）。

#### `QoiCodec`（类型）

```cpp
class QoiCodec final {
```

QOI 编解码器。

#### `QoiCodec::MaximumPixels`（字段）

```cpp
static constexpr UInt32 MaximumPixels = 1u << 28
```

最大像素数。

#### `QoiCodec::QoiCodec`（方法）

```cpp
QoiCodec()
```

构造 `QoiCodec`：按参数初始化实例。

#### `QoiCodec::Encode`（方法）

```cpp
static bool Encode(const QoiImage& image, std::vector<UInt8>& output)
```

编码为 QOI 字节流。

#### `QoiCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, QoiImage& image)
```

解码 QOI 字节流。

#### `QoiCodec::Decode`（方法）

```cpp
static bool Decode(const std::vector<UInt8>& bytes, QoiImage& image)
```

vector 版本。

## ASL/Imaging/RgbHexFormat.h

#### `RgbHexFormat`（类型）

```cpp
class RgbHexFormat final {
```

RGB 十六进制颜色格式化。

#### `RgbHexFormat::RgbHexFormat`（方法）

```cpp
RgbHexFormat()
```

静态类，禁止实例化。

#### `RgbHexFormat::Format`（方法）

```cpp
static String Format(UInt8 r, UInt8 g, UInt8 b) noexcept
```

格式化为带前导 # 的小写 6 位十六进制颜色。

- 参数 `r`：红通道。
- 参数 `g`：绿通道。
- 参数 `b`：蓝通道。
- 返回：颜色文本。
#### `RgbHexFormat::FormatPacked`（方法）

```cpp
static String FormatPacked(UInt32 rgb) noexcept
```

格式化 0xRRGGBB 打包颜色。

- 参数 `rgb`：打包颜色值。
- 返回：颜色文本。
#### `RgbHexFormat::EqualsPacked`（方法）

```cpp
static bool EqualsPacked(UInt32 rgb, StringView text) noexcept
```

判定打包颜色与文本颜色是否一致。

- 参数 `rgb`：打包颜色。
- 参数 `text`：颜色文本。
- 返回：一致返回 true。
#### `RgbHexFormat::Monochrome`（方法）

```cpp
static String Monochrome(UInt8 level) noexcept
```

生成灰度颜色文本。

- 参数 `level`：灰度级别。
- 返回：颜色文本。
## ASL/Imaging/RgbHexParse.h

#### `RgbHexParse`（类型）

```cpp
class RgbHexParse final {
```

RGB 十六进制颜色解析。

#### `RgbHexParse::RgbHexParse`（方法）

```cpp
RgbHexParse()
```

静态类，禁止实例化。

#### `RgbHexParse::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt8& r, UInt8& g, UInt8& b) noexcept
```

解析 6 位十六进制 RGB 文本（可带前导 #）。

- 参数 `text`：输入文本。
- 参数 `r`：输出红通道。
- 参数 `g`：输出绿通道。
- 参数 `b`：输出蓝通道。
- 返回：解析成功返回 true。
#### `RgbHexParse::ToPacked`（方法）

```cpp
static UInt32 ToPacked(StringView text) noexcept
```

解析并打包为 0xRRGGBB；失败返回 0。

- 参数 `text`：输入文本。
- 返回：打包颜色值。
#### `RgbHexParse::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判定文本是否为合法 6 位 RGB 十六进制颜色。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
#### `RgbHexParse::Normalize`（方法）

```cpp
static String Normalize(StringView text) noexcept
```

规范化为带 # 的小写 6 位颜色文本；非法返回空串。

- 参数 `text`：输入文本。
- 返回：规范化文本。
## ASL/Imaging/Segmentation.h

#### `OtsuMultiThreshold`（方法）

```cpp
inline Collections::List<UInt8> OtsuMultiThreshold(const GrayImage& source, SizeType classes)
```

多阈值 Otsu：把灰度分成 段。

- 参数 `source`：源图。
- 参数 `classes`：段数，至少为 2。
- 返回：classes-1 个阈值（升序）；无法分段时返回空列表。
#### `ThresholdMultiOtsu`（方法）

```cpp
inline GrayImage ThresholdMultiOtsu(const GrayImage& source, const Collections::List<UInt8>& thresholds)
```

按多阈值给像素打上分段标签。

- 参数 `source`：源图。
- 参数 `thresholds`：升序阈值表（`OtsuMultiThreshold` 的输出）。
- 返回：标签图（0 表示最暗一段，依次递增）；阈值为空时返回空图。
#### `BackProject`（方法）

```cpp
inline GrayImage BackProject(const GrayImage& source, const Collections::List<SizeType>& histogram, bool normalize = true)
```

直方图反向投影：用目标直方图给每个像素打分。

- 参数 `source`：源图。
- 参数 `histogram`：256 bin 的直方图（通常来自目标区域）。
- 参数 `normalize`：是否按直方图峰值归一化到 255。
- 返回：概率图；直方图长度不为 256 时返回空图。
#### `AdaptiveThresholdGaussian`（方法）

```cpp
inline GrayImage AdaptiveThresholdGaussian(const GrayImage& source, SizeType blockSize, Int32 constant, bool invert = false)
```

高斯加权的自适应阈值（局部均值由高斯核给出）。

- 参数 `source`：源图。
- 参数 `blockSize`：邻域边长，偶数会向下取奇。
- 参数 `constant`：常数偏移，越大前景越少。
- 参数 `invert`：是否反转输出。
- 返回：二值图；参数非法时返回空图。
#### `Clahe`（方法）

```cpp
inline GrayImage Clahe(const GrayImage& source, Float64 clipLimit = 2.0, SizeType tilesX = 8, SizeType tilesY = 8)
```

限制对比度的自适应直方图均衡（CLAHE）。

- 参数 `source`：源图。
- 参数 `clipLimit`：对比度限制倍数，常用 2.0~4.0；越大越接近普通均衡。
- 参数 `tilesX`：水平分块数，至少为 1。
- 参数 `tilesY`：垂直分块数，至少为 1。
- 返回：增强结果；参数非法时返回空图。
## ASL/Imaging/Sgi.h

#### `SgiImage`（类型）

```cpp
struct SgiImage final {
```

解码后的 SGI 图像。

#### `SgiImage::Width`（字段）

```cpp
UInt32 Width
```

宽度（1..65535）。

#### `SgiImage::Height`（字段）

```cpp
UInt32 Height
```

高度（1..65535）。

#### `SgiImage::Channels`（字段）

```cpp
UInt8 Channels
```

通道数（1..4）。

#### `SgiImage::BytesPerChannel`（字段）

```cpp
UInt8 BytesPerChannel = 1
```

每个样本的字节数（1 或 2）。

#### `SgiImage::MinValue`（字段）

```cpp
UInt16 MinValue
```

文件中的最小像素值。

#### `SgiImage::MaxValue`（字段）

```cpp
UInt16 MaxValue
```

文件中的最大像素值。

#### `SgiImage::Name`（字段）

```cpp
std::string Name
```

头部名称（最多 79 字节）。

#### `SgiImage::Pixels`（字段）

```cpp
std::vector<UInt16> Pixels
```

交错样本，长度恰为 宽*高*通道数。

#### `SgiCodec`（类型）

```cpp
class SgiCodec final {
```

SGI 编解码。

#### `SgiCodec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 512
```

头部长度。

#### `SgiCodec::Magic`（字段）

```cpp
static constexpr UInt16 Magic = 0x01DA
```

魔数。

#### `SgiCodec::MaximumSamples`（字段）

```cpp
static constexpr SizeType MaximumSamples = 1u << 26
```

样本总数上限。

#### `SgiCodec::SgiCodec`（方法）

```cpp
SgiCodec()
```

构造 `SgiCodec`：按参数初始化实例。

#### `SgiCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, SgiImage& image)
```

解码一个 SGI 文件。

- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：头部、尺寸与像素数据都合法时返回 true。
#### `SgiCodec::Encode`（方法）

```cpp
static bool Encode(const SgiImage& image, std::vector<UInt8>& output)
```

编码一个 SGI 文件（原样存储）。

- 参数 `image`：图像内容；Pixels 必须与尺寸一致。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸、样本范围与名称长度都合法时返回 true。
## ASL/Imaging/Watershed.h

#### `MakeMarkers`（方法）

```cpp
inline Image<Int32> MakeMarkers( SizeType width, SizeType height, const Collections::List<Corner>& seeds)
```

由种子点构造标记图。

- 参数 `width`：图像宽。
- 参数 `height`：图像高。
- 参数 `seeds`：种子点列表，第 i 个点的标签为 i+1。
- 返回：标记图；越界种子被忽略。
#### `Watershed`（方法）

```cpp
inline Image<Int32> Watershed(const GrayImage& heights, const Image<Int32>& markers)
```

分水岭分割。

- 参数 `heights`：高度图（通常为梯度幅值）。
- 参数 `markers`：初始标记图，正数标签为种子，0 为未标记。
- 返回：标签图；分水岭线为 -1，尺寸不符或空图返回空图像。
## ASL/Imaging/Xmp.h

#### `XmpSignatureLength`（字段）

```cpp
inline constexpr SizeType XmpSignatureLength = 29
```

XMP APP1 负载标识长度：28 字节 URI + 1 字节 NUL（ISO 16684-1 JPEG 映射）。

#### `XmpMaxDepth`（字段）

```cpp
inline constexpr SizeType XmpMaxDepth = 32
```

递归深度上限，仅用于阻断畸形/恶意嵌套导致的栈溢出；正常 XMP 远小于此值。

#### `XmpSpan`（类型）

```cpp
struct XmpSpan final {
```

输入缓冲中的一段字节区间；解析期不拷贝，输出时才物化成 String。

#### `XmpSpan::start`（字段）

```cpp
SizeType start
```

字段 `start`：保存所属类型的状态。

#### `XmpSpan::length`（字段）

```cpp
SizeType length
```

字段 `length`：保存所属类型的状态。

#### `XmpAttribute`（类型）

```cpp
struct XmpAttribute final {
```

开始标签里的一个属性：名字区间与（已去掉引号的）值区间。

#### `XmpAttribute::name`（字段）

```cpp
XmpSpan name
```

字段 `name`：保存所属类型的状态。

#### `XmpAttribute::value`（字段）

```cpp
XmpSpan value
```

字段 `value`：保存所属类型的状态。

#### `XmpPropertyRecord`（类型）

```cpp
struct XmpPropertyRecord final {
```

解析中间产物；XmpMetadata::Property 是它的对外等价表示。

#### `XmpPropertyRecord::QualifiedName`（字段）

```cpp
String QualifiedName
```

字段 `QualifiedName`：保存所属类型的状态。

#### `XmpPropertyRecord::Value`（字段）

```cpp
String Value
```

字段 `Value`：保存所属类型的状态。

#### `IsXmpRangeInside`（方法）

```cpp
inline bool IsXmpRangeInside(SizeType offset, SizeType size, SizeType total) noexcept
```

[offset, offset+size) 是否完整落在 [0, total) 内，且不会因加法溢出而失效。

#### `BytesEqual`（方法）

```cpp
inline bool BytesEqual(const Byte* left, const Byte* right, SizeType count) noexcept
```

逐字节比较，避免为一次签名判断引入 <cstring>。

#### `IsXmlSpace`（方法）

```cpp
inline bool IsXmlSpace(int character) noexcept
```

XML 空白（XML 1.0 §2.3：空格 / 制表 / 回车 / 换行）。

#### `IsNameStart`（方法）

```cpp
inline bool IsNameStart(int character) noexcept
```

限定名首字符：字母 / '_' / ':' 或非 ASCII 字节。

#### `IsNameChar`（方法）

```cpp
inline bool IsNameChar(int character) noexcept
```

限定名后续字符：首字符集合加数字 / '-' / '.'。

#### `LocalNameOf`（方法）

```cpp
inline XmpSpan LocalNameOf(const char* text, XmpSpan name) noexcept
```

取限定名的 local part（最后一个 ':' 之后），用于容忍非 rdf 前缀写法。

#### `SpanEquals`（方法）

```cpp
inline bool SpanEquals(const char* text, XmpSpan span, const char* literal, SizeType literalLength) noexcept
```

区间文本是否与裸字面量相等（字面量不含 NUL）。

#### `SpanStartsWith`（方法）

```cpp
inline bool SpanStartsWith(const char* text, XmpSpan span, const char* prefix, SizeType prefixLength) noexcept
```

区间文本是否以某前缀开头。

#### `IsStructuralAttribute`（方法）

```cpp
inline bool IsStructuralAttribute(const char* text, XmpSpan name) noexcept
```

rdf:Description 上的属性哪些是 RDF/XML 结构性语法、而非 XMP 属性。 xmlns / xmlns:* 是命名空间声明；rdf:* 是 about / ID / parseType / resource 等 语法属性；xml:lang / xml:space 是限定词而不是属性本身。

#### `AppendCodePoint`（方法）

```cpp
inline void AppendCodePoint(String& output, UInt32 codePoint)
```

把 Unicode 码点编码成 UTF-8；非法码点（代理项 / 超范围 / NUL）用 '?' 兜底，保证不崩溃。

#### `DecodeEntities`（方法）

```cpp
inline void DecodeEntities(const char* text, XmpSpan span, String& output)
```

容错实体解码：已知 5 个命名实体与 &#NN; / &#xHH; 字符引用都展开； 未知实体、缺 ';'、非法数字一律保留原文（多余的 '&' 原样留下）， 因为 XMP 只要求"必要解码"，不值得为单个坏实体否决整个属性。

#### `TrimXmlWhitespace`（方法）

```cpp
inline void TrimXmlWhitespace(String& value)
```

去掉元素文本首尾的 XML 空白，避免排版缩进混进属性值。

#### `XmpScanner`（类型）

```cpp
class XmpScanner final {
```

XMP 包的容错扫描器。foundDescription 决定整包是否算解析成功； malformed 记录明确的截断/结构错误，用于让畸形输入返回 false。

#### `XmpScanner::XmpScanner`（方法）

```cpp
XmpScanner(const char* source, SizeType sourceLength, Collections::List<XmpPropertyRecord>& result) : text(source) , length(sourceLength) , output(result)
```

扫描器绑定一段 XMP 文本与输出表。

#### `XmpScanner::ParseTopLevel`（方法）

```cpp
void ParseTopLevel()
```

扫描整个包； 处理指令与文本节点都被跳过。

#### `XmpScanner::Succeeded`（方法）

```cpp
bool Succeeded() const noexcept
```

解析成功条件：至少出现一个 rdf:Description，且没有明确的结构性截断。

#### `ParsePacketText`（方法）

```cpp
inline bool ParsePacketText(const char* text, SizeType length, Collections::List<XmpPropertyRecord>& output)
```

解析一段 XMP 文本（允许 UTF-8 BOM 与前导空白）；输出失败时保持原样。

#### `FindXmpSegment`（方法）

```cpp
inline bool FindXmpSegment(const Byte* jpeg, SizeType length, SizeType& packetOffset, SizeType& packetLength)
```

在整段 JPEG 中定位 XMP APP1 段，输出 NUL 之后的包字节区间。

#### `XmpMetadata`（类型）

```cpp
class XmpMetadata final {
```

只读的 XMP 属性表：一次解析，多次按限定名取值。

- 说明：仅做属性提取，不验证 RDF 图语义（不解析命名空间 URI、不检查 rdf:about、 不展开 rdf:resource、不校验类型限定词）。解析成功后不再持有输入缓冲， 可安全跨线程只读共享，也可立即释放 JPEG 字节。
#### `XmpMetadata::Property`（类型）

```cpp
struct Property final {
```

一个 XMP 属性：限定名保留原始前缀，值是解码后的文本。

#### `XmpMetadata::Property::QualifiedName`（字段）

```cpp
String QualifiedName
```

限定名，如 "dc:title" / "xmp:CreatorTool" / "photoshop:DateCreated"。

#### `XmpMetadata::Property::Value`（字段）

```cpp
String Value
```

属性值；rdf:Bag / rdf:Seq 的成员以 "; " 连接。

#### `XmpMetadata::XmpMetadata`（方法）

```cpp
XmpMetadata()
```

构造空表（0 个属性）。

#### `XmpMetadata::TryParseJpeg`（方法）

```cpp
static bool TryParseJpeg(const Byte* jpeg, SizeType length, XmpMetadata& result)
```

从整段 JPEG 字节里找 APP1 XMP 段并解析；失败时 result 保持原样。

- 参数 `jpeg`：JPEG 文件起始地址（必须以 FF D8 开头）。
- 参数 `length`：文件字节数。
- 参数 `result`：输出：解析成功时被整体替换。
- 返回：找到并成功解析 XMP 返回 true。
#### `XmpMetadata::TryParsePacket`（方法）

```cpp
static bool TryParsePacket(const Byte* data, SizeType length, XmpMetadata& result)
```

直接从 XMP 包字节解析（可带 UTF-8 BOM / 前导空白）；失败时 result 保持原样。

- 参数 `data`：XMP 包字节起始地址。
- 参数 `length`：可用字节数。
- 参数 `result`：输出：解析成功时被整体替换。
- 返回：解析成功返回 true。
#### `XmpMetadata::TryParseText`（方法）

```cpp
static bool TryParseText(StringView xml, XmpMetadata& result)
```

从 UTF-8 文本解析；失败时 result 保持原样。

- 参数 `xml`：XMP 包文本。
- 参数 `result`：输出：解析成功时被整体替换。
- 返回：解析成功返回 true。
#### `XmpMetadata::TryGet`（方法）

```cpp
bool TryGet(const StringView& qualifiedName, String& value) const
```

按限定名读取属性值；未找到时不写 value。

- 参数 `qualifiedName`：限定名，如 "dc:title"。
- 参数 `value`：输出：属性值。
- 返回：属性存在返回 true。
#### `XmpMetadata::Contains`（方法）

```cpp
bool Contains(const StringView& qualifiedName) const
```

判断某个限定名是否被解析到。

- 参数 `qualifiedName`：限定名。
- 返回：存在返回 true。
#### `XmpMetadata::PropertyCount`（方法）

```cpp
SizeType PropertyCount() const noexcept
```

已解析属性总数。

#### `XmpMetadata::Properties`（方法）

```cpp
const Collections::List<Property>& Properties() const noexcept
```

按解析顺序返回全部属性。

#### `XmpMetadata::ToString`（方法）

```cpp
String ToString() const
```

诊断用展示文本："key=value; key2=value2"。

#### `TryParseText`（方法）

```cpp
inline bool XmpMetadata::TryParseText(StringView xml, XmpMetadata& result)
```

函数 `TryParseText`：按参数完成对应操作。

- 参数 `xml`：输入参数 `xml`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `TryParsePacket`（方法）

```cpp
inline bool XmpMetadata::TryParsePacket(const Byte* data, SizeType length, XmpMetadata& result)
```

函数 `TryParsePacket`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `TryParseJpeg`（方法）

```cpp
inline bool XmpMetadata::TryParseJpeg(const Byte* jpeg, SizeType length, XmpMetadata& result)
```

函数 `TryParseJpeg`：按参数完成对应操作。

- 参数 `jpeg`：输入参数 `jpeg`。
- 参数 `length`：输入参数 `length`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `TryGet`（方法）

```cpp
inline bool XmpMetadata::TryGet(const StringView& qualifiedName, String& value) const
```

函数 `TryGet`：按参数完成对应操作。

- 参数 `qualifiedName`：输入参数 `qualifiedName`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Contains`（方法）

```cpp
inline bool XmpMetadata::Contains(const StringView& qualifiedName) const
```

函数 `Contains`：按参数完成对应操作。

- 参数 `qualifiedName`：输入参数 `qualifiedName`。
- 返回：操作结果。
#### `ToString`（方法）

```cpp
inline String XmpMetadata::ToString() const
```

函数 `ToString`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Imaging/Xwd.h

#### `XwdImage`（类型）

```cpp
struct XwdImage final {
```

解码后的 XWD 图像。

#### `XwdImage::Width`（字段）

```cpp
UInt32 Width
```

宽度。

#### `XwdImage::Height`（字段）

```cpp
UInt32 Height
```

高度。

#### `XwdImage::Rgba`（字段）

```cpp
std::vector<UInt8> Rgba
```

RGBA8 像素，长度恰为 宽*高*4。

#### `XwdCodec`（类型）

```cpp
class XwdCodec final {
```

XWD 编解码。

#### `XwdCodec::HeaderSize`（字段）

```cpp
static constexpr SizeType HeaderSize = 100
```

标准头长度。

#### `XwdCodec::MaximumPixels`（字段）

```cpp
static constexpr SizeType MaximumPixels = 1u << 22
```

像素数上限。

#### `XwdCodec::XwdCodec`（方法）

```cpp
XwdCodec()
```

构造 `XwdCodec`：按参数初始化实例。

#### `XwdCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType size, XwdImage& image)
```

解码一个 XWD 文件。

- 参数 `data`：文件起始地址。
- 参数 `size`：字节数。
- 参数 `image`：输出；失败时保持原值。
- 返回：头、调色板与像素数据都合法时返回 true。
#### `XwdCodec::Encode`（方法）

```cpp
static bool Encode(const XwdImage& image, std::vector<UInt8>& output)
```

编码一个 32 位 MSBFirst 真彩 XWD。

- 参数 `image`：RGBA 图像。
- 参数 `output`：输出字节（覆盖旧内容）。
- 返回：尺寸与像素数组长度合法时返回 true。