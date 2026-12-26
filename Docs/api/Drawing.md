# ASL API 参考 · Drawing

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 27 |
| 类型 / 别名 | 65 |
| 方法 / 函数 | 498 |
| 字段 | 100 |
| 枚举值 | 69 |
| 符号总数 | 732 |
| 已文档化 | 732 |

## 头文件

- `ASL/Drawing/Bitmap.h`
- `ASL/Drawing/Color.h`
- `ASL/Drawing/Dithering.h`
- `ASL/Drawing/Drawing.h`
- `ASL/Drawing/Font.h`
- `ASL/Drawing/Graphics.h`
- `ASL/Drawing/ImageAttributes.h`
- `ASL/Drawing/ImageFormat.h`
- `ASL/Drawing/Primitives.h`
- `ASL/Drawing/Quantization.h`
- `ASL/Drawing/RasterPerfKernels.h`
- `ASL/Drawing/TrueType.h`
- `ASL/Drawing/Codecs/BmpCodec.h`
- `ASL/Drawing/Codecs/GifCodec.h`
- `ASL/Drawing/Codecs/IconCodec.h`
- `ASL/Drawing/Codecs/JpegCodec.h`
- `ASL/Drawing/Codecs/MetafileCodec.h`
- `ASL/Drawing/Codecs/PngCodec.h`
- `ASL/Drawing/Codecs/TgaCodec.h`
- `ASL/Drawing/Codecs/TiffCodec.h`
- `ASL/Drawing/Drawing2D/GradientBrush.h`
- `ASL/Drawing/Drawing2D/GraphicsPath.h`
- `ASL/Drawing/Drawing2D/Matrix.h`
- `ASL/Drawing/Drawing2D/Region.h`
- `Extension/Drawing/AccessiblePalette.h`
- `Extension/Drawing/ColorSpaces.h`
- `Extension/Drawing/ThemeExport.h`

## ASL/Drawing/Bitmap.h

#### `RotateFlipType`（类型）

```cpp
enum class RotateFlipType : UInt8 {
```

与 System.Drawing.RotateFlipType 对应的常用取值

#### `RotateNoneFlipNone`（枚举值）

```cpp
RotateNoneFlipNone = 0
```

枚举值 `RotateNoneFlipNone`。

#### `Rotate90FlipNone`（枚举值）

```cpp
Rotate90FlipNone = 1
```

枚举值 `Rotate90FlipNone`。

#### `Rotate180FlipNone`（枚举值）

```cpp
Rotate180FlipNone = 2
```

枚举值 `Rotate180FlipNone`。

#### `Rotate270FlipNone`（枚举值）

```cpp
Rotate270FlipNone = 3
```

枚举值 `Rotate270FlipNone`。

#### `RotateNoneFlipX`（枚举值）

```cpp
RotateNoneFlipX = 4
```

枚举值 `RotateNoneFlipX`。

#### `RotateNoneFlipY`（枚举值）

```cpp
RotateNoneFlipY = 5
```

枚举值 `RotateNoneFlipY`。

#### `Bitmap`（类型）

```cpp
class Bitmap {
```

类型 `Bitmap`：职责与用法见下列公开成员。

#### `Bitmap::LockedArea`（类型）

```cpp
struct LockedArea {
```

与 BitmapData 对应的只读视图（本实现像素恒为 32bpp ARGB）

#### `Bitmap::LockedArea::Width`（字段）

```cpp
Int32 Width
```

保存 `Width` 的状态；类型与取值范围见声明。

#### `Bitmap::LockedArea::Height`（字段）

```cpp
Int32 Height
```

保存 `Height` 的状态；类型与取值范围见声明。

#### `Bitmap::LockedArea::Scan0`（字段）

```cpp
UInt32* Scan0
```

保存 `Scan0` 的状态；类型与取值范围见声明。

#### `Bitmap::Bitmap`（方法）

```cpp
Bitmap() noexcept : width(0) , height(0) , pixels(nullptr) , pixelCount(0)
```

提供 `Bitmap` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Bitmap`（方法）

```cpp
Bitmap(Int32 pixelWidth, Int32 pixelHeight) : width(pixelWidth) , height(pixelHeight) , pixels(nullptr) , pixelCount(0)
```

提供 `Bitmap` 相关的功能；具体语义见实现。

- 参数 `pixelWidth`：其类型与用途由方法签名决定。
- 参数 `pixelHeight`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Bitmap`（方法）

```cpp
Bitmap(const Bitmap& other) : width(other.width) , height(other.height) , pixels(nullptr) , pixelCount(0)
```

深拷贝：像素缓冲独立分配。

- 参数 `other`：源位图。
#### `Bitmap::Bitmap`（方法）

```cpp
Bitmap(Bitmap&& other) noexcept : width(other.width) , height(other.height) , pixels(other.pixels) , pixelCount(other.pixelCount)
```

移动构造：接管缓冲，源对象置空。

- 参数 `other`：源位图。
#### `Bitmap::operator`（方法）

```cpp
Bitmap& operator=(const Bitmap& other)
```

深拷贝赋值（copy-and-swap，异常安全）。

- 参数 `other`：源位图。
- 返回：自身引用。
#### `Bitmap::operator`（方法）

```cpp
Bitmap& operator=(Bitmap&& other) noexcept
```

移动赋值。

- 参数 `other`：源位图。
- 返回：自身引用。
#### `Bitmap::~Bitmap`（方法）

```cpp
~Bitmap()
```

析构：释放像素缓冲。

#### `Bitmap::Swap`（方法）

```cpp
void Swap(Bitmap& other) noexcept
```

交换两张位图的全部状态。

- 参数 `other`：另一张位图。
#### `Bitmap::Width`（方法）

```cpp
Int32 Width() const noexcept
```

提供 `Width` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Height`（方法）

```cpp
Int32 Height() const noexcept
```

提供 `Height` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Bitmap::GetSize`（方法）

```cpp
Drawing::Size GetSize() const noexcept
```

获取 `GetSize` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Bitmap::GetBounds`（方法）

```cpp
Drawing::Rectangle GetBounds() const noexcept
```

获取 `GetBounds` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Bitmap::PixelData`（方法）

```cpp
Collections::Span<const UInt32> PixelData() const noexcept
```

像素元素的只读视图（长度恒为 width*height）。

- 返回：零拷贝视图。
#### `Bitmap::PixelData`（方法）

```cpp
Collections::Span<UInt32> PixelData() noexcept
```

像素元素的可写视图（长度恒为 width*height）。

- 返回：零拷贝视图。
#### `Bitmap::PixelCount`（方法）

```cpp
ASL::SizeType PixelCount() const noexcept
```

像素元素个数（= Width()*Height()）。

- 返回：元素个数。
#### `Bitmap::Scan0`（方法）

```cpp
UInt32* Scan0() noexcept
```

原始像素指针（对应 BitmapData.Scan0；行跨距恒为 width*4）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Bitmap::Scan0`（方法）

```cpp
const UInt32* Scan0() const noexcept
```

提供 `Scan0` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::LockBits`（方法）

```cpp
LockedArea LockBits() noexcept
```

与 LockBits 对应的视图（像素始终 32bpp ARGB，无需 Unlock）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::GetPixel`（方法）

```cpp
Color GetPixel(Int32 x, Int32 y) const
```

获取 `GetPixel` 对应的值；只读，不改变对象状态。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Bitmap::SetPixel`（方法）

```cpp
void SetPixel(Int32 x, Int32 y, Color color)
```

设置 `SetPixel` 对应的值；校验与副作用见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Clear`（方法）

```cpp
void Clear(Color color = Color::Empty) noexcept
```

用指定颜色填满整张图

- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Clone`（方法）

```cpp
Bitmap Clone() const
```

对应 Bitmap.Clone：深拷贝像素

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::RotateFlip`（方法）

```cpp
void RotateFlip(RotateFlipType type)
```

对应 Bitmap.RotateFlip

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Encode`（方法）

```cpp
bool Encode(Collections::List<Byte>& output, ImageFormat format, Int32 quality = 90) const
```

编码到字节流；quality 只对 JPEG 生效（1..100）

#### `Bitmap::EncodePng`（方法）

```cpp
void EncodePng(Collections::List<Byte>& output) const
```

兼容旧接口：直接编码 PNG

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Save`（方法）

```cpp
bool Save(const String& path, ImageFormat format = ImageFormat::Unknown, Int32 quality = 90) const
```

写文件；format 为 Unknown 时按扩展名推断

#### `Bitmap::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Bitmap& result)
```

由字节流解码（按魔数自动识别格式）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::DecodePng`（方法）

```cpp
static bool DecodePng(const Byte* data, ASL::SizeType length, Bitmap& result)
```

兼容旧接口：只解 PNG

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::FromFile`（方法）

```cpp
static bool FromFile(const String& path, Bitmap& result)
```

读文件（按魔数识别格式）

- 参数 `path`：文件或路径字符串。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bitmap::Load`（方法）

```cpp
static Bitmap Load(const String& path)
```

读文件（失败抛异常，与 .NET 的 Bitmap(string) 构造一致）

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Drawing/Color.h

#### `Color`（类型）

```cpp
struct Color {
```

类型 `Color`：职责与用法见下列公开成员。

#### `Color::A`（字段）

```cpp
UInt8 A
```

保存 `A` 的状态；类型与取值范围见声明。

#### `Color::R`（字段）

```cpp
UInt8 R
```

保存 `R` 的状态；类型与取值范围见声明。

#### `Color::G`（字段）

```cpp
UInt8 G
```

保存 `G` 的状态；类型与取值范围见声明。

#### `Color::B`（字段）

```cpp
UInt8 B
```

保存 `B` 的状态；类型与取值范围见声明。

#### `Color::Color`（方法）

```cpp
constexpr Color() noexcept : A(0) , R(0) , G(0) , B(0)
```

提供 `Color` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::Color`（方法）

```cpp
constexpr Color(UInt8 red, UInt8 green, UInt8 blue) noexcept : A(255) , R(red) , G(green) , B(blue)
```

提供 `Color` 相关的功能；具体语义见实现。

- 参数 `red`：其类型与用途由方法签名决定。
- 参数 `green`：其类型与用途由方法签名决定。
- 参数 `blue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::Color`（方法）

```cpp
constexpr Color(UInt8 alpha, UInt8 red, UInt8 green, UInt8 blue) noexcept : A(alpha) , R(red) , G(green) , B(blue)
```

提供 `Color` 相关的功能；具体语义见实现。

- 参数 `alpha`：其类型与用途由方法签名决定。
- 参数 `red`：其类型与用途由方法签名决定。
- 参数 `green`：其类型与用途由方法签名决定。
- 参数 `blue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::FromArgb`（方法）

```cpp
static constexpr Color FromArgb(Int32 red, Int32 green, Int32 blue) noexcept
```

对应 Color.FromArgb(int, int, int)

- 参数 `red`：其类型与用途由方法签名决定。
- 参数 `green`：其类型与用途由方法签名决定。
- 参数 `blue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::FromArgb`（方法）

```cpp
static constexpr Color FromArgb(Int32 alpha, Int32 red, Int32 green, Int32 blue) noexcept
```

对应 Color.FromArgb(int, int, int, int)

- 参数 `alpha`：其类型与用途由方法签名决定。
- 参数 `red`：其类型与用途由方法签名决定。
- 参数 `green`：其类型与用途由方法签名决定。
- 参数 `blue`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::FromArgb`（方法）

```cpp
static constexpr Color FromArgb(UInt32 argb) noexcept
```

对应 Color.FromArgb(int)（32 位 ARGB 打包值）

- 参数 `argb`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::ToArgb`（方法）

```cpp
constexpr UInt32 ToArgb() const noexcept
```

对应 Color.ToArgb()

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

对应 Color.IsEmpty：只有"全零"才算空 （.NET 靠内部 state 区分 Empty 与 Black，这里用 ARGB 全零近似； 因此 Color::Black 不算空，但 FromArgb(0,0,0,0) 会被算作空。）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Color::IsTransparent`（方法）

```cpp
constexpr bool IsTransparent() const noexcept
```

判断 `IsTransparent` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Color::Equals`（方法）

```cpp
constexpr bool Equals(const Color& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Color::operator`（方法）

```cpp
constexpr bool operator==(const Color& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Color::operator`（方法）

```cpp
constexpr bool operator!=(const Color& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Color::GetHashCode`（方法）

```cpp
constexpr SizeType GetHashCode() const noexcept
```

对应 Color.GetHashCode

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Color::ToString`（方法）

```cpp
String ToString() const
```

对应 Color.Name：只认识预置色，其余返回 "#AARRGGBB"

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Color::Empty`（字段）

```cpp
static const Color Empty
```

保存 `Empty` 的状态；类型与取值范围见声明。

#### `Color::Transparent`（字段）

```cpp
static const Color Transparent
```

保存 `Transparent` 的状态；类型与取值范围见声明。

#### `Color::Black`（字段）

```cpp
static const Color Black
```

保存 `Black` 的状态；类型与取值范围见声明。

#### `Color::White`（字段）

```cpp
static const Color White
```

保存 `White` 的状态；类型与取值范围见声明。

#### `Color::Red`（字段）

```cpp
static const Color Red
```

保存 `Red` 的状态；类型与取值范围见声明。

#### `Color::Green`（字段）

```cpp
static const Color Green
```

保存 `Green` 的状态；类型与取值范围见声明。

#### `Color::Lime`（字段）

```cpp
static const Color Lime
```

保存 `Lime` 的状态；类型与取值范围见声明。

#### `Color::Blue`（字段）

```cpp
static const Color Blue
```

保存 `Blue` 的状态；类型与取值范围见声明。

#### `Color::Yellow`（字段）

```cpp
static const Color Yellow
```

保存 `Yellow` 的状态；类型与取值范围见声明。

#### `Color::Gray`（字段）

```cpp
static const Color Gray
```

保存 `Gray` 的状态；类型与取值范围见声明。

#### `Color::LightGray`（字段）

```cpp
static const Color LightGray
```

保存 `LightGray` 的状态；类型与取值范围见声明。

#### `Color::DarkGray`（字段）

```cpp
static const Color DarkGray
```

保存 `DarkGray` 的状态；类型与取值范围见声明。

#### `Color::Orange`（字段）

```cpp
static const Color Orange
```

保存 `Orange` 的状态；类型与取值范围见声明。

#### `Color::Purple`（字段）

```cpp
static const Color Purple
```

保存 `Purple` 的状态；类型与取值范围见声明。

#### `Color::Brown`（字段）

```cpp
static const Color Brown
```

保存 `Brown` 的状态；类型与取值范围见声明。

#### `Color::Pink`（字段）

```cpp
static const Color Pink
```

保存 `Pink` 的状态；类型与取值范围见声明。

#### `Color::Cyan`（字段）

```cpp
static const Color Cyan
```

保存 `Cyan` 的状态；类型与取值范围见声明。

#### `Color::Magenta`（字段）

```cpp
static const Color Magenta
```

保存 `Magenta` 的状态；类型与取值范围见声明。

#### `Color::Navy`（字段）

```cpp
static const Color Navy
```

保存 `Navy` 的状态；类型与取值范围见声明。

#### `FromArgb`（方法）

```cpp
inline const Color Color::Empty = Color::FromArgb(0u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `u`：输入参数 `u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Transparent = Color::FromArgb(0x00FFFFFFu)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `x00FFFFFFu`：输入参数 `x00FFFFFFu`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Black = Color::FromArgb(0xFF000000u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF000000u`：输入参数 `xFF000000u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::White = Color::FromArgb(0xFFFFFFFFu)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFFFFFFFu`：输入参数 `xFFFFFFFFu`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Red = Color::FromArgb(0xFFFF0000u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFFF0000u`：输入参数 `xFFFF0000u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Green = Color::FromArgb(0xFF008000u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF008000u`：输入参数 `xFF008000u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Lime = Color::FromArgb(0xFF00FF00u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF00FF00u`：输入参数 `xFF00FF00u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Blue = Color::FromArgb(0xFF0000FFu)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF0000FFu`：输入参数 `xFF0000FFu`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Yellow = Color::FromArgb(0xFFFFFF00u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFFFFF00u`：输入参数 `xFFFFFF00u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Gray = Color::FromArgb(0xFF808080u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF808080u`：输入参数 `xFF808080u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::LightGray = Color::FromArgb(0xFFD3D3D3u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFD3D3D3u`：输入参数 `xFFD3D3D3u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::DarkGray = Color::FromArgb(0xFF404040u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF404040u`：输入参数 `xFF404040u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Orange = Color::FromArgb(0xFFFFA500u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFFFA500u`：输入参数 `xFFFFA500u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Purple = Color::FromArgb(0xFF800080u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF800080u`：输入参数 `xFF800080u`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Brown = Color::FromArgb(0xFFA52A2Au)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFA52A2Au`：输入参数 `xFFA52A2Au`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Pink = Color::FromArgb(0xFFFFC0CBu)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFFFC0CBu`：输入参数 `xFFFFC0CBu`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Cyan = Color::FromArgb(0xFF00FFFFu)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF00FFFFu`：输入参数 `xFF00FFFFu`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Magenta = Color::FromArgb(0xFFFF00FFu)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFFFF00FFu`：输入参数 `xFFFF00FFu`。
- 返回：操作结果。
#### `FromArgb`（方法）

```cpp
inline const Color Color::Navy = Color::FromArgb(0xFF000080u)
```

函数 `FromArgb`：按参数完成对应操作。

- 参数 `xFF000080u`：输入参数 `xFF000080u`。
- 返回：操作结果。
## ASL/Drawing/Dithering.h

#### `DitherKernel`（类型）

```cpp
enum class DitherKernel : UInt8 {
```

抖动核。

#### `None`（枚举值）

```cpp
None = 0
```

不抖动，直接取最近色。

#### `FloydSteinberg`（枚举值）

```cpp
FloydSteinberg = 1
```

Floyd–Steinberg 误差扩散。

#### `Atkinson`（枚举值）

```cpp
Atkinson = 2
```

Atkinson 误差扩散（只扩散 6/8）。

#### `Bayer4`（枚举值）

```cpp
Bayer4 = 3
```

4×4 Bayer 有序抖动。

#### `Bayer8`（枚举值）

```cpp
Bayer8 = 4
```

8×8 Bayer 有序抖动。

#### `Dithering`（类型）

```cpp
class Dithering final {
```

抖动的实现。

#### `Dithering::BayerThreshold`（方法）

```cpp
static UInt32 BayerThreshold(Int32 x, Int32 y, Int32 size) noexcept
```

Bayer 阈值矩阵在 (x, y) 处的归一化阈值。

- 参数 `x`：列坐标（负值按周期取模）。
- 参数 `y`：行坐标（负值按周期取模）。
- 参数 `size`：矩阵边长，只接受 4 或 8（其他值按 8 处理）。
- 返回：0 到 255 的阈值。
#### `Dithering::ApplyPalette`（方法）

```cpp
static void ApplyPalette(UInt32* pixels, Int32 width, Int32 height, const Collections::List<UInt32>& palette, DitherKernel kernel)
```

把像素抖动映射到调色板（就地修改，保留 alpha）。

- 参数 `pixels`：ARGB 像素数组，长度至少 width*height。
- 参数 `width`：宽度。
- 参数 `height`：高度。
- 参数 `palette`：调色板，不能为空。
- 参数 `kernel`：抖动核。
#### `Dithering::ToMonochrome`（方法）

```cpp
static void ToMonochrome(UInt32* pixels, Int32 width, Int32 height, UInt32 dark, UInt32 light, DitherKernel kernel)
```

把像素抖动成两色（常用于 1 位掩码、传真、电子墨水屏）。

- 参数 `pixels`：ARGB 像素数组。
- 参数 `width`：宽度。
- 参数 `height`：高度。
- 参数 `dark`：暗色（例如 0xFF000000）。
- 参数 `light`：亮色（例如 0xFFFFFFFF）。
- 参数 `kernel`：抖动核。
## ASL/Drawing/Font.h

#### `FontStyle`（类型）

```cpp
enum class FontStyle : UInt8 {
```

与 System.Drawing.FontStyle 对应（可用 | 组合）

#### `Regular`（枚举值）

```cpp
Regular = 0
```

枚举值 `Regular`。

#### `Bold`（枚举值）

```cpp
Bold = 1
```

枚举值 `Bold`。

#### `Italic`（枚举值）

```cpp
Italic = 2
```

枚举值 `Italic`。

#### `Underline`（枚举值）

```cpp
Underline = 4
```

枚举值 `Underline`。

#### `Strikeout`（枚举值）

```cpp
Strikeout = 8
```

枚举值 `Strikeout`。

#### `operator`（方法）

```cpp
constexpr FontStyle operator|(FontStyle left, FontStyle right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `HasFontStyle`（方法）

```cpp
constexpr bool HasFontStyle(FontStyle value, FontStyle flag) noexcept
```

判断当前对象是否具有 `HasFontStyle` 描述的特征或成员。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TextRenderingHint`（类型）

```cpp
enum class TextRenderingHint : UInt8 {
```

与 System.Drawing.Text.TextRenderingHint 对应（只区分"是否抗锯齿"）

#### `SystemDefault`（枚举值）

```cpp
SystemDefault = 0
```

枚举值 `SystemDefault`。

#### `SingleBitPerPixelGridFit`（枚举值）

```cpp
SingleBitPerPixelGridFit = 1
```

枚举值 `SingleBitPerPixelGridFit`。

#### `AntiAliasGridFit`（枚举值）

```cpp
AntiAliasGridFit = 2
```

枚举值 `AntiAliasGridFit`。

#### `AntiAlias`（枚举值）

```cpp
AntiAlias = 3
```

枚举值 `AntiAlias`。

#### `BuiltinFont`（类型）

```cpp
class BuiltinFont {
```

内置 5×7 点阵字体（ASCII 32..126）

#### `BuiltinFont::GlyphWidth`（字段）

```cpp
static constexpr Int32 GlyphWidth = 5
```

保存 `GlyphWidth` 的状态；类型与取值范围见声明。

#### `BuiltinFont::GlyphHeight`（字段）

```cpp
static constexpr Int32 GlyphHeight = 7
```

保存 `GlyphHeight` 的状态；类型与取值范围见声明。

#### `BuiltinFont::CellWidth`（字段）

```cpp
static constexpr Int32 CellWidth = 6; // 含 1 列字距
```

字段 `CellWidth`：保存所属类型的状态。

#### `BuiltinFont::CellHeight`（字段）

```cpp
static constexpr Int32 CellHeight = 8; // 含 1 行行距
```

字段 `CellHeight`：保存所属类型的状态。

#### `BuiltinFont::Row`（方法）

```cpp
static UInt8 Row(char character, Int32 row) noexcept
```

取某个字符的第 row 行（0..6）的 5 位掩码（最高位是第 0 列）

- 参数 `character`：其类型与用途由方法签名决定。
- 参数 `row`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font`（类型）

```cpp
class Font {
```

与 System.Drawing.Font 对应（内置点阵字体的参数化视图）

#### `Font::Font`（方法）

```cpp
Font() : familyName(String("Builtin 5x7")) , sizeInPoints(9.0f) , style(FontStyle::Regular) , scale(ComputeScale(9.0f))
```

提供 `Font` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::Font`（方法）

```cpp
explicit Font(Float32 points, FontStyle fontStyle = FontStyle::Regular) : familyName(String("Builtin 5x7")) , sizeInPoints(points) , style(fontStyle) , scale(ComputeScale(points))
```

提供 `Font` 相关的功能；具体语义见实现。

- 参数 `points`：其类型与用途由方法签名决定。
- 参数 `fontStyle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::Font`（方法）

```cpp
Font(const String& family, Float32 points, FontStyle fontStyle = FontStyle::Regular) : familyName(family) , sizeInPoints(points) , style(fontStyle) , scale(ComputeScale(points))
```

提供 `Font` 相关的功能；具体语义见实现。

- 参数 `family`：其类型与用途由方法签名决定。
- 参数 `points`：其类型与用途由方法签名决定。
- 参数 `fontStyle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::Size`（方法）

```cpp
Float32 Size() const noexcept
```

返回 `Size` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Font::Style`（方法）

```cpp
FontStyle Style() const noexcept
```

提供 `Style` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::ScaleFactor`（方法）

```cpp
Int32 ScaleFactor() const noexcept
```

缩放倍数（1 表示原生 5×7）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::Height`（方法）

```cpp
Int32 Height() const noexcept
```

字体高度（像素）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::LineHeight`（方法）

```cpp
Int32 LineHeight() const noexcept
```

单行行距（像素）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Font::IsBold`（方法）

```cpp
bool IsBold() const noexcept
```

判断 `IsBold` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Font::IsItalic`（方法）

```cpp
bool IsItalic() const noexcept
```

判断 `IsItalic` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Font::IsUnderline`（方法）

```cpp
bool IsUnderline() const noexcept
```

判断 `IsUnderline` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Font::IsStrikeout`（方法）

```cpp
bool IsStrikeout() const noexcept
```

判断 `IsStrikeout` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Drawing/Graphics.h

#### `SmoothingMode`（类型）

```cpp
enum class SmoothingMode : UInt8 {
```

与 System.Drawing.Drawing2D.SmoothingMode 对应（只区分硬边 / 抗锯齿）

#### `Default`（枚举值）

```cpp
Default = 0
```

枚举值 `Default`。

#### `HighSpeed`（枚举值）

```cpp
HighSpeed = 1
```

枚举值 `HighSpeed`。

#### `HighQuality`（枚举值）

```cpp
HighQuality = 2
```

枚举值 `HighQuality`。

#### `None`（枚举值）

```cpp
None = 3
```

枚举值 `None`。

#### `AntiAlias`（枚举值）

```cpp
AntiAlias = 4
```

枚举值 `AntiAlias`。

#### `InterpolationMode`（类型）

```cpp
enum class InterpolationMode : UInt8 {
```

图像重采样方式；只影响 DrawImage 系列接口，不改变任何形状图元的绘制结果。

- 说明：采样都在**源图像素空间**做逆映射：对目标矩形内每个像素先算出它在源图中的连续坐标 （x 方向为例 `sx = (x - destination.X) * 源宽 / 目标宽 + 源矩形.X`），再按模式取值。 因此放大时像素会被重复取用，缩小时会有源像素被跳过；三种方式的区别只在同一坐标上如何取值。
#### `NearestNeighbor`（枚举值）

```cpp
NearestNeighbor
```

最近邻：取 floor(sx)、floor(sy) 的源像素，速度快，放大后有明显锯齿和块状边缘。

#### `Bilinear`（枚举值）

```cpp
Bilinear
```

双线性：取 (sx, sy) 周围四个源像素按小数部分加权，权重和为 1，边缘平滑但放大后略糊。

#### `HighQualityBilinear`（枚举值）

```cpp
HighQualityBilinear
```

高质量双线性：两个方向都缩到不足一半时，先把源矩形按 2x2 盒式平均降采样一遍再走双线性， 以少量模糊换取明显更少的走样；其余缩放比例下与 Bilinear 完全等价。

#### `DashStyle`（类型）

```cpp
enum class DashStyle : UInt8 {
```

虚线样式；Custom 使用 SetDashPattern 设定的自定义模式，其余取值为内置的固定模式。

- 说明：内置模式以线宽为单位（即实际像素长度 = 模式值 x 线宽）：Dash 为 3 实 1 空，Dot 为 1 实 1 空， DashDot 为 3 实 1 空 1 实 1 空，DashDotDot 为 3 实 1 空 1 实 1 空 1 实 1 空。
#### `Solid`（枚举值）

```cpp
Solid
```

枚举值 `Solid`。

#### `Dash`（枚举值）

```cpp
Dash
```

枚举值 `Dash`。

#### `Dot`（枚举值）

```cpp
Dot
```

枚举值 `Dot`。

#### `DashDot`（枚举值）

```cpp
DashDot
```

枚举值 `DashDot`。

#### `DashDotDot`（枚举值）

```cpp
DashDotDot
```

枚举值 `DashDotDot`。

#### `Custom`（枚举值）

```cpp
Custom
```

枚举值 `Custom`。

#### `LineCap`（类型）

```cpp
enum class LineCap : UInt8 {
```

线段端点样式，决定线条两端在线宽范围内额外绘制的形状。

#### `Flat`（枚举值）

```cpp
Flat
```

枚举值 `Flat`。

#### `Round`（枚举值）

```cpp
Round
```

枚举值 `Round`。

#### `Square`（枚举值）

```cpp
Square
```

枚举值 `Square`。

#### `Triangle`（枚举值）

```cpp
Triangle
```

枚举值 `Triangle`。

#### `LineJoin`（类型）

```cpp
enum class LineJoin : UInt8 {
```

折线拐角连接样式，决定相邻两段在拐角处如何衔接。

#### `Miter`（枚举值）

```cpp
Miter
```

枚举值 `Miter`。

#### `Bevel`（枚举值）

```cpp
Bevel
```

枚举值 `Bevel`。

#### `Round`（枚举值）

```cpp
Round
```

枚举值 `Round`。

#### `MiterClipped`（枚举值）

```cpp
MiterClipped
```

枚举值 `MiterClipped`。

#### `Brush`（类型）

```cpp
class Brush {
```

类型 `Brush`：职责与用法见下列公开成员。

#### `Brush::~Brush`（方法）

```cpp
virtual ~Brush()
```

虚析构，保证通过 Brush 引用释放派生画刷（如渐变画刷）时调用正确的析构链。

#### `Brush::GetColor`（方法）

```cpp
Color GetColor() const noexcept
```

读取画刷基色，供只需要单一颜色的调用点使用。

- 返回：构造时传入的颜色，含 alpha 通道；不代表渐变画刷在某像素处的实际采样值。
#### `Brush::IsSolid`（方法）

```cpp
virtual bool IsSolid() const noexcept
```

标识画刷是否为纯色，便于调用方判断能否用 GetColor 代替逐像素采样。

- 返回：基类恒为 true；颜色随位置变化的派生画刷应重写为 false。
#### `Brush::SampleColor`（方法）

```cpp
virtual Color SampleColor(Float32 x, Float32 y) const noexcept
```

取某个像素处的颜色。纯色画刷返回固定值，渐变画刷重写它。

- 参数 `x`：采样点的水平像素坐标，可为任意实数；纯色实现忽略该值。
- 参数 `y`：采样点的垂直像素坐标，可为任意实数；纯色实现忽略该值。
- 返回：该点处的颜色；基类返回固定的 brushColor，且不检查坐标是否落在目标位图内。
#### `SolidBrush`（类型）

```cpp
class SolidBrush final : public Brush {
```

类型 `SolidBrush`：职责与用法见下列公开成员。

#### `SolidBrush::SolidBrush`（方法）

```cpp
explicit SolidBrush(Color color) noexcept : Brush(color)
```

构造固定颜色的纯色画刷；填充时每个像素得到同一颜色，IsSolid 为 true。

- 参数 `color`：纯色，含 alpha 通道；半透明时与目标像素做 source-over 混合。
#### `Pen`（类型）

```cpp
class Pen {
```

描述一条描边线段的颜色、线宽与全部线型属性，供 Graphics 的描边类接口使用。

- 说明：**线型只作用于描边**：虚线样式、端点样式、连接样式都在 Graphics 画线时生效，只改变线条覆盖的像素； 填充类接口（FillRectangle / FillEllipse / FillPolygon / FillPath 等）只接受 Brush，完全不受 Pen 的线型影响， 因此同一个 Pen 既可以描出虚线边框，也不会让任何填充结果"变虚"。 **虚线在设备空间切分**：画线时先把端点变换到设备空间，再按设备像素长度把整条线切成实线段与空白段， 每段实线仍交给原有的画线内核算。因此 ScaleTransform(2, 2) 后虚线间隔随之翻倍，与"线宽不随缩放变粗"的既有约定一致； 模式元素的单位是线宽倍数，改线宽同样会改变虚线的疏密。 **端点与连接**：StartCap / EndCap 只在每条线段自身的起止点补形状，虚线内部的断口保持平头； LineJoin 只在 DrawPolygon / DrawPath 这类多段折线的内部拐角起作用，线宽舍入后不超过 1 像素时三种样式像素完全相同。 粗线（线宽舍入后不小于 2）补角时，每段会在内部拐角收缩半个线宽再绘制，否则方形笔刷的端点会糊住接缝， Miter / Round / Bevel 三种形状看不出差别；收缩后由连接形状填满，Bevel 则留下平口。 **斜接上限**：MiterLimit 以半线宽为单位，斜接比等于 1 / sin(内角的一半)；比值超过上限时 MiterClipped 退化为 Bevel（不补任何形状），普通 Miter 不受上限约束，锐角处会补出较长尖刺。默认上限 10 覆盖绝大多数拐角。 **像素一致性**：Solid 样式 + 两端 Flat 时，每段描边仍走引入线型之前的整数画线内核，因此直线、矩形、椭圆、 圆弧以及线宽不超过 1 的折线结果与旧实现逐像素相同。唯一的例外是多段折线且线宽不小于 2：此时拐角会按 LineJoin 收缩并补出连接形状（新增能力），接缝像素与旧版不同，其余位置保持不变。
#### `Pen::Pen`（方法）

```cpp
explicit Pen(Color color, Float32 width = 1.0f) noexcept : penColor(color) , penWidth(width < 1.0f ? 1.0f : width) , penDashStyle(DashStyle::Solid) , penDashOffset(0.0f) , penStartCap(LineCap::Flat) , penEndCap(LineCap::Flat) , penLineJoin(LineJoin::Miter) , penMiterLimit(10.0f)
```

构造画笔并设定颜色与线宽，线宽小于 1 时按 1 像素处理。

- 参数 `color`：画笔颜色，含 alpha 通道；描边时与覆盖率相乘后混合。
- 参数 `width`：线宽（像素）；小于 1 被钳制为 1，默认 1.0f。
- 说明：线型相关状态取默认值：实线、无自定义模式、相位偏移 0、两端 Flat、Miter 连接、斜接上限 10。
#### `Pen::GetColor`（方法）

```cpp
Color GetColor() const noexcept
```

读取画笔颜色。

- 返回：当前颜色，初值为构造参数，之后为 SetColor 最后一次设定的值。
#### `Pen::Width`（方法）

```cpp
Float32 Width() const noexcept
```

读取画笔线宽。

- 返回：当前线宽（像素），取值范围不小于 1；小于 1 的输入已在构造或 SetWidth 中被钳制。
#### `Pen::SetColor`（方法）

```cpp
void SetColor(Color color) noexcept
```

修改画笔颜色，影响此后所有以该画笔绘制的线条。

- 参数 `color`：新颜色，含 alpha 通道；不做合法性检查。
#### `Pen::SetWidth`（方法）

```cpp
void SetWidth(Float32 width) noexcept
```

修改画笔线宽，小于 1 的值被钳制为 1。

- 参数 `width`：新线宽（像素）；传 0 或负数按 1 处理，不设上限。
- 说明：虚线模式以线宽为单位，改线宽会同时改变实线段与空白段的像素长度。
#### `Pen::GetDashStyle`（方法）

```cpp
DashStyle GetDashStyle() const noexcept
```

读取当前虚线样式。

- 返回：当前 DashStyle；新建画笔为 Solid。
#### `Pen::SetDashStyle`（方法）

```cpp
void SetDashStyle(DashStyle style) noexcept
```

设置虚线样式，固定样式改用对应的内置模式，Custom 沿用已保存的自定义模式。

- 参数 `style`：目标样式；选择 Custom 但此前没有成功设置过自定义模式时退化为 Solid。
- 说明：切换样式后相位偏移会按新模式总长重新取模，避免旧偏移超出新周期而失去意义； 已有的自定义模式会保留，但它只在样式为 Custom 时参与绘制。
#### `Pen::DashPattern`（方法）

```cpp
const Collections::List<Float32>& DashPattern() const noexcept
```

读取自定义虚线模式。

- 返回：实线段与空白段交替的长度列表，单位是线宽倍数；非 Custom 样式下该列表不参与绘制。
#### `Pen::SetDashPattern`（方法）

```cpp
bool SetDashPattern(const Collections::List<Float32>& pattern)
```

设置自定义虚线模式并切换到 Custom 样式。

- 参数 `pattern`：交替的实/空长度（单位：线宽倍数），至少一个元素且每个元素都必须大于 0。
- 返回：接受模式返回 true；空列表或含非正值（含 NaN）返回 false，此时模式与样式均保持不变。
- 说明：元素按"实、空、实、空……"交替解释；列表长度为奇数时最后一个实线段之后仍按空段处理。 只接受严格正值，因此不会出现零长度段导致切分循环无法推进。
#### `Pen::DashOffset`（方法）

```cpp
Float32 DashOffset() const noexcept
```

读取虚线相位偏移。

- 返回：当前偏移量（单位：线宽倍数），取值范围是 [0, 模式总长)，0 表示从实线段起点开始画。
#### `Pen::SetDashOffset`（方法）

```cpp
void SetDashOffset(Float32 offset) noexcept
```

设置虚线相位偏移，让虚线图案沿线方向整体平移。

- 参数 `offset`：偏移量（单位：线宽倍数），可为负值；内部按当前模式总长取模归一。
- 说明：归一化后的值保证图案周期不变，只是起点相位不同；Solid 或模式为空时归一结果恒为 0。
#### `Pen::GetStartCap`（方法）

```cpp
LineCap GetStartCap() const noexcept
```

读取线段起点端点样式。

- 返回：当前起点样式；默认 Flat，即线条精确止于起点像素。
#### `Pen::GetEndCap`（方法）

```cpp
LineCap GetEndCap() const noexcept
```

读取线段终点端点样式。

- 返回：当前终点样式；默认 Flat，即线条精确止于终点像素。
#### `Pen::SetStartCap`（方法）

```cpp
void SetStartCap(LineCap cap) noexcept
```

设置线段起点端点样式，决定线条起点在线宽范围内额外绘制什么形状。

- 参数 `cap`：起点样式；Flat 不额外绘制，Round/Square/Triangle 按线宽扩展。
- 说明：端点形状只在每条线段自己的起止点绘制，不影响虚线内部各实线段的断口。
#### `Pen::SetEndCap`（方法）

```cpp
void SetEndCap(LineCap cap) noexcept
```

设置线段终点端点样式，与 SetStartCap 对称。

- 参数 `cap`：终点样式；Flat 不额外绘制。
#### `Pen::GetLineJoin`（方法）

```cpp
LineJoin GetLineJoin() const noexcept
```

读取折线拐角连接样式。

- 返回：当前连接样式；默认 Miter。
#### `Pen::SetLineJoin`（方法）

```cpp
void SetLineJoin(LineJoin join) noexcept
```

设置折线拐角连接样式，只影响 DrawPolygon / DrawPath 这类多段折线的内部拐角。

- 参数 `join`：连接样式；Bevel 不补形状，Round 补圆点，Miter 系列补外侧尖角。
- 说明：线宽舍入后不超过 1 像素时三种样式的结果完全相同，绘制时会直接走快速路径。
#### `Pen::MiterLimit`（方法）

```cpp
Float32 MiterLimit() const noexcept
```

读取斜接长度上限。

- 返回：上限倍数（相对半线宽），默认 10，最小 1。
#### `Pen::SetMiterLimit`（方法）

```cpp
void SetMiterLimit(Float32 limit) noexcept
```

设置斜接长度上限，小于 1 的值被钳制为 1。

- 参数 `limit`：上限倍数（相对半线宽）：斜接长度超过 半线宽 x limit 时，MiterClipped 退化为 Bevel。
- 说明：只有 MiterClipped 使用该上限；Miter 始终补出完整尖角，因此极锐的拐角可能产生很长的尖刺。 上限 1 等价于总在超过半个线宽时截断，视觉上接近 Bevel。
#### `Graphics`（类型）

```cpp
class Graphics {
```

纯软件 2D 绘图上下文，把图元光栅化到所绑定 Bitmap 的像素缓冲。

- 说明：坐标以整数像素为单位，原点在左上角，x 向右、y 向下；浮点入口在写入前四舍五入到整数像素。 仅以非拥有方式持有目标位图，调用方须保证位图比 Graphics 活得更久；Pen 与 Brush 同样按 const 引用传入，不接管所有权。 抗锯齿由 SmoothingMode 决定：None 走 Bresenham 直线与扫描线硬边填充，AntiAlias 走 Wu 直线与 4x4 子采样填充；其余枚举值一律退化为硬边。 **变换**：SetTransform / TranslateTransform / RotateTransform / ScaleTransform / MultiplyTransform 维护一张 Drawing2D::Matrix（行向量约定，角度为度、顺时针为正），作用于此后所有图元的用户空间坐标。矩阵为单位阵时全部绘制路径 走原有的整数光栅化，逐像素结果与无变换实现完全一致；非单位阵时先把几何量变换到设备空间再交给同一套光栅化。 变换覆盖直线、矩形、多边形、路径、椭圆/圆弧/扇形与位图。限制：位图只精确支持轴对齐的缩放与平移，矩阵含旋转或斜切时 退化为变换后目标矩形四角的包围盒（近似）；文字只变换基线原点，不旋转也不斜切字形。 **裁剪**：SetClip 用 Drawing2D::Region 记录裁剪区，ResetClip 取消。裁剪统一在像素落点生效——所有写入最终都经过 InBounds 与 blend 检查，因此任何图元都自动受裁剪约束，无需逐个图元适配；裁剪区坐标是设备像素，不随 transform 变换。 与 .NET 一致，Clear 忽略裁剪（清整张图）。 **线型**：描边类接口读取画笔的虚线样式、相位偏移、端点样式与拐角连接样式。虚线先变换端点、再按设备像素长度切分， 所以缩放会同步放大虚线间隔；端点形状只画在线段自身的起止点，连接形状只补在多段折线的内部拐角。纯实线 + 平端点时 （尤其单位矩阵）仍走原有的整数光栅化路径，除线宽不小于 2 的折线拐角外逐像素不变。填充类接口只接受 Brush，不受任何线型影响。 **状态栈**：Save 把平滑模式、文字提示、变换与裁剪一起压栈并返回从 1 开始的栈深度；Restore() 弹出一层， Restore(id) 回到该层快照并丢弃该层及其之后的记录，非法 id 被忽略。栈为空时 Restore 不做任何事。
#### `Graphics::Graphics`（方法）

```cpp
explicit Graphics(Bitmap& bitmap) noexcept : target(&bitmap) , smoothing(SmoothingMode::None) , textHint(TextRenderingHint::AntiAlias)
```

绑定目标位图并初始化状态：抗锯齿为 None（硬边）、文字提示为 AntiAlias。

- 参数 `bitmap`：要绘制的目标位图；Graphics 只保存非拥有指针，位图必须先于 Graphics 销毁。
#### `Graphics::Graphics`（方法）

```cpp
Graphics(Bitmap& bitmap, Int32 /*width*/, Int32 /*height*/) noexcept : target(&bitmap) , smoothing(SmoothingMode::None) , textHint(TextRenderingHint::AntiAlias)
```

构造 `Graphics`：按参数初始化实例。

- 参数 `bitmap`：输入参数 `bitmap`。
- 参数 `arg2`：输入参数 `Int32 width`。
- 参数 `arg3`：输入参数 `Int32 height`。
#### `Graphics::GetSmoothingMode`（方法）

```cpp
SmoothingMode GetSmoothingMode() const noexcept
```

读取当前抗锯齿档位。

- 返回：当前 SmoothingMode；新建 Graphics 默认为 None（硬边）。
#### `Graphics::SetSmoothingMode`（方法）

```cpp
void SetSmoothingMode(SmoothingMode mode) noexcept
```

设置后续形状与直线使用的抗锯齿档位；本库只区分 None 与 AntiAlias。

- 参数 `mode`：目标档位；Default/HighSpeed/HighQuality 在本库都退化为硬边。
#### `Graphics::GetTextRenderingHint`（方法）

```cpp
TextRenderingHint GetTextRenderingHint() const noexcept
```

读取当前文字渲染提示。

- 返回：当前 TextRenderingHint；默认为 AntiAlias，仅 TrueType 字体路径使用。
#### `Graphics::SetTextRenderingHint`（方法）

```cpp
void SetTextRenderingHint(TextRenderingHint hint) noexcept
```

设置文字渲染提示，仅影响 TrueType 字形光栅化；内置点阵字体忽略该值。

- 参数 `hint`：目标提示枚举值。
#### `Graphics::Target`（方法）

```cpp
Bitmap& Target() noexcept
```

取回构造时绑定的目标位图引用，便于直接读写其像素。

- 返回：非拥有引用；生命周期仍由调用方管理，不可在 Graphics 销毁后继续使用。
#### `Graphics::Transform`（方法）

```cpp
const Drawing2D::Matrix& Transform() const noexcept
```

读取当前用户空间到设备空间的仿射变换。

- 返回：当前矩阵的常引用；新建 Graphics 时为单位矩阵，可直接传给 Matrix::Equals 做比较。
#### `Graphics::SetTransform`（方法）

```cpp
void SetTransform(const Drawing2D::Matrix& matrix) noexcept
```

整体替换当前变换，此后所有图元按新矩阵把用户坐标映射到设备像素。

- 参数 `matrix`：新的变换矩阵；单位矩阵表示取消变换，奇异矩阵会让图元退化（面积为零，通常不可见）。
#### `Graphics::ResetTransform`（方法）

```cpp
void ResetTransform() noexcept
```

把变换恢复成单位矩阵，等价于 SetTransform(Matrix::Identity())。

#### `Graphics::TranslateTransform`（方法）

```cpp
void TranslateTransform(Float32 dx, Float32 dy) noexcept
```

在当前变换之后再追加一次平移（作用于已有变换的输出坐标系）。

- 参数 `dx`：水平平移量（设备像素），正数向右。
- 参数 `dy`：垂直平移量（设备像素），正数向下。
#### `Graphics::RotateTransform`（方法）

```cpp
void RotateTransform(Float32 degrees) noexcept
```

在当前变换之后再追加一次绕原点的旋转。

- 参数 `degrees`：旋转角度，单位为度，顺时针为正（与 Drawing2D::Matrix 一致）。
#### `Graphics::ScaleTransform`（方法）

```cpp
void ScaleTransform(Float32 sx, Float32 sy) noexcept
```

在当前变换之后再追加一次以原点为中心的缩放。

- 参数 `sx`：x 方向缩放系数，1 为不变，负数表示镜像。
- 参数 `sy`：y 方向缩放系数，1 为不变，负数表示镜像。
#### `Graphics::MultiplyTransform`（方法）

```cpp
void MultiplyTransform(const Drawing2D::Matrix& matrix) noexcept
```

级联一个矩阵：先应用当前变换，再应用传入矩阵（this = this * matrix）。

- 参数 `matrix`：要追加的矩阵；传单位矩阵等价于不变。
#### `Graphics::TransformPoint`（方法）

```cpp
PointF TransformPoint(const PointF& point) const noexcept
```

把单个用户空间点映射到设备空间，便于调用方自行对齐坐标。

- 参数 `point`：用户空间中的点，可为小数。
- 返回：与 `Transform().TransformPoint(point)` 完全一致的结果，未做像素取整。
#### `Graphics::SetClip`（方法）

```cpp
void SetClip(const Rectangle& rectangle)
```

把后续绘制的像素限制在指定矩形内；此前已有的裁剪会被替换而不是求交。

- 参数 `rectangle`：设备像素坐标下的矩形；宽或高非正时得到空裁剪区，后续绘制全部被裁掉。
- 说明：裁剪在像素落点生效，所有图元（含文字、位图）都自动受约束。需要叠加裁剪时先读取 Clip()、 手动 Intersect 后重新 SetClip。会分配区域位图，所以不是 noexcept。
#### `Graphics::SetClip`（方法）

```cpp
void SetClip(const Drawing2D::Region& region)
```

用任意形状的区域作为裁剪区，替换此前已有的裁剪。

- 参数 `region`：设备像素坐标下的区域；空区域意味着后续绘制全部被裁掉。
- 说明：区域按值拷贝保存，调用方之后修改传入的 region 不影响本对象。会分配内存，所以不是 noexcept。
#### `Graphics::ResetClip`（方法）

```cpp
void ResetClip() noexcept
```

取消裁剪，恢复为只受位图边界约束；不释放区域占用的缓冲。

#### `Graphics::HasClip`（方法）

```cpp
bool HasClip() const noexcept
```

查询当前是否启用了裁剪。

- 返回：SetClip 之后、ResetClip 之前为 true；裁剪区为空也返回 true（此时什么都画不出来）。
#### `Graphics::Clip`（方法）

```cpp
const Drawing2D::Region& Clip() const noexcept
```

读取当前裁剪区域，便于在其基础上做求交或判断可见性。

- 返回：裁剪区的常引用；hasClip 为假时内容无意义（通常为空区域）。
#### `Graphics::Save`（方法）

```cpp
Int32 Save()
```

把平滑模式、文字提示、变换与裁剪压入状态栈。

- 返回：压栈后的栈深度，从 1 开始；可作为 Restore(stateId) 的参数。
- 说明：每次 Save 都会拷贝一份裁剪区域，因此连续 Save 的开销与区域大小相关。
#### `Graphics::Restore`（方法）

```cpp
void Restore()
```

弹出最近一次 Save 的状态并完整还原；栈为空时什么也不做。

#### `Graphics::Restore`（方法）

```cpp
void Restore(Int32 stateId)
```

回到指定层 Save 的快照，并丢弃该层及其之后的全部记录（与 .NET Restore 一致）。

- 参数 `stateId`：Save 返回的栈深度，从 1 开始；小于 1 或大于当前深度时忽略本次调用。
#### `Graphics::Clear`（方法）

```cpp
void Clear(Color color) noexcept
```

用指定颜色覆盖整张目标位图的全部像素，忽略抗锯齿档位、变换与裁剪。

- 参数 `color`：填充色，含 alpha；直接写入像素缓冲，不与其他颜色做 source-over 混合。
- 说明：与 .NET 语义一致：Clear 清整张图，不受 SetClip 限制，也不经过 transform。
#### `Graphics::DrawLine`（方法）

```cpp
void DrawLine(const Pen& pen, Int32 x1, Int32 y1, Int32 x2, Int32 y2) noexcept
```

用画笔绘制线段；线宽四舍五入到整数像素，1 像素时按当前抗锯齿档位选择 Wu 或 Bresenham。

- 参数 `pen`：提供颜色、线宽与线型的画笔，非拥有引用；线宽小于 1 按 1 处理。
- 参数 `x1`：起点横坐标（用户空间像素）。
- 参数 `y1`：起点纵坐标。
- 参数 `x2`：终点横坐标；可与起点相同。
- 参数 `y2`：终点纵坐标。
- 说明：变换为单位矩阵时两端点直接按整数像素绘制；否则先变换两端点到设备空间再绘制， 因此旋转后的线仍是直线，线宽仍按设备像素计算（不随缩放变粗变细）。 画笔的虚线样式、相位偏移与端点样式在这里同样生效：虚线按变换后的线段长度切分， 所以缩放会同时放大虚线间隔。
#### `Graphics::DrawLine`（方法）

```cpp
void DrawLine(const Pen& pen, Point start, Point end) noexcept
```

用画笔连接两个 Point 的重载，等价于按分量调用整数坐标版本。

- 参数 `pen`：提供颜色与线宽的画笔，非拥有引用。
- 参数 `start`：线段起点（整数像素坐标）。
- 参数 `end`：线段终点（整数像素坐标）。
#### `Graphics::FillRectangle`（方法）

```cpp
void FillRectangle(const Brush& brush, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
```

用画刷填充矩形区域；宽或高非正时不绘制，每个像素的颜色由画刷逐点采样决定。

- 参数 `brush`：提供颜色的画刷，非拥有引用；渐变画刷按像素位置取色。
- 参数 `x`：矩形左上角横坐标（用户空间像素）。
- 参数 `y`：矩形左上角纵坐标。
- 参数 `width`：矩形宽度（像素）；小于等于 0 直接返回。
- 参数 `height`：矩形高度（像素）；小于等于 0 直接返回。
- 说明：单位矩阵时按整数扫描线填充；非单位矩阵时把四个角点变换到设备空间后按多边形填充， 因此旋转 / 缩放 / 斜切后的矩形会被正确填充（含抗锯齿边缘）。
#### `Graphics::FillRectangle`（方法）

```cpp
void FillRectangle(const Brush& brush, const Rectangle& rectangle) noexcept
```

用画刷填充 Rectangle 描述的区域，等价于按分量调用整数坐标版本。

- 参数 `brush`：提供颜色的画刷，非拥有引用。
- 参数 `rectangle`：要填充的矩形；宽或高非正时无效果。
#### `Graphics::FillRectangle`（方法）

```cpp
void FillRectangle(Color color, const Rectangle& rectangle) noexcept
```

用纯色填充矩形的便捷重载，内部构造临时 SolidBrush 后委托画刷版本。

- 参数 `color`：纯色填充色，含 alpha 通道。
- 参数 `rectangle`：要填充的矩形；宽或高非正时无效果。
#### `Graphics::DrawRectangle`（方法）

```cpp
void DrawRectangle(const Pen& pen, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
```

用画笔描出矩形的四条边，最右列与最下行分别为 x+width-1 和 y+height-1；宽或高非正时不绘制。

- 参数 `pen`：提供颜色、线宽与线型的画笔，非拥有引用。
- 参数 `x`：矩形左上角横坐标（用户空间像素）。
- 参数 `y`：矩形左上角纵坐标。
- 参数 `width`：矩形宽度（像素）；小于等于 0 直接返回。
- 参数 `height`：矩形高度（像素）；小于等于 0 直接返回。
- 说明：单位矩阵时按"上、下、左、右"的顺序逐边调用线型化描边，因此虚线沿每条边独立切分； 非单位矩阵时把四个角点变换到设备空间后用 DrawPolygon 闭合描边， 因此边框会随旋转 / 缩放变形。
#### `Graphics::DrawRectangle`（方法）

```cpp
void DrawRectangle(const Pen& pen, const Rectangle& rectangle) noexcept
```

用画笔描出 Rectangle 的边框，等价于按分量调用整数坐标版本。

- 参数 `pen`：提供颜色与线宽的画笔，非拥有引用。
- 参数 `rectangle`：要描边的矩形；宽或高非正时无效果。
#### `Graphics::FillEllipse`（方法）

```cpp
void FillEllipse(const Brush& brush, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
```

用画刷填充椭圆内部，以外接矩形为准；超出位图的像素由填充内核裁剪，宽或高非正时不绘制。

- 参数 `brush`：提供颜色的画刷，非拥有引用；渐变画刷按像素位置取色。
- 参数 `x`：外接矩形左上角横坐标（用户空间像素）。
- 参数 `y`：外接矩形左上角纵坐标。
- 参数 `width`：外接矩形宽度（像素）；非正时不绘制。
- 参数 `height`：外接矩形高度（像素）；非正时不绘制。
- 说明：单位矩阵时用解析式逐像素判定（椭圆精确）；非单位矩阵时按 64 段参数采样轮廓、 变换后作为多边形填充，因此旋转后的椭圆仍是椭圆（近似）。
#### `Graphics::FillEllipse`（方法）

```cpp
void FillEllipse(const Brush& brush, const Rectangle& rectangle) noexcept
```

用画刷填充 Rectangle 外接框内的椭圆，等价于按分量调用整数坐标版本。

- 参数 `brush`：提供颜色的画刷，非拥有引用。
- 参数 `rectangle`：椭圆的外接矩形；宽或高非正时无效果。
#### `Graphics::DrawEllipse`（方法）

```cpp
void DrawEllipse(const Pen& pen, Int32 x, Int32 y, Int32 width, Int32 height) noexcept
```

逐行求椭圆左右端点并连接相邻行以描出轮廓；纯实线时始终为硬边，且只用画笔颜色、忽略其线宽。

- 参数 `pen`：提供颜色与线型的画笔，非拥有引用；纯实线 + 平端点时 Width 不参与计算。
- 参数 `x`：外接矩形左上角横坐标（用户空间像素）。
- 参数 `y`：外接矩形左上角纵坐标。
- 参数 `width`：外接矩形宽度（像素）；非正时不绘制。
- 参数 `height`：外接矩形高度（像素）；非正时不绘制。
- 说明：纯实线 + 平端点 + 单位矩阵时沿用逐行端点算法，结果与引入线型体系之前逐像素一致； 设置了虚线或非平端点（甚至单位矩阵）时改为 64 段参数采样后逐段描边，此时线宽与虚线都生效。 非单位矩阵时同样走采样描边，轮廓随变换正确变形。
#### `Graphics::DrawEllipse`（方法）

```cpp
void DrawEllipse(const Pen& pen, const Rectangle& rectangle) noexcept
```

用画笔描出 Rectangle 外接框内的椭圆，等价于按分量调用整数坐标版本。

- 参数 `pen`：提供颜色与线型的画笔，非拥有引用；纯实线时只用颜色，忽略线宽。
- 参数 `rectangle`：椭圆的外接矩形；宽或高非正时无效果。
#### `Graphics::DrawArc`（方法）

```cpp
void DrawArc(const Pen& pen, Int32 x, Int32 y, Int32 width, Int32 height, Float32 startAngle, Float32 sweepAngle) noexcept
```

对应 Graphics.DrawArc：角度按度，0 度指向 +X，顺时针为正（与 .NET 一致）

- 参数 `pen`：提供颜色与线宽的画笔，非拥有引用。
- 参数 `x`：外接矩形左上角横坐标（用户空间像素）。
- 参数 `y`：外接矩形左上角纵坐标。
- 参数 `width`：外接矩形宽度（像素）；非正时不绘制。
- 参数 `height`：外接矩形高度（像素）；非正时不绘制。
- 参数 `startAngle`：起始角（度）；0 度指向 +X，顺时针为正。
- 参数 `sweepAngle`：扫过角（度）；负值表示逆时针。
- 说明：纯实线 + 平端点 + 单位矩阵时按椭圆参数式逐段连成折线，结果与引入线型体系之前逐像素一致； 设置了虚线或非平端点时改为 64 段采样后逐段线型化描边（此时虚线沿弧长切分）。 非单位矩阵时同样按 64 段采样后逐点变换再描边，因此旋转后的圆弧跟随变换。
#### `Graphics::DrawArc`（方法）

```cpp
void DrawArc(const Pen& pen, const Rectangle& rectangle, Float32 startAngle, Float32 sweepAngle) noexcept
```

按 Rectangle 外接框绘制椭圆弧，等价于按分量调用角度版本。

- 参数 `pen`：提供颜色与线宽的画笔，非拥有引用。
- 参数 `rectangle`：椭圆的外接矩形；宽或高非正时不绘制。
- 参数 `startAngle`：起始角（度）；0 度指向 +X，顺时针为正，可为负值或超过 360。
- 参数 `sweepAngle`：扫过角（度）；负值表示逆时针。
#### `Graphics::FillPie`（方法）

```cpp
void FillPie(const Brush& brush, Int32 x, Int32 y, Int32 width, Int32 height, Float32 startAngle, Float32 sweepAngle) noexcept
```

对应 Graphics.FillPie；角度约定同 DrawArc，扫角绝对值不小于 360 度时填满整个椭圆。

- 参数 `brush`：提供颜色的画刷；本实现只取 brush.GetColor()，渐变画刷不生效。
- 参数 `x`：外接矩形左上角横坐标（用户空间像素）。
- 参数 `y`：外接矩形左上角纵坐标。
- 参数 `width`：外接矩形宽度（像素）；非正时不绘制。
- 参数 `height`：外接矩形高度（像素）；非正时不绘制。
- 参数 `startAngle`：起始角（度），0 度指向 +X，顺时针为正。
- 参数 `sweepAngle`：扫过角（度），负值表示逆时针。
- 说明：单位矩阵时按解析式逐像素判定；非单位矩阵时把"圆心 + 64 段弧点"变换后作为多边形填充。
#### `Graphics::FillPie`（方法）

```cpp
void FillPie(const Brush& brush, const Rectangle& rectangle, Float32 startAngle, Float32 sweepAngle) noexcept
```

按 Rectangle 外接框填充扇形，角度约定同 DrawArc；扫角绝对值不小于 360 度时退化为整个椭圆。

- 参数 `brush`：提供颜色的画刷；本实现只取 brush.GetColor()，渐变画刷不生效。
- 参数 `rectangle`：椭圆的外接矩形；宽或高非正时不绘制。
- 参数 `startAngle`：起始角（度），0 度指向 +X，顺时针为正。
- 参数 `sweepAngle`：扫过角（度），负值表示逆时针；绝对值不小于 360 时填满整个椭圆。
#### `Graphics::PointInPolygon`（方法）

```cpp
static bool PointInPolygon(const Point* points, ASL::SizeType count, Float32 x, Float32 y) noexcept
```

奇偶规则点在多边形内判定

#### `Graphics::FillPolygon`（方法）

```cpp
void FillPolygon(const Brush& brush, const Point* points, ASL::SizeType count) noexcept
```

用画刷按奇偶规则填充多边形；指针为空或顶点少于 3 个时不绘制。

- 参数 `brush`：提供颜色的画刷，非拥有引用；按像素位置逐点采样。
- 参数 `points`：顶点数组，至少含 count 个元素；可为 nullptr，此时直接返回。
- 参数 `count`：顶点数；小于 3 时不绘制。
- 说明：非单位矩阵时先把每个顶点变换到设备空间，再按变换后的多边形填充， 因此缩放、旋转、斜切都正确作用在形状上（抗锯齿采样在设备像素上进行）。
#### `Graphics::DrawPolygon`（方法）

```cpp
void DrawPolygon(const Pen& pen, const Point* points, ASL::SizeType count) noexcept
```

依次连接相邻顶点并闭合回首点，描出多边形轮廓；指针为空或顶点少于 2 个时不绘制。

- 参数 `pen`：提供颜色、线宽与线型的画笔，非拥有引用。
- 参数 `points`：顶点数组，至少含 count 个元素；可为 nullptr，此时直接返回。
- 参数 `count`：顶点数；小于 2 时不绘制。
- 说明：非单位矩阵时先把顶点变换到设备空间，再逐段绘制变换后的折线并闭合。 每条边各自调用线型化描边，因此虚线沿每条边重新切分；拐角处按 LineJoin 补连接形状（线宽大于 1 时）。
#### `Graphics::DrawImage`（方法）

```cpp
void DrawImage(const Bitmap& source, Int32 x, Int32 y) noexcept
```

把源位图逐像素混合到目标位图的 (x, y) 处；源像素经 source-over 混合，越界部分被裁剪。

- 参数 `source`：源位图，非拥有引用；不随 Graphics 销毁，绘制期间必须有效。
- 参数 `x`：目标区域左上角的横坐标（用户空间像素），可为负值使左侧被裁剪。
- 参数 `y`：目标区域左上角的纵坐标（用户空间像素），可为负值使上方被裁剪。
- 说明：单位矩阵时按 1:1 逐像素混合，结果与直接读源位图完全一致（内部等价于把整幅源图绘制到 同尺寸目标矩形的最近邻路径，每个目标像素只对应一个源像素）。非单位矩阵时按目标像素最近邻采样： 轴对齐的平移与缩放在变换后四角的包围盒内铺图（平移只位移、缩放按比例改变尺寸）；矩阵含旋转或斜切时 退化为同一包围盒内的轴对齐绘制，这是**近似**——像素不会随图像一起旋转。
#### `Graphics::DrawImage`（方法）

```cpp
void DrawImage(const Bitmap& source, const Rectangle& destination) noexcept
```

把整幅源位图缩放绘制到目标矩形（最近邻，保持旧行为）。

- 参数 `source`：源位图，非拥有引用，仅读取；为空时不绘制。
- 参数 `destination`：用户空间的目标矩形；宽或高非正时不绘制。
- 说明：等价于 `DrawImage(source, 整幅源图, destination, InterpolationMode::NearestNeighbor)`： 目标像素按逆映射取最近的源像素，因此放大呈块状、缩小会跳过部分源像素。变换处理与注释见四参数重载。
#### `Graphics::DrawImage`（方法）

```cpp
void DrawImage(const Bitmap& source, const Rectangle& destination, InterpolationMode mode) noexcept
```

把整幅源位图按指定重采样方式缩放绘制到目标矩形。

- 参数 `source`：源位图，非拥有引用，仅读取；为空时不绘制。
- 参数 `destination`：用户空间的目标矩形；宽或高非正时不绘制。
- 参数 `mode`：重采样方式；NearestNeighbor 保持块状硬边，Bilinear 放大平滑， HighQualityBilinear 在大幅缩小时先做一次 2x2 盒式降采样。
- 说明：变换处理与越界防御同四参数重载；矩阵含旋转或斜切时仍是包围盒近似。
#### `Graphics::DrawImage`（方法）

```cpp
void DrawImage(const Bitmap& source, const Rectangle& sourceRectangle, const Rectangle& destination, InterpolationMode mode = InterpolationMode::NearestNeighbor) noexcept
```

取源位图的一块区域（可裁剪）缩放绘制到目标矩形。

- 参数 `source`：源位图，非拥有引用，仅读取；为空时不绘制。
- 参数 `sourceRectangle`：要取的源区域（源图像素坐标）；宽或高非正时不绘制， 越界部分先与源图求交，完全无交集时不绘制。
- 参数 `destination`：用户空间的目标矩形；宽或高非正时不绘制。
- 参数 `mode`：重采样方式，默认最近邻。
- 说明：逆映射在源图像素空间进行：`sx = (x - destination.X) * 源宽 / 目标宽 + sourceRectangle.X`， 也就是说 sourceRectangle 的整体内容被拉伸（或压缩）到 destination 的整个范围内。 **变换**：destination 的四角先经当前变换映射成设备空间包围盒（取法见 TransformDestinationRect）， 再在包围盒内做上述逆映射。含旋转或斜切时只是包围盒近似，像素不会随图像一起旋转。 所有写入都经过 BlendPixel，因此 SetClip 设置的裁剪区自动生效，半透明像素按 source-over 混合。
#### `Graphics::DrawImage`（方法）

```cpp
void DrawImage(const Bitmap& source, const Rectangle& destination, const ImageAttributes& attributes, InterpolationMode mode = InterpolationMode::Bilinear) noexcept
```

先按 ImageAttributes 的颜色矩阵变换每个采样色，再把整幅源位图缩放绘制到目标矩形。

- 参数 `source`：源位图，非拥有引用，仅读取；为空时不绘制。
- 参数 `destination`：用户空间的目标矩形；宽或高非正时不绘制。
- 参数 `attributes`：颜色调整属性（反色 / 灰度 / 亮度 / 对比度 / 饱和度 / 着色或自定义矩阵）； 未设置矩阵时 Apply 原样返回，绘制结果与不带该参数的版本相同。
- 参数 `mode`：重采样方式，默认 Bilinear：颜色变换后通常追求平滑过渡。
- 说明：先采样、后变换颜色：插值发生在**原始**像素之间，因此反色叠加在插值结果上， 不会因为先反色再插值而在边缘出现不同的过渡色（线性矩阵下两者数学等价，但顺序固定便于预期）。 变换、裁剪与越界处理同其余重载；矩阵含旋转或斜切时仍是包围盒近似。
#### `Graphics::FillPath`（方法）

```cpp
void FillPath(const Drawing2D::GraphicsPath& path, const Brush& brush) noexcept
```

填充路径：跨全部图元按 FillMode 统一判定（Alternate 奇偶、Winding 非零环绕）。

- 参数 `path`：要填充的路径；先展平为若干图形，少于 3 个顶点的图形被忽略。
- 参数 `brush`：提供颜色的画刷，非拥有引用；填充时每个像素取画刷采样色。
- 说明：同一路径内的多个图元一起参与判定，因此嵌套轮廓能正确形成洞，语义与 `GraphicsPath::IsVisible` / `Region` 一致。非单位矩阵时先展平、逐点变换， 再用保留原始 FillMode 的临时路径交给同一套填充逻辑，不保留逐图元分支。
#### `Graphics::FillRegion`（方法）

```cpp
void FillRegion(const Drawing2D::Region& region, const Brush& brush) noexcept
```

描边路径 用区域作为填充形状（对应 Graphics.FillRegion）

- 参数 `region`：提供可见性判定的区域；按外接矩形逐像素测试 IsVisible。
- 参数 `brush`：提供颜色的画刷，非拥有引用。
#### `Graphics::FillRegion`（方法）

```cpp
void FillRegion(const Drawing2D::Region& region, Color color) noexcept
```

用纯色填充区域的便捷重载，内部构造临时 SolidBrush 后委托画刷版本。

- 参数 `region`：要填充的区域；外接矩形宽或高非正时无效果。
- 参数 `color`：纯色填充色，含 alpha 通道。
#### `Graphics::DrawPath`（方法）

```cpp
void DrawPath(const Drawing2D::GraphicsPath& path, const Pen& pen) noexcept
```

把路径展平后逐段描边；每个图形内相邻点相连，不同图形之间不连线。

- 参数 `path`：要描边的路径，先展平再绘制。
- 参数 `pen`：提供颜色、线宽与线型的画笔，非拥有引用。
- 说明：非单位矩阵时先展平、逐点变换，再用临时路径描边，因此路径会随变换变形。 每段都走线型化描边，所以虚线、端点与拐角连接样式对路径同样生效； 展平后的贝塞尔细分点也参与斜接计算，斜接比接近 1 时补角三角形很短，不会产生尖刺。
#### `Graphics::FillPath`（方法）

```cpp
void FillPath(const Drawing2D::GraphicsPath& path, Color color) noexcept
```

用纯色填充路径的便捷重载，内部构造临时 SolidBrush 后委托画刷版本。

- 参数 `path`：要填充的路径。
- 参数 `color`：纯色填充色，含 alpha 通道。
#### `Graphics::MeasureString`（方法）

```cpp
SizeF MeasureString(const String& text, const TrueTypeFont& font) const
```

TrueType 字体的度量（宽度按字形 advance 累加）

- 参数 `text`：要度量的文本；按 Unicode 码点累加字形 advance，换行不特殊处理。
- 参数 `font`：TrueType 字体；度量值来自字体自身的 advance width 与行高。
- 返回：宽为所有字形 advance 之和，高为字体行高；不含字距调整，也不做换行拆分。
#### `Graphics::MeasureString`（方法）

```cpp
SizeF MeasureString(const String& text, const Font& font) const noexcept
```

对应 Graphics.MeasureString（按"单元格 × 字符数"估算）

- 参数 `text`：要度量的文本；换行符 '\n' 会重置当前行并增加行数。
- 参数 `font`：内置点阵字体；缩放因子与行高取自 font。
- 返回：宽为最长行的像素宽度（单元格宽 × 字符数），高为行数 × 行高；仅供布局估算，不是精确字形度量。
#### `Graphics::DrawString`（方法）

```cpp
void DrawString(const String& text, const Font& font, const Brush& brush, Float32 x, Float32 y) noexcept
```

函数 `DrawString`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `font`：输入参数 `font`。
- 参数 `brush`：输入参数 `brush`。
- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 返回：操作结果。
#### `Graphics::DrawString`（方法）

```cpp
void DrawString(const String& text, const Font& font, const Brush& brush, Int32 x, Int32 y) noexcept
```

函数 `DrawString`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `font`：输入参数 `font`。
- 参数 `brush`：输入参数 `brush`。
- 参数 `x`：输入参数 `x`。
- 参数 `y`：输入参数 `y`。
- 返回：操作结果。
#### `Graphics::DrawString`（方法）

```cpp
void DrawString(const TrueTypeFont& font, const String& text, Color color, Float32 x, Float32 y)
```

TrueType 字体绘制：（x, y）是基线起点，支持换行与抗锯齿

- 参数 `font`：TrueType 字体；无效字体不绘制任何内容。
- 参数 `text`：要绘制的文本，支持换行；按字形 advance 推进。
- 参数 `color`：文字颜色，含 alpha 通道；按字形覆盖率混合。
- 参数 `x`：基线起点的横坐标（用户空间像素）。
- 参数 `y`：基线起点的纵坐标（用户空间像素）。
- 说明：非单位矩阵时只把基线起点变换到设备空间，字形本身仍按轴对齐位图绘制—— 因此平移与整体缩放（通过变换起点位置体现）有效，但文字不会随矩阵旋转或斜切。
#### `Graphics::DrawString`（方法）

```cpp
void DrawString(const TrueTypeFont& font, const String& text, Color color, Int32 x, Int32 y)
```

TrueType 绘制的整数坐标重载，等价于把 x、y 转为浮点后调用浮点版本。

- 参数 `font`：TrueType 字体；无效字体不绘制任何内容。
- 参数 `text`：要绘制的文本，支持换行；按字形 advance 推进。
- 参数 `color`：文字颜色，含 alpha 通道；按字形覆盖率混合。
- 参数 `x`：基线起点的横坐标（像素）。
- 参数 `y`：基线起点的纵坐标（像素）。
#### `Graphics::DrawString`（方法）

```cpp
void DrawString(const String& text, const Font& font, Color color, Float32 x, Float32 y) noexcept
```

对应 Graphics.DrawString：内置 5×7 点阵字体，支持缩放 / 加粗 / 倾斜 / 下划线

- 参数 `text`：要绘制的文本，支持换行；按单元格宽度推进。
- 参数 `font`：内置点阵字体，提供缩放、加粗、倾斜与下划线样式。
- 参数 `color`：文字颜色，含 alpha 通道。
- 参数 `x`：文本起点的横坐标（用户空间像素）。
- 参数 `y`：文本起点的纵坐标（用户空间像素），对应首行字形顶部。
- 说明：非单位矩阵时只变换文本起点，字形保持轴对齐——文字不会随矩阵旋转或斜切； 单位矩阵下行为与未引入变换时逐像素一致。
## ASL/Drawing/ImageAttributes.h

#### `ColorMatrix`（类型）

```cpp
struct ColorMatrix final {
```

5x5 颜色矩阵：把 [R G B A 1] 经一次仿射变换映射到新的 RGBA。

- 说明：行向量约定 out = in * matrix（见文件头布局图）。Values 默认是单位矩阵， 因此 `ColorMatrix m;` 表示"不做任何变换"。类型保持聚合体（aggregate）， 允许 `ColorMatrix{{...}, ...}` 直接列出 25 个系数。 平移量位于第 5 行 Values[4][0..3]（0..255 尺度）；第 5 列必须保持 [0 0 0 0 1]，否则常量项会被乘到被丢弃的齐次分量上。详见文件头说明。
#### `ColorMatrix::Identity`（方法）

```cpp
static ColorMatrix Identity() noexcept
```

返回单位矩阵（颜色原样通过）。

- 返回：对角线为 1、其余为 0 的矩阵。
#### `ColorMatrix::Grayscale`（方法）

```cpp
static ColorMatrix Grayscale(Float32 amount = 1.0f) noexcept
```

灰度：在"原色"与"亮度灰"之间按 amount 线性插值。

- 参数 `amount`：插值权重，会被 clamp 到 0..1：0 保持原色，1 完全变为亮度灰， 0.5 是两者的中点（而不是直接乘 0.5 的亮度）。
- 返回：三个输出通道都取 (1-amount)*自身 + amount*亮度 的矩阵。
- 说明：亮度用 Rec.601 系数 0.299/0.587/0.114，因此纯红 (255,0,0) 在 amount=1 时得到约 76 的灰。插值写法而不是"直接乘系数矩阵"，是为了让 中间值连续可调，且 amount=0 时矩阵严格等于单位矩阵。
#### `ColorMatrix::Invert`（方法）

```cpp
static ColorMatrix Invert() noexcept
```

反色：每个 RGB 通道变为 255 - v；alpha 不变。

- 返回：对角 -1、RGB 平移 +255 的矩阵。
#### `ColorMatrix::Brightness`（方法）

```cpp
static ColorMatrix Brightness(Float32 factor) noexcept
```

亮度：RGB 各乘 factor（线性缩放，1 为原值）；alpha 不变。

- 参数 `factor`：缩放系数。0 得到黑色，1 保持原值，大于 1 提亮；超过 255 的部分由 Apply 的 clamp 截断。负值会被 clamp 到 0（不产生负通道）。
- 返回：RGB 对角线为 max(factor, 0) 的矩阵。
#### `ColorMatrix::Contrast`（方法）

```cpp
static ColorMatrix Contrast(Float32 factor) noexcept
```

对比度：以 0.5（即 127.5）为中心对 RGB 做线性拉伸；alpha 不变。

- 参数 `factor`：拉伸系数。1 为原值，0 把所有 RGB 压到中灰 127.5（Apply 后约 128）， 大于 1 拉开明暗差；负值按 0 处理（保留"压平"语义，避免翻转）。
- 返回：对角为 factor、平移为 127.5*(1-factor) 的矩阵。
- 说明：推导：out = (in - 0.5)*factor + 0.5 = in*factor + 0.5*(1-factor)， 平移量按 0..255 尺度写出来就是 127.5*(1-factor)。
#### `ColorMatrix::Saturation`（方法）

```cpp
static ColorMatrix Saturation(Float32 factor) noexcept
```

饱和度：0 等于灰度，1 保持原色，大于 1 增强色彩；alpha 不变。

- 参数 `factor`：饱和度系数。0 退化为 Rec.601 亮度灰（与 Grayscale(1) 结果一致）， 1 为单位变换，2 把偏离灰的分量放大一倍。负值按 0 处理。
- 返回：按亮度系数与 factor 构造的矩阵。
- 说明：行向量布局下每一行是"某个输入通道对 R/G/B 的贡献"： 对角是 factor 加回的原分量，非对角是把该通道亮度信息注入其它通道的 (1-factor)*luma 项，因此 factor=0 时三行都退化为同一组亮度系数。
#### `ColorMatrix::Tint`（方法）

```cpp
static ColorMatrix Tint(Float32 r, Float32 g, Float32 b) noexcept
```

着色：把 RGB 分别乘上给定通道乘子；alpha 不变。

- 参数 `r`：R 通道乘子（1 为不变，0 为去掉红色成分）。
- 参数 `g`：G 通道乘子。
- 参数 `b`：B 通道乘子。
- 返回：对角线为 (r, g, b) 的矩阵。
- 说明：乘子不做 clamp 也不取绝对值：负值会把通道翻到负半轴， 最终仍由 Apply 的 clamp 截断，需要"染色"以外的行为请直接用矩阵。
#### `ColorMatrix::Multiply`（方法）

```cpp
ColorMatrix Multiply(const ColorMatrix& other) const noexcept
```

矩阵相乘，语义是"先应用自身，再应用 other"。

- 参数 `other`：后应用的变换。
- 返回：乘积矩阵 this * other。
- 说明：因为约定 out = in * M，链式变换的顺序与书写顺序一致： V * (A * B) = (V * A) * B，所以 A.Multiply(B) 表示先 A 后 B。 在"平移位于第 5 行、第 5 列为 [0 0 0 0 1]"的前提下，普通 5x5 乘积 就是仿射复合，平移量无需做额外的尺度换算（两边的平移都是 0..255）。
#### `ImageAttributes`（类型）

```cpp
class ImageAttributes final {
```

颜色调整属性：持有一个可选的 ColorMatrix，并提供按矩阵处理单个颜色 / 整张位图的能力。

- 说明：未设置矩阵时视为"单位变换"：Apply 直接返回原值，且不分配新位图。 设置矩阵后，GetColorMatrix 返回的总是当前有效的矩阵（清除后回到单位矩阵）， 因此调用方不需要区分"没有矩阵"与"单位矩阵"两种取值。 全部接口不抛业务异常。
#### `ImageAttributes::SetColorMatrix`（方法）

```cpp
void SetColorMatrix(const ColorMatrix& matrix) noexcept
```

设置颜色矩阵；之后 Apply 会按它变换，直到 ClearColorMatrix / Reset。

- 参数 `matrix`：要安装的矩阵，按值拷贝，调用方后续修改不影响本对象。
#### `ImageAttributes::ClearColorMatrix`（方法）

```cpp
void ClearColorMatrix() noexcept
```

清除颜色矩阵，等价于恢复单位变换。

#### `ImageAttributes::HasColorMatrix`（方法）

```cpp
bool HasColorMatrix() const noexcept
```

是否设置了矩阵（单位矩阵被显式设置时也返回 true）。

- 返回：设置过矩阵返回 true。
#### `ImageAttributes::GetColorMatrix`（方法）

```cpp
const ColorMatrix& GetColorMatrix() const noexcept
```

读取当前矩阵；未设置时返回单位矩阵。

- 返回：矩阵的常量引用，生命周期与本对象相同。
#### `ImageAttributes::SetGrayscale`（方法）

```cpp
void SetGrayscale(Float32 amount = 1.0f) noexcept
```

设为灰度矩阵，语义同 ColorMatrix::Grayscale。

- 参数 `amount`：0 原色，1 全灰，中间值线性插值。
#### `ImageAttributes::SetInvert`（方法）

```cpp
void SetInvert() noexcept
```

设为反色矩阵。

#### `ImageAttributes::SetBrightness`（方法）

```cpp
void SetBrightness(Float32 factor) noexcept
```

设为亮度缩放矩阵。

- 参数 `factor`：线性乘子，1 为原值。
#### `ImageAttributes::SetContrast`（方法）

```cpp
void SetContrast(Float32 factor) noexcept
```

设为对比度矩阵（以 0.5 为中心拉伸）。

- 参数 `factor`：拉伸系数，1 为原值。
#### `ImageAttributes::SetSaturation`（方法）

```cpp
void SetSaturation(Float32 factor) noexcept
```

设为饱和度矩阵。

- 参数 `factor`：0 灰度、1 原色、大于 1 增强。
#### `ImageAttributes::SetTint`（方法）

```cpp
void SetTint(Float32 r, Float32 g, Float32 b) noexcept
```

设为通道着色矩阵。

- 参数 `r`：R 通道乘子。
- 参数 `g`：G 通道乘子。
- 参数 `b`：B 通道乘子。
#### `ImageAttributes::Reset`（方法）

```cpp
void Reset() noexcept
```

回到初始状态：矩阵复位为单位矩阵并清除"已设置"标志。

#### `ImageAttributes::Apply`（方法）

```cpp
Color Apply(Color color) const noexcept
```

对单个颜色应用矩阵，包含 alpha 与平移量，结果 clamp 到 0..255。

- 参数 `color`：输入颜色，各通道按 0..255 理解。
- 返回：变换后的颜色；未设置矩阵时原样返回输入。
- 说明：先在 0..1 空间求值（输入分量与平移量都除以 255），再乘回 255 并 clamp， 这样加法不会在 0..255 空间里提前溢出。四舍五入而非截断，避免连续 变换时逐次向下丢精度。alpha 是否变化取决于矩阵：内置快捷矩阵都保持 alpha 不变，自定义矩阵可以改写它。
#### `ImageAttributes::Apply`（方法）

```cpp
Bitmap Apply(const Bitmap& source) const
```

对整张位图的副本应用矩阵；原图不变，尺寸与像素格式保持一致。

- 参数 `source`：源位图，不会被修改。
- 返回：变换后的新位图；未设置矩阵时返回源位图的深拷贝。
- 说明：通过 Bitmap 的深拷贝构造 + 可写 PixelData() 视图逐像素改写， 因此调用方拿到的结果与原图完全脱钩（改结果不会影响源图）。 本函数自身不抛异常；只有深拷贝分配失败时会向上传播 bad_alloc。 空位图（宽或高为 0）直接返回空拷贝，不进入循环。
## ASL/Drawing/ImageFormat.h

#### `ImageFormat`（类型）

```cpp
enum class ImageFormat : UInt8 {
```

与 System.Drawing.Imaging.ImageFormat 对应

#### `Bmp`（枚举值）

```cpp
Bmp = 0
```

枚举值 `Bmp`。

#### `Gif`（枚举值）

```cpp
Gif = 1
```

枚举值 `Gif`。

#### `Icon`（枚举值）

```cpp
Icon = 2
```

枚举值 `Icon`。

#### `Jpeg`（枚举值）

```cpp
Jpeg = 3
```

枚举值 `Jpeg`。

#### `Png`（枚举值）

```cpp
Png = 4
```

枚举值 `Png`。

#### `Tiff`（枚举值）

```cpp
Tiff = 5
```

枚举值 `Tiff`。

#### `Wmf`（枚举值）

```cpp
Wmf = 6
```

枚举值 `Wmf`。

#### `Emf`（枚举值）

```cpp
Emf = 7
```

枚举值 `Emf`。

#### `Tga`（枚举值）

```cpp
Tga = 8
```

枚举值 `Tga`。

#### `Unknown`（枚举值）

```cpp
Unknown = 255
```

枚举值 `Unknown`。

#### `ImageFormatInfo`（类型）

```cpp
class ImageFormatInfo {
```

类型 `ImageFormatInfo`：职责与用法见下列公开成员。

#### `ImageFormatInfo::Detect`（方法）

```cpp
static ImageFormat Detect(const Byte* data, ASL::SizeType length) noexcept
```

按魔数判断格式

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImageFormatInfo::FromExtension`（方法）

```cpp
static ImageFormat FromExtension(const String& path) noexcept
```

由扩展名推断（.png/.bmp/.jpg/.jpeg/.gif/.tif/.tiff/.ico）

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImageFormatInfo::CanEncode`（方法）

```cpp
static bool CanEncode(ImageFormat format) noexcept
```

本库能写出的格式

- 参数 `format`：目标格式。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImageFormatInfo::CanDecode`（方法）

```cpp
static bool CanDecode(ImageFormat format) noexcept
```

本库能读入的格式

- 参数 `format`：目标格式。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImageFormatInfo::Extension`（方法）

```cpp
static const char* Extension(ImageFormat format) noexcept
```

提供 `Extension` 相关的功能；具体语义见实现。

- 参数 `format`：目标格式。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImageFormatInfo::MimeType`（方法）

```cpp
static const char* MimeType(ImageFormat format) noexcept
```

与 .NET 的 ImageFormat.MimeType 对应

- 参数 `format`：目标格式。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ImageFormatInfo::ToString`（方法）

```cpp
static String ToString(ImageFormat format)
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `format`：目标格式。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Drawing/Primitives.h

#### `Point`（类型）

```cpp
struct Point {
```

类型 `Point`：职责与用法见下列公开成员。

#### `Point::X`（字段）

```cpp
Int32 X
```

保存 `X` 的状态；类型与取值范围见声明。

#### `Point::Y`（字段）

```cpp
Int32 Y
```

保存 `Y` 的状态；类型与取值范围见声明。

#### `Point::Point`（方法）

```cpp
constexpr Point() noexcept : X(0), Y(0)
```

提供 `Point` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Point::Point`（方法）

```cpp
constexpr Point(Int32 x, Int32 y) noexcept : X(x), Y(y)
```

提供 `Point` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Point::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Point::Equals`（方法）

```cpp
constexpr bool Equals(const Point& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Point::operator`（方法）

```cpp
constexpr bool operator==(const Point& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Point::operator`（方法）

```cpp
constexpr bool operator!=(const Point& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Point::operator`（方法）

```cpp
constexpr Point operator+(const Point& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Point::operator`（方法）

```cpp
constexpr Point operator-(const Point& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Point::Offset`（方法）

```cpp
constexpr void Offset(Int32 dx, Int32 dy) noexcept
```

对应 Point.Offset(int, int)

- 参数 `dx`：其类型与用途由方法签名决定。
- 参数 `dy`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Point::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `PointF`（类型）

```cpp
struct PointF {
```

类型 `PointF`：职责与用法见下列公开成员。

#### `PointF::X`（字段）

```cpp
Float32 X
```

保存 `X` 的状态；类型与取值范围见声明。

#### `PointF::Y`（字段）

```cpp
Float32 Y
```

保存 `Y` 的状态；类型与取值范围见声明。

#### `PointF::PointF`（方法）

```cpp
constexpr PointF() noexcept : X(0.0f), Y(0.0f)
```

提供 `PointF` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PointF::PointF`（方法）

```cpp
constexpr PointF(Float32 x, Float32 y) noexcept : X(x), Y(y)
```

提供 `PointF` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PointF::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PointF::Equals`（方法）

```cpp
constexpr bool Equals(const PointF& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PointF::operator`（方法）

```cpp
constexpr bool operator==(const PointF& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `PointF::operator`（方法）

```cpp
constexpr bool operator!=(const PointF& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `PointF::operator`（方法）

```cpp
constexpr PointF operator+(const PointF& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `PointF::operator`（方法）

```cpp
constexpr PointF operator-(const PointF& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Size`（类型）

```cpp
struct Size {
```

类型 `Size`：职责与用法见下列公开成员。

#### `Size::Width`（字段）

```cpp
Int32 Width
```

保存 `Width` 的状态；类型与取值范围见声明。

#### `Size::Height`（字段）

```cpp
Int32 Height
```

保存 `Height` 的状态；类型与取值范围见声明。

#### `Size::Size`（方法）

```cpp
constexpr Size() noexcept : Width(0), Height(0)
```

返回 `Size` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Size::Size`（方法）

```cpp
constexpr Size(Int32 width, Int32 height) noexcept : Width(width), Height(height)
```

返回 `Size` 表示的计数或容量；空对象返回 0。

- 参数 `width`：宽度（元素或像素列数）。
- 参数 `height`：高度（元素或像素行数）。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `Size::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Size::Equals`（方法）

```cpp
constexpr bool Equals(const Size& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Size::operator`（方法）

```cpp
constexpr bool operator==(const Size& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Size::operator`（方法）

```cpp
constexpr bool operator!=(const Size& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Size::operator`（方法）

```cpp
constexpr Size operator+(const Size& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Size::operator`（方法）

```cpp
constexpr Size operator-(const Size& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Size::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SizeF`（类型）

```cpp
struct SizeF {
```

类型 `SizeF`：职责与用法见下列公开成员。

#### `SizeF::Width`（字段）

```cpp
Float32 Width
```

保存 `Width` 的状态；类型与取值范围见声明。

#### `SizeF::Height`（字段）

```cpp
Float32 Height
```

保存 `Height` 的状态；类型与取值范围见声明。

#### `SizeF::SizeF`（方法）

```cpp
constexpr SizeF() noexcept : Width(0.0f), Height(0.0f)
```

返回 `SizeF` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SizeF::SizeF`（方法）

```cpp
constexpr SizeF(Float32 width, Float32 height) noexcept : Width(width), Height(height)
```

返回 `SizeF` 表示的计数或容量；空对象返回 0。

- 参数 `width`：宽度（元素或像素列数）。
- 参数 `height`：高度（元素或像素行数）。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `SizeF::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SizeF::operator`（方法）

```cpp
constexpr bool operator==(const SizeF& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SizeF::operator`（方法）

```cpp
constexpr bool operator!=(const SizeF& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Rectangle`（类型）

```cpp
struct Rectangle {
```

类型 `Rectangle`：职责与用法见下列公开成员。

#### `Rectangle::X`（字段）

```cpp
Int32 X
```

保存 `X` 的状态；类型与取值范围见声明。

#### `Rectangle::Y`（字段）

```cpp
Int32 Y
```

保存 `Y` 的状态；类型与取值范围见声明。

#### `Rectangle::Width`（字段）

```cpp
Int32 Width
```

保存 `Width` 的状态；类型与取值范围见声明。

#### `Rectangle::Height`（字段）

```cpp
Int32 Height
```

保存 `Height` 的状态；类型与取值范围见声明。

#### `Rectangle::Rectangle`（方法）

```cpp
constexpr Rectangle() noexcept : X(0), Y(0), Width(0), Height(0)
```

提供 `Rectangle` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::Rectangle`（方法）

```cpp
constexpr Rectangle(Int32 x, Int32 y, Int32 width, Int32 height) noexcept : X(x) , Y(y) , Width(width) , Height(height)
```

提供 `Rectangle` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 参数 `width`：宽度（元素或像素列数）。
- 参数 `height`：高度（元素或像素行数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::Rectangle`（方法）

```cpp
constexpr Rectangle(Point location, Size size) noexcept : X(location.X) , Y(location.Y) , Width(size.Width) , Height(size.Height)
```

提供 `Rectangle` 相关的功能；具体语义见实现。

- 参数 `location`：其类型与用途由方法签名决定。
- 参数 `size`：大小（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::FromLTRB`（方法）

```cpp
static constexpr Rectangle FromLTRB(Int32 left, Int32 top, Int32 right, Int32 bottom) noexcept
```

从输入构造或解析出 `FromLTRB` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `top`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `bottom`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::Left`（方法）

```cpp
constexpr Int32 Left() const noexcept
```

提供 `Left` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::Top`（方法）

```cpp
constexpr Int32 Top() const noexcept
```

提供 `Top` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Rectangle::Right`（方法）

```cpp
constexpr Int32 Right() const noexcept
```

提供 `Right` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::Bottom`（方法）

```cpp
constexpr Int32 Bottom() const noexcept
```

提供 `Bottom` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::Location`（方法）

```cpp
constexpr Point Location() const noexcept
```

提供 `Location` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rectangle::GetSize`（方法）

```cpp
constexpr Size GetSize() const noexcept
```

获取 `GetSize` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Rectangle::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::Equals`（方法）

```cpp
constexpr bool Equals(const Rectangle& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::operator`（方法）

```cpp
constexpr bool operator==(const Rectangle& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Rectangle::operator`（方法）

```cpp
constexpr bool operator!=(const Rectangle& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Rectangle::Contains`（方法）

```cpp
constexpr bool Contains(Int32 x, Int32 y) const noexcept
```

对应 Rectangle.Contains(Point)

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::Contains`（方法）

```cpp
constexpr bool Contains(const Point& point) const noexcept
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `point`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::Contains`（方法）

```cpp
constexpr bool Contains(const Rectangle& other) const noexcept
```

对应 Rectangle.Contains(Rectangle)

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::IntersectsWith`（方法）

```cpp
constexpr bool IntersectsWith(const Rectangle& other) const noexcept
```

对应 Rectangle.IntersectsWith

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::Intersect`（方法）

```cpp
Rectangle Intersect(const Rectangle& other) const noexcept
```

对应 Rectangle.Intersect：不相交时返回空矩形

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::Inflate`（方法）

```cpp
void Inflate(Int32 widthAmount, Int32 heightAmount) noexcept
```

对应 Rectangle.Inflate(int, int)

- 参数 `widthAmount`：其类型与用途由方法签名决定。
- 参数 `heightAmount`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::Offset`（方法）

```cpp
void Offset(Int32 dx, Int32 dy) noexcept
```

对应 Rectangle.Offset(int, int)

- 参数 `dx`：其类型与用途由方法签名决定。
- 参数 `dy`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rectangle::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `RectangleF`（类型）

```cpp
struct RectangleF {
```

类型 `RectangleF`：职责与用法见下列公开成员。

#### `RectangleF::X`（字段）

```cpp
Float32 X
```

保存 `X` 的状态；类型与取值范围见声明。

#### `RectangleF::Y`（字段）

```cpp
Float32 Y
```

保存 `Y` 的状态；类型与取值范围见声明。

#### `RectangleF::Width`（字段）

```cpp
Float32 Width
```

保存 `Width` 的状态；类型与取值范围见声明。

#### `RectangleF::Height`（字段）

```cpp
Float32 Height
```

保存 `Height` 的状态；类型与取值范围见声明。

#### `RectangleF::RectangleF`（方法）

```cpp
constexpr RectangleF() noexcept : X(0.0f), Y(0.0f), Width(0.0f), Height(0.0f)
```

提供 `RectangleF` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RectangleF::RectangleF`（方法）

```cpp
constexpr RectangleF(Float32 x, Float32 y, Float32 width, Float32 height) noexcept : X(x) , Y(y) , Width(width) , Height(height)
```

提供 `RectangleF` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 参数 `width`：宽度（元素或像素列数）。
- 参数 `height`：高度（元素或像素行数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RectangleF::FromLTRB`（方法）

```cpp
static constexpr RectangleF FromLTRB(Float32 left, Float32 top, Float32 right, Float32 bottom) noexcept
```

从输入构造或解析出 `FromLTRB` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `top`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `bottom`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RectangleF::Left`（方法）

```cpp
constexpr Float32 Left() const noexcept
```

提供 `Left` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RectangleF::Top`（方法）

```cpp
constexpr Float32 Top() const noexcept
```

提供 `Top` 相关的功能；具体语义见实现。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RectangleF::Right`（方法）

```cpp
constexpr Float32 Right() const noexcept
```

提供 `Right` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RectangleF::Bottom`（方法）

```cpp
constexpr Float32 Bottom() const noexcept
```

提供 `Bottom` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RectangleF::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RectangleF::Contains`（方法）

```cpp
constexpr bool Contains(Float32 x, Float32 y) const noexcept
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Drawing/Quantization.h

#### `MedianCut`（类型）

```cpp
class MedianCut final {
```

中位切分量化。

#### `MedianCut::QuantizedImage`（类型）

```cpp
struct QuantizedImage final {
```

量化结果。

#### `MedianCut::QuantizedImage::Palette`（字段）

```cpp
Collections::List<UInt32> Palette
```

调色板，每项为 ARGB 颜色，顺序稳定。

#### `MedianCut::QuantizedImage::Indices`（字段）

```cpp
Collections::List<UInt8> Indices
```

与输入像素一一对应的调色板下标。

#### `MedianCut::Quantize`（方法）

```cpp
static QuantizedImage Quantize(const UInt32* pixels, SizeType count, SizeType maxColors)
```

把真彩色像素量化为不超过 色的索引图。

- 参数 `pixels`：ARGB 像素数组。
- 参数 `count`：像素数。
- 参数 `maxColors`：目标颜色数，会被夹到 1..256。
- 返回：调色板与索引；输入为空时两者都为空。
#### `MedianCut::MapToPalette`（方法）

```cpp
static void MapToPalette(const UInt32* pixels, SizeType count, const Collections::List<UInt32>& palette, Collections::List<UInt8>& indices)
```

把像素映射到给定调色板（不修改调色板）。

- 参数 `pixels`：ARGB 像素数组。
- 参数 `count`：像素数。
- 参数 `palette`：调色板，最多 256 项。
- 参数 `indices`：输出索引列表（会被重置）。
## ASL/Drawing/RasterPerfKernels.h

#### `RasterPerfKernels`（类型）

```cpp
class RasterPerfKernels final {
```

光栅像素缩放与编码内核。

#### `RasterPerfKernels::RasterPerfKernels`（方法）

```cpp
RasterPerfKernels()
```

静态类，禁止实例化。

#### `RasterPerfKernels::RasterPerfKernelsPrefixSum`（方法）

```cpp
static void RasterPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
#### `RasterPerfKernels::RasterPerfKernelsEncodeHex`（方法）

```cpp
static void RasterPerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `RasterPerfKernels::RasterPerfKernelsCountByte`（方法）

```cpp
static SizeType RasterPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/Drawing/TrueType.h

#### `TrueTypeFont`（类型）

```cpp
class TrueTypeFont {
```

类型 `TrueTypeFont`：职责与用法见下列公开成员。

#### `TrueTypeFont::GlyphBitmap`（类型）

```cpp
struct GlyphBitmap {
```

字形覆盖度位图

#### `TrueTypeFont::GlyphBitmap::Width`（字段）

```cpp
Int32 Width
```

保存 `Width` 的状态；类型与取值范围见声明。

#### `TrueTypeFont::GlyphBitmap::Height`（字段）

```cpp
Int32 Height
```

保存 `Height` 的状态；类型与取值范围见声明。

#### `TrueTypeFont::GlyphBitmap::OffsetX`（字段）

```cpp
Int32 OffsetX = 0; // 相对笔位置的水平偏移（像素）
```

字段 `OffsetX`：保存所属类型的状态。

#### `TrueTypeFont::GlyphBitmap::OffsetY`（字段）

```cpp
Int32 OffsetY = 0; // 相对基线向上为负
```

字段 `OffsetY`：保存所属类型的状态。

#### `TrueTypeFont::GlyphBitmap::Advance`（字段）

```cpp
Float32 Advance = 0.0f
```

保存 `Advance` 的状态；类型与取值范围见声明。

#### `TrueTypeFont::TrueTypeFont`（方法）

```cpp
TrueTypeFont()
```

提供 `TrueTypeFont` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::LoadFromFile`（方法）

```cpp
static Memory::SharedPointer<TrueTypeFont> LoadFromFile(const String& path)
```

执行 `LoadFromFile` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::LoadFromMemory`（方法）

```cpp
static Memory::SharedPointer<TrueTypeFont> LoadFromMemory( Collections::List<Byte> data)
```

函数 `LoadFromMemory`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 返回：操作结果。
#### `TrueTypeFont::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TrueTypeFont::FamilyName`（方法）

```cpp
const String& FamilyName() const noexcept
```

提供 `FamilyName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::SubfamilyName`（方法）

```cpp
const String& SubfamilyName() const noexcept
```

子家族名（name 表 nameID 2，如 Regular / Bold / Italic）。

- 返回：子家族名；字体未提供时为空串。
#### `TrueTypeFont::IsBoldStyle`（方法）

```cpp
bool IsBoldStyle() const noexcept
```

是否粗体（子家族名含 bold / black / heavy / semibold）。

- 返回：判定结果。
#### `TrueTypeFont::IsItalicStyle`（方法）

```cpp
bool IsItalicStyle() const noexcept
```

是否斜体（子家族名含 italic / oblique）。

- 返回：判定结果。
#### `TrueTypeFont::GlyphCount`（方法）

```cpp
ASL::SizeType GlyphCount() const noexcept
```

提供 `GlyphCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::UnitsPerEm`（方法）

```cpp
ASL::SizeType UnitsPerEm() const noexcept
```

提供 `UnitsPerEm` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::PixelSize`（方法）

```cpp
Float32 PixelSize() const noexcept
```

字号（像素 em 高度）—— 成员不能叫 Size()，否则会遮蔽 ASL::SizeType 类型名

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::SetSize`（方法）

```cpp
void SetSize(Float32 value) noexcept
```

设置 `SetSize` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::Ascent`（方法）

```cpp
Float32 Ascent() const noexcept
```

基线到行顶（像素，正数）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::Descent`（方法）

```cpp
Float32 Descent() const noexcept
```

基线到行底（像素，正数）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::LineHeight`（方法）

```cpp
Float32 LineHeight() const noexcept
```

提供 `LineHeight` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::GlyphIndex`（方法）

```cpp
UInt32 GlyphIndex(UInt32 codePoint) const
```

提供 `GlyphIndex` 相关的功能；具体语义见实现。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::LookupBmpGlyph`（方法）

```cpp
UInt32 LookupBmpGlyph(UInt32 codePoint) const
```

BMP 子表（format 0/4/6）查字形。

- 参数 `codePoint`：码点。
- 返回：字形编号；未命中为 0。
#### `TrueTypeFont::LookupFormat12Glyph`（方法）

```cpp
UInt32 LookupFormat12Glyph(UInt32 codePoint) const
```

format 12（分段覆盖）查字形。

- 参数 `codePoint`：码点。
- 返回：字形编号；未命中为 0。
#### `TrueTypeFont::AdvanceWidth`（方法）

```cpp
Float32 AdvanceWidth(UInt32 glyphIndex) const
```

提供 `AdvanceWidth` 相关的功能；具体语义见实现。

- 参数 `glyphIndex`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::MeasureWidth`（方法）

```cpp
Float32 MeasureWidth(const String& text) const
```

执行计算并返回结果；复杂度与边界条件见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::Rasterize`（方法）

```cpp
GlyphBitmap Rasterize(UInt32 glyphIndex) const
```

提供 `Rasterize` 相关的功能；具体语义见实现。

- 参数 `glyphIndex`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TrueTypeFont::DecodeCodePoint`（方法）

```cpp
static UInt32 DecodeCodePoint(const String& text, ASL::SizeType& index)
```

解一个 UTF-8 码点并前进 index（供绘制端复用）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Drawing/Codecs/BmpCodec.h

#### `BmpCodec`（类型）

```cpp
class BmpCodec {
```

类型 `BmpCodec`：职责与用法见下列公开成员。

#### `BmpCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

解码；成功时填充 width / height / pixels（0xAARRGGBB）

#### `BmpCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output)
```

编码为 32bpp BI_RGB、自下而上的 BMP

#### `BmpCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output)
```

编码为 32bpp BI_RGB、自下而上的 BMP（List 兼容入口）

## ASL/Drawing/Codecs/GifCodec.h

#### `GifCodec`（类型）

```cpp
class GifCodec {
```

类型 `GifCodec`：职责与用法见下列公开成员。

#### `GifCodec::QuantizedImage`（类型）

```cpp
struct QuantizedImage {
```

颜色量化结果

#### `GifCodec::QuantizedImage::x00RRGGBB`（字段）

```cpp
Collections::List<UInt32> palette; // 0x00RRGGBB
```

字段 `x00RRGGBB`：保存所属类型的状态。

#### `GifCodec::QuantizedImage::indices`（字段）

```cpp
Collections::List<Byte> indices
```

保存 `indices` 的状态；类型与取值范围见声明。

#### `GifCodec::QuantizedImage::hasTransparency`（字段）

```cpp
bool hasTransparency = false
```

保存 `hasTransparency` 的状态；类型与取值范围见声明。

#### `GifCodec::QuantizedImage::transparentIndex`（字段）

```cpp
Byte transparentIndex
```

保存 `transparentIndex` 的状态；类型与取值范围见声明。

#### `GifCodec::Quantize`（方法）

```cpp
static QuantizedImage Quantize(Collections::Span<const UInt32> pixels, ASL::SizeType limit)
```

收集唯一颜色；超过上限时用中位切分（median cut）压缩到 limit 种

#### `GifCodec::Quantize`（方法）

```cpp
static QuantizedImage Quantize(const Collections::List<UInt32>& pixels, ASL::SizeType limit)
```

收集唯一颜色（List 兼容入口）

#### `GifCodec::EncodeLzw`（方法）

```cpp
static void EncodeLzw(const Collections::List<Byte>& indices, Int32 minCodeSize, Collections::List<Byte>& output)
```

LZW 编码为 GIF 的子块序列

#### `GifCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output)
```

编码 GIF89a（单帧、可选透明色）

#### `GifCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output)
```

编码 GIF89a（List 兼容入口）

#### `GifCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

解码 GIF 第一帧

## ASL/Drawing/Codecs/IconCodec.h

#### `IconCodec`（类型）

```cpp
class IconCodec {
```

类型 `IconCodec`：职责与用法见下列公开成员。

#### `IconCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output)
```

编码为单张 PNG-in-ICO

#### `IconCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output)
```

编码为单张 PNG-in-ICO（List 兼容入口）

#### `IconCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

解码 ICO 中面积最大的一张

## ASL/Drawing/Codecs/JpegCodec.h

#### `JpegCodec`（类型）

```cpp
class JpegCodec {
```

类型 `JpegCodec`：职责与用法见下列公开成员。

#### `JpegCodec::ZigZag`（字段）

```cpp
static constexpr Int32 ZigZag[64] = { 0, 1, 8, 16, 9, 2, 3, 10, 17, 24, 32, 25, 18, 11, 4, 5, 12, 19, 26, 33, 40, 48, 41, 34, 27, 20, 13, 6, 7, 14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23, 30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63 }
```

自然顺序 → zigzag 顺序的索引表

#### `JpegCodec::QuantLuminance`（字段）

```cpp
static constexpr Int32 QuantLuminance[64] = { 16, 11, 10, 16, 24, 40, 51, 61, 12, 12, 14, 19, 26, 58, 60, 55, 14, 13, 16, 24, 40, 57, 69, 56, 14, 17, 22, 29, 51, 87, 80, 62, 18, 22, 37, 56, 68, 109, 103, 77, 24, 35, 55, 64, 81, 104, 113, 92, 49, 64, 78, 87, 103, 121, 120, 101, 72, 92, 95, 98, 112...
```

标准亮度量化表（zigzag 顺序）

#### `JpegCodec::QuantChrominance`（字段）

```cpp
static constexpr Int32 QuantChrominance[64] = { 17, 18, 24, 47, 99, 99, 99, 99, 18, 21, 26, 66, 99, 99, 99, 99, 24, 26, 56, 99, 99, 99, 99, 99, 47, 66, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 99, 9...
```

标准色度量化表（zigzag 顺序）

#### `JpegCodec::DcLumaBits`（字段）

```cpp
static constexpr UInt8 DcLumaBits[16] = { 0, 1, 5, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0 }
```

标准 Huffman 表（Annex K.3）：长度 1..16 的码字个数

#### `JpegCodec::DcChromaBits`（字段）

```cpp
static constexpr UInt8 DcChromaBits[16] = { 0, 3, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0 }
```

字段 `DcChromaBits`：保存所属类型的状态。

#### `JpegCodec::AcLumaBits`（字段）

```cpp
static constexpr UInt8 AcLumaBits[16] = { 0, 2, 1, 3, 3, 2, 4, 3, 5, 5, 4, 4, 0, 0, 1, 0x7D }
```

字段 `AcLumaBits`：保存所属类型的状态。

#### `JpegCodec::AcChromaBits`（字段）

```cpp
static constexpr UInt8 AcChromaBits[16] = { 0, 2, 1, 2, 4, 4, 3, 4, 7, 5, 4, 4, 0, 1, 2, 0x77 }
```

字段 `AcChromaBits`：保存所属类型的状态。

#### `JpegCodec::DcValues`（字段）

```cpp
static constexpr UInt8 DcValues[12] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 }
```

字段 `DcValues`：保存所属类型的状态。

#### `JpegCodec::AcLumaValues`（字段）

```cpp
static constexpr UInt8 AcLumaValues[162] = { 0x01, 0x02, 0x03, 0x00, 0x04, 0x11, 0x05, 0x12, 0x21, 0x31, 0x41, 0x06, 0x13, 0x51, 0x61, 0x07, 0x22, 0x71, 0x14, 0x32, 0x81, 0x91, 0xA1, 0x08, 0x23, 0x42, 0xB1, 0xC1, 0x15, 0x52, 0xD1, 0xF0, 0x24, 0x33, 0x62, 0x72, 0x82, 0x09, 0x0A, 0x16, 0x17, 0x18, ...
```

亮度 AC 系数的哈夫曼符号到值（Table F.2 的取值序列）。

#### `JpegCodec::AcChromaValues`（字段）

```cpp
static constexpr UInt8 AcChromaValues[162] = { 0x00, 0x01, 0x02, 0x03, 0x11, 0x04, 0x05, 0x21, 0x31, 0x06, 0x12, 0x41, 0x51, 0x07, 0x61, 0x71, 0x13, 0x22, 0x32, 0x81, 0x08, 0x14, 0x42, 0x91, 0xA1, 0xB1, 0xC1, 0x09, 0x23, 0x33, 0x52, 0xF0, 0x15, 0x62, 0x72, 0xD1, 0x0A, 0x16, 0x24, 0x34, 0xE1, 0x25...
```

色度 AC 系数的哈夫曼符号到值（Table F.2 的取值序列）。

#### `JpegCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Int32 quality, Collections::List<Byte>& output)
```

函数 `Encode`：按参数完成对应操作。

- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `pixels`：输入参数 `pixels`。
- 参数 `quality`：输入参数 `quality`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `JpegCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Int32 quality, Collections::List<Byte>& output)
```

函数 `Encode`：按参数完成对应操作。

- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `pixels`：输入参数 `pixels`。
- 参数 `quality`：输入参数 `quality`。
- 参数 `output`：输入参数 `output`。
- 返回：操作结果。
#### `JpegCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

函数 `Decode`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
## ASL/Drawing/Codecs/MetafileCodec.h

#### `ReadU16`（方法）

```cpp
inline UInt16 ReadU16(const Byte* data) noexcept
```

执行 `ReadU16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadI16`（方法）

```cpp
inline Int16 ReadI16(const Byte* data) noexcept
```

执行 `ReadI16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadU32`（方法）

```cpp
inline UInt32 ReadU32(const Byte* data) noexcept
```

执行 `ReadU32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadI32`（方法）

```cpp
inline Int32 ReadI32(const Byte* data) noexcept
```

执行 `ReadI32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `data`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FromColorRef`（方法）

```cpp
inline Color FromColorRef(UInt32 colorRef) noexcept
```

从输入构造或解析出 `FromColorRef` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `colorRef`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToColorRef`（方法）

```cpp
inline UInt32 ToColorRef(Color color) noexcept
```

执行 `ToColorRef` 定义的操作；具体语义见实现。

- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Pack`（方法）

```cpp
inline UInt32 Pack(Color color) noexcept
```

执行 `Pack` 定义的操作；具体语义见实现。

- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteU16`（方法）

```cpp
inline void WriteU16(Collections::List<Byte>& output, UInt16 value)
```

执行 `WriteU16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteU32`（方法）

```cpp
inline void WriteU32(Collections::List<Byte>& output, UInt32 value)
```

执行 `WriteU32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteI16`（方法）

```cpp
inline void WriteI16(Collections::List<Byte>& output, Int32 value)
```

执行 `WriteI16` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `WriteI32`（方法）

```cpp
inline void WriteI32(Collections::List<Byte>& output, Int32 value)
```

执行 `WriteI32` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster`（类型）

```cpp
class Raster {
```

类型 `Raster`：职责与用法见下列公开成员。

#### `Raster::Raster`（方法）

```cpp
Raster(Int32 rasterWidth, Int32 rasterHeight) : width(rasterWidth) , height(rasterHeight) , pixels(nullptr) , pixelCount(0)
```

提供 `Raster` 相关的功能；具体语义见实现。

- 参数 `rasterWidth`：其类型与用途由方法签名决定。
- 参数 `rasterHeight`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::~Raster`（方法）

```cpp
~Raster()
```

释放像素缓冲。

#### `Raster::Raster`（方法）

```cpp
Raster(const Raster&)
```

像素缓冲独占，禁止拷贝（本类只在回放栈上局部使用）。

#### `Raster::operator`（方法）

```cpp
Raster& operator=(const Raster&)
```

像素缓冲独占，禁止拷贝。

#### `Raster::Clear`（方法）

```cpp
void Clear(Color color) noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::SetPixel`（方法）

```cpp
void SetPixel(Int32 x, Int32 y, Color color) noexcept
```

设置 `SetPixel` 对应的值；校验与副作用见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::FillRect`（方法）

```cpp
void FillRect(Int32 left, Int32 top, Int32 right, Int32 bottom, Color color) noexcept
```

提供 `FillRect` 相关的功能；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `top`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `bottom`：其类型与用途由方法签名决定。
- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::Line`（方法）

```cpp
void Line(Int32 x0, Int32 y0, Int32 x1, Int32 y1, Color color) noexcept
```

提供 `Line` 相关的功能；具体语义见实现。

- 参数 `x0`：其类型与用途由方法签名决定。
- 参数 `y0`：其类型与用途由方法签名决定。
- 参数 `x1`：其类型与用途由方法签名决定。
- 参数 `y1`：其类型与用途由方法签名决定。
- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::FillEllipse`（方法）

```cpp
void FillEllipse(Int32 left, Int32 top, Int32 right, Int32 bottom, Color color) noexcept
```

提供 `FillEllipse` 相关的功能；具体语义见实现。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `top`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `bottom`：其类型与用途由方法签名决定。
- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::EllipseOutline`（方法）

```cpp
void EllipseOutline(Int32 left, Int32 top, Int32 right, Int32 bottom, Color color) noexcept
```

函数 `EllipseOutline`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `top`：输入参数 `top`。
- 参数 `right`：输入参数 `right`。
- 参数 `bottom`：输入参数 `bottom`。
- 参数 `color`：输入参数 `color`。
- 返回：操作结果。
#### `Raster::FillPolygon`（方法）

```cpp
void FillPolygon(const Collections::List<Point>& points, Color color) noexcept
```

提供 `FillPolygon` 相关的功能；具体语义见实现。

- 参数 `points`：其类型与用途由方法签名决定。
- 参数 `color`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::DrawPolyline`（方法）

```cpp
void DrawPolyline(const Collections::List<Point>& points, Color color, bool closed) noexcept
```

函数 `DrawPolyline`：按参数完成对应操作。

- 参数 `points`：输入参数 `points`。
- 参数 `color`：输入参数 `color`。
- 参数 `closed`：输入参数 `closed`。
- 返回：操作结果。
#### `Raster::DrawText`（方法）

```cpp
void DrawText(Int32 x, Int32 y, const String& text, Color color, Int32 scale) noexcept
```

用内置 5×7 点阵画一行文本（scale 为整数放大倍数）

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `color`：其类型与用途由方法签名决定。
- 参数 `scale`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::Width`（方法）

```cpp
Int32 Width() const noexcept
```

提供 `Width` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::Height`（方法）

```cpp
Int32 Height() const noexcept
```

提供 `Height` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raster::CopyTo`（方法）

```cpp
void CopyTo(Collections::List<UInt32>& output) const
```

提供 `CopyTo` 相关的功能；具体语义见实现。

- 参数 `output`：输出缓冲；成功时被写入结果。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `State`（类型）

```cpp
struct State {
```

类型 `State`：职责与用法见下列公开成员。

#### `State::windowOrgX`（字段）

```cpp
Int32 windowOrgX
```

保存 `windowOrgX` 的状态；类型与取值范围见声明。

#### `State::windowOrgY`（字段）

```cpp
Int32 windowOrgY
```

保存 `windowOrgY` 的状态；类型与取值范围见声明。

#### `State::windowExtX`（字段）

```cpp
Int32 windowExtX
```

保存 `windowExtX` 的状态；类型与取值范围见声明。

#### `State::windowExtY`（字段）

```cpp
Int32 windowExtY
```

保存 `windowExtY` 的状态；类型与取值范围见声明。

#### `State::viewportOrgX`（字段）

```cpp
Int32 viewportOrgX
```

保存 `viewportOrgX` 的状态；类型与取值范围见声明。

#### `State::viewportOrgY`（字段）

```cpp
Int32 viewportOrgY
```

保存 `viewportOrgY` 的状态；类型与取值范围见声明。

#### `State::viewportExtX`（字段）

```cpp
Int32 viewportExtX
```

保存 `viewportExtX` 的状态；类型与取值范围见声明。

#### `State::viewportExtY`（字段）

```cpp
Int32 viewportExtY
```

保存 `viewportExtY` 的状态；类型与取值范围见声明。

#### `State::offsetX`（字段）

```cpp
Int32 offsetX
```

保存 `offsetX` 的状态；类型与取值范围见声明。

#### `State::offsetY`（字段）

```cpp
Int32 offsetY
```

保存 `offsetY` 的状态；类型与取值范围见声明。

#### `State::MapX`（方法）

```cpp
Float32 MapX(Float32 x) const noexcept
```

提供 `MapX` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `State::MapY`（方法）

```cpp
Float32 MapY(Float32 y) const noexcept
```

提供 `MapY` 相关的功能；具体语义见实现。

- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GdiObject`（类型）

```cpp
struct GdiObject {
```

类型 `GdiObject`：职责与用法见下列公开成员。

#### `GdiObject::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

类型 `Kind`：职责与用法见下列公开成员。

#### `GdiObject::None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `GdiObject::Pen`（枚举值）

```cpp
Pen = 1
```

枚举值 `Pen`。

#### `GdiObject::Brush`（枚举值）

```cpp
Brush = 2
```

枚举值 `Brush`。

#### `GdiObject::kind`（字段）

```cpp
Kind kind = Kind::None
```

保存 `kind` 的状态；类型与取值范围见声明。

#### `GdiObject::Color`（方法）

```cpp
Color color = Color(255, 0, 0, 0)
```

保存 `color` 的状态；类型与取值范围见声明。

#### `GdiObject::width`（字段）

```cpp
Float32 width = 1.0f
```

保存 `width` 的状态；类型与取值范围见声明。

#### `GdiObject::style`（字段）

```cpp
UInt16 style
```

保存 `style` 的状态；类型与取值范围见声明。

#### `AddObject`（方法）

```cpp
inline void AddObject(Collections::List<GdiObject>& objects, const GdiObject& object)
```

把新对象放进第一个空槽位（GDI 的对象表就是这么复用索引的）

- 参数 `objects`：其类型与用途由方法签名决定。
- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bounds`（类型）

```cpp
struct Bounds {
```

类型 `Bounds`：职责与用法见下列公开成员。

#### `Bounds::minX`（字段）

```cpp
Int32 minX = 0x7FFFFFFF
```

保存 `minX` 的状态；类型与取值范围见声明。

#### `Bounds::minY`（字段）

```cpp
Int32 minY = 0x7FFFFFFF
```

保存 `minY` 的状态；类型与取值范围见声明。

#### `Bounds::maxX`（字段）

```cpp
Int32 maxX = -0x7FFFFFFF
```

保存 `maxX` 的状态；类型与取值范围见声明。

#### `Bounds::maxY`（字段）

```cpp
Int32 maxY = -0x7FFFFFFF
```

保存 `maxY` 的状态；类型与取值范围见声明。

#### `Bounds::Add`（方法）

```cpp
void Add(Int32 x, Int32 y) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bounds::AddRect`（方法）

```cpp
void AddRect(Int32 left, Int32 top, Int32 right, Int32 bottom) noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `top`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `bottom`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Bounds::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `WmfCodec`（类型）

```cpp
class WmfCodec {
```

类型 `WmfCodec`：职责与用法见下列公开成员。

#### `WmfCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

函数 `Decode`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
#### `WmfCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output)
```

把位图编码为 WMF（逐行游程 → RECTANGLE 记录）

#### `WmfCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output)
```

把位图编码为 WMF（List 兼容入口）

#### `EmfCodec`（类型）

```cpp
class EmfCodec {
```

类型 `EmfCodec`：职责与用法见下列公开成员。

#### `EmfCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

函数 `Decode`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `pixels`：输入参数 `pixels`。
- 返回：操作结果。
#### `EmfCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output)
```

把位图写成 EMF（HEADER + STRETCHDIBITS + EOF）

#### `EmfCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output)
```

把位图写成 EMF（List 兼容入口）

## ASL/Drawing/Codecs/PngCodec.h

#### `PngCodec`（类型）

```cpp
class PngCodec {
```

类型 `PngCodec`：职责与用法见下列公开成员。

#### `PngCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output)
```

编码为 PNG（8 位 RGBA）

#### `PngCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output)
```

编码为 PNG（List 兼容入口）

#### `PngCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

解码 PNG

## ASL/Drawing/Codecs/TgaCodec.h

#### `TgaCodec`（类型）

```cpp
class TgaCodec final {
```

TGA 编解码。

#### `TgaCodec::LooksLikeTga`（方法）

```cpp
static bool LooksLikeTga(const Byte* data, SizeType length) noexcept
```

按头部字段判断是否像 TGA（不做解码）。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 返回：头部自洽时 true。
#### `TgaCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

解码 TGA 到 ARGB 像素（左上角原点、行优先）。

- 参数 `data`：数据起点。
- 参数 `length`：字节数。
- 参数 `width`：输出宽度。
- 参数 `height`：输出高度。
- 参数 `pixels`：输出像素。
- 返回：格式不支持或数据截断时 false。
#### `TgaCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output, bool useRle = true)
```

编码为 TGA（32 位 BGRA、自上而下）。

- 参数 `width`：宽度。
- 参数 `height`：高度。
- 参数 `pixels`：ARGB 像素，长度至少 width*height。
- 参数 `output`：输出字节。
- 参数 `useRle`：是否使用 RLE 压缩，默认开启。
#### `TgaCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output, bool useRle = true)
```

编码为 TGA（List 兼容入口）。

- 参数 `width`：宽度。
- 参数 `height`：高度。
- 参数 `pixels`：ARGB 像素，长度至少 width*height。
- 参数 `output`：输出字节。
- 参数 `useRle`：是否使用 RLE 压缩，默认开启。
## ASL/Drawing/Codecs/TiffCodec.h

#### `TiffCodec`（类型）

```cpp
class TiffCodec {
```

类型 `TiffCodec`：职责与用法见下列公开成员。

#### `TiffCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, Collections::Span<const UInt32> pixels, Collections::List<Byte>& output)
```

编码为 baseline RGB TIFF

#### `TiffCodec::Encode`（方法）

```cpp
static void Encode(Int32 width, Int32 height, const Collections::List<UInt32>& pixels, Collections::List<Byte>& output)
```

编码为 baseline RGB TIFF（List 兼容入口）

#### `TiffCodec::Decode`（方法）

```cpp
static bool Decode(const Byte* data, ASL::SizeType length, Int32& width, Int32& height, Collections::List<UInt32>& pixels)
```

解码 baseline TIFF

## ASL/Drawing/Drawing2D/GradientBrush.h

#### `WrapMode`（类型）

```cpp
enum class WrapMode : UInt8 {
```

类型 `WrapMode`：职责与用法见下列公开成员。

#### `Tile`（枚举值）

```cpp
Tile = 0
```

枚举值 `Tile`。

#### `TileFlipX`（枚举值）

```cpp
TileFlipX = 1
```

枚举值 `TileFlipX`。

#### `TileFlipY`（枚举值）

```cpp
TileFlipY = 2
```

枚举值 `TileFlipY`。

#### `TileFlipXY`（枚举值）

```cpp
TileFlipXY = 3
```

枚举值 `TileFlipXY`。

#### `Clamp`（枚举值）

```cpp
Clamp = 4
```

枚举值 `Clamp`。

#### `Repeat`（枚举值）

```cpp
Repeat = 5
```

超出 [0,1] 后按 1 取模循环，例如 1.5 取 0.5。

#### `Mirror`（枚举值）

```cpp
Mirror = 6
```

超出 [0,1] 后做三角波往返，例如 1.5 取 0.5、2.5 取 0.5。

#### `ColorBlend`（类型）

```cpp
class ColorBlend {
```

类型 `ColorBlend`：职责与用法见下列公开成员。

#### `ColorBlend::ColorBlend`（方法）

```cpp
ColorBlend()
```

提供 `ColorBlend` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ColorBlend::ColorBlend`（方法）

```cpp
explicit ColorBlend(Int32 count)
```

提供 `ColorBlend` 相关的功能；具体语义见实现。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ColorBlend::Colors`（方法）

```cpp
Collections::List<Color>& Colors() noexcept
```

提供 `Colors` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ColorBlend::Colors`（方法）

```cpp
const Collections::List<Color>& Colors() const noexcept
```

提供 `Colors` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ColorBlend::Positions`（方法）

```cpp
Collections::List<Float32>& Positions() noexcept
```

提供 `Positions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ColorBlend::Positions`（方法）

```cpp
const Collections::List<Float32>& Positions() const noexcept
```

提供 `Positions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ColorBlend::Count`（方法）

```cpp
Int32 Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Lerp`（方法）

```cpp
inline Color Lerp(Color from, Color to, Float32 t) noexcept
```

执行 `Lerp` 定义的操作；具体语义见实现。

- 参数 `from`：其类型与用途由方法签名决定。
- 参数 `to`：其类型与用途由方法签名决定。
- 参数 `t`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SampleBlend`（方法）

```cpp
inline Color SampleBlend(const ColorBlend& blend, Color fallback, Float32 t, WrapMode wrap) noexcept
```

在 ColorBlend 上按位置插值（位置必须升序）

#### `LinearGradientBrush`（类型）

```cpp
class LinearGradientBrush final : public Brush {
```

类型 `LinearGradientBrush`：职责与用法见下列公开成员。

#### `LinearGradientBrush::LinearGradientBrush`（方法）

```cpp
LinearGradientBrush(const PointF& start, const PointF& end, Color color1, Color color2) : Brush(color1) , startPoint(start) , endPoint(end)
```

提供 `LinearGradientBrush` 相关的功能；具体语义见实现。

- 参数 `start`：其类型与用途由方法签名决定。
- 参数 `end`：其类型与用途由方法签名决定。
- 参数 `color1`：其类型与用途由方法签名决定。
- 参数 `color2`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::LinearGradientBrush`（方法）

```cpp
LinearGradientBrush(const Rectangle& rectangle, Color color1, Color color2, Float32 angleDegrees) : Brush(color1)
```

构造 `LinearGradientBrush`：按参数初始化实例。

- 参数 `rectangle`：输入参数 `rectangle`。
- 参数 `color1`：输入参数 `color1`。
- 参数 `color2`：输入参数 `color2`。
- 参数 `angleDegrees`：输入参数 `angleDegrees`。
#### `LinearGradientBrush::IsSolid`（方法）

```cpp
bool IsSolid() const noexcept override
```

判断 `IsSolid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `LinearGradientBrush::SampleColor`（方法）

```cpp
Color SampleColor(Float32 x, Float32 y) const noexcept override
```

提供 `SampleColor` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::Blend`（方法）

```cpp
ColorBlend& Blend() noexcept
```

提供 `Blend` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::Blend`（方法）

```cpp
const ColorBlend& Blend() const noexcept
```

提供 `Blend` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::SetBlend`（方法）

```cpp
void SetBlend(const ColorBlend& value)
```

设置 `SetBlend` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::Wrap`（方法）

```cpp
WrapMode Wrap() const noexcept
```

提供 `Wrap` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::SetWrapMode`（方法）

```cpp
void SetWrapMode(WrapMode value) noexcept
```

设置 `SetWrapMode` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::StartPoint`（方法）

```cpp
const PointF& StartPoint() const noexcept
```

提供 `StartPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `LinearGradientBrush::EndPoint`（方法）

```cpp
const PointF& EndPoint() const noexcept
```

提供 `EndPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush`（类型）

```cpp
class PathGradientBrush final : public Brush {
```

类型 `PathGradientBrush`：职责与用法见下列公开成员。

#### `PathGradientBrush::PathGradientBrush`（方法）

```cpp
explicit PathGradientBrush(const GraphicsPath& path) : Brush(Color(255, 0, 0, 0)) , bounds(path.GetBounds())
```

提供 `PathGradientBrush` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::IsSolid`（方法）

```cpp
bool IsSolid() const noexcept override
```

判断 `IsSolid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `PathGradientBrush::SampleColor`（方法）

```cpp
Color SampleColor(Float32 x, Float32 y) const noexcept override
```

提供 `SampleColor` 相关的功能；具体语义见实现。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::SetCenterColor`（方法）

```cpp
void SetCenterColor(Color value) noexcept
```

设置 `SetCenterColor` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::CenterColor`（方法）

```cpp
Color CenterColor() const noexcept
```

提供 `CenterColor` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::SetSurroundColors`（方法）

```cpp
void SetSurroundColors(const Collections::List<Color>& values)
```

设置 `SetSurroundColors` 对应的值；校验与副作用见实现。

- 参数 `values`：一组待处理的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::SurroundColors`（方法）

```cpp
Collections::List<Color>& SurroundColors() noexcept
```

提供 `SurroundColors` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::SetCenterPoint`（方法）

```cpp
void SetCenterPoint(const PointF& value) noexcept
```

设置 `SetCenterPoint` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::CenterPoint`（方法）

```cpp
const PointF& CenterPoint() const noexcept
```

提供 `CenterPoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::SetFocusScales`（方法）

```cpp
void SetFocusScales(Float32 scaleX, Float32 scaleY) noexcept
```

对应 PathGradientBrush.FocusScales：缩小高光范围

- 参数 `scaleX`：其类型与用途由方法签名决定。
- 参数 `scaleY`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::Bounds`（方法）

```cpp
const RectangleF& Bounds() const noexcept
```

提供 `Bounds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PathGradientBrush::SetBorderColor`（方法）

```cpp
void SetBorderColor(Color value) noexcept
```

设置 `SetBorderColor` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RadialGradientBrush`（类型）

```cpp
class RadialGradientBrush final : public Brush {
```

椭圆径向渐变画刷：按归一化半径在内外两色之间线性插值。

- 说明：归一化半径 t = sqrt(((x-cx)/rx)^2 + ((y-cy)/ry)^2)，t=0 取内色、t>=1 取外色； 颜色插值复用 `Implementation::Lerp`，alpha 与 RGB 同步插值。
#### `RadialGradientBrush::RadialGradientBrush`（方法）

```cpp
RadialGradientBrush(Float32 centerX, Float32 centerY, Float32 radiusX, Float32 radiusY, Color innerColor, Color outerColor) noexcept : Brush(innerColor)
```

构造椭圆径向渐变，内外色与椭圆半径一次给定。

- 参数 `centerX`：椭圆中心横坐标（用户空间像素）。
- 参数 `centerY`：椭圆中心纵坐标。
- 参数 `radiusX`：横向半径；小于等于 0 时整幅退化为外色。
- 参数 `radiusY`：纵向半径；小于等于 0 时整幅退化为外色。
- 参数 `innerColor`：中心处颜色，含 alpha 通道。
- 参数 `outerColor`：归一化半径达到 1 处的颜色，含 alpha 通道。
#### `RadialGradientBrush::RadialGradientBrush`（方法）

```cpp
RadialGradientBrush(Float32 centerX, Float32 centerY, Float32 radius, Color innerColor, Color outerColor) noexcept : RadialGradientBrush(centerX, centerY, radius, radius, innerColor, outerColor)
```

构造同心圆形式的径向渐变，等价于 radiusX 与 radiusY 都取 radius 的椭圆版本。

- 参数 `centerX`：圆心横坐标（用户空间像素）。
- 参数 `centerY`：圆心纵坐标。
- 参数 `radius`：半径；小于等于 0 时整幅退化为外色。
- 参数 `innerColor`：中心处颜色，含 alpha 通道。
- 参数 `outerColor`：归一化半径达到 1 处的颜色，含 alpha 通道。
#### `RadialGradientBrush::CenterX`（方法）

```cpp
Float32 CenterX() const noexcept
```

取椭圆中心的横坐标。

- 返回：构造或 SetCenter 设定的横坐标（用户空间像素）。
#### `RadialGradientBrush::CenterY`（方法）

```cpp
Float32 CenterY() const noexcept
```

取椭圆中心的纵坐标。

- 返回：构造或 SetCenter 设定的纵坐标（用户空间像素）。
#### `RadialGradientBrush::RadiusX`（方法）

```cpp
Float32 RadiusX() const noexcept
```

取横向半径。

- 返回：横向半径；非正表示渐变已退化为外色。
#### `RadialGradientBrush::RadiusY`（方法）

```cpp
Float32 RadiusY() const noexcept
```

取纵向半径。

- 返回：纵向半径；非正表示渐变已退化为外色。
#### `RadialGradientBrush::InnerColor`（方法）

```cpp
Color InnerColor() const noexcept
```

取中心处颜色。

- 返回：t=0 时返回的颜色，含 alpha 通道。
#### `RadialGradientBrush::OuterColor`（方法）

```cpp
Color OuterColor() const noexcept
```

取边缘处颜色。

- 返回：t 钳到 1 时返回的颜色，含 alpha 通道。
#### `RadialGradientBrush::SetCenter`（方法）

```cpp
void SetCenter(Float32 x, Float32 y) noexcept
```

移动渐变中心，半径与颜色保持不变。

- 参数 `x`：新的中心横坐标。
- 参数 `y`：新的中心纵坐标。
#### `RadialGradientBrush::SetRadius`（方法）

```cpp
void SetRadius(Float32 rx, Float32 ry) noexcept
```

同时设置横纵半径，可把圆渐变改成椭圆渐变。

- 参数 `rx`：新的横向半径；小于等于 0 时整幅退化为外色。
- 参数 `ry`：新的纵向半径；小于等于 0 时整幅退化为外色。
#### `RadialGradientBrush::SetColors`（方法）

```cpp
void SetColors(Color inner, Color outer) noexcept
```

替换内外两色，之后采样立即按新颜色插值。

- 参数 `inner`：新的中心色，含 alpha 通道。
- 参数 `outer`：新的边缘色，含 alpha 通道。
#### `RadialGradientBrush::SetFocusScale`（方法）

```cpp
void SetFocusScale(Float32 scale) noexcept
```

把采样点向中心收缩的比例：0 为无偏移（高光占满整个椭圆），越大高光越小、同一位置越接近外色。

- 参数 `scale`：焦点偏移比例，钳到 [0, 0.99]；内部按 t/(1-scale) 计算，避免除零。
#### `RadialGradientBrush::FocusScale`（方法）

```cpp
Float32 FocusScale() const noexcept
```

取当前焦点偏移比例。

- 返回：构造后的默认值 0，或 SetFocusScale 钳位后的值，范围 [0, 0.99]。
#### `RadialGradientBrush::SetWrapMode`（方法）

```cpp
void SetWrapMode(WrapMode mode) noexcept
```

设置归一化半径超出 [0,1] 之后的处理方式。

- 参数 `mode`：Clamp 取外色、Repeat 按 1 取模、Mirror 三角波往返；默认 Clamp。
#### `RadialGradientBrush::GetWrapMode`（方法）

```cpp
WrapMode GetWrapMode() const noexcept
```

取当前的边缘外处理方式。

- 返回：构造后的默认值 `WrapMode::Clamp`，或 SetWrapMode 设定的值。
#### `RadialGradientBrush::IsSolid`（方法）

```cpp
bool IsSolid() const noexcept override
```

标识本画刷不是纯色，调用方不能拿 GetColor 代替逐像素采样。

- 返回：恒为 `false`。
#### `RadialGradientBrush::SampleColor`（方法）

```cpp
Color SampleColor(Float32 x, Float32 y) const noexcept override
```

按归一化椭圆半径取色，供 Graphics 逐像素填充时调用。

- 参数 `x`：采样点横坐标（用户空间像素，可为小数）。
- 参数 `y`：采样点纵坐标。
- 返回：该点处的颜色；半径非正或 t 已钳到边界时返回外色。
- 说明：先算 t，再乘 1/(1-focusScale) 做焦点偏移，随后按 WrapMode 折叠到 [0,1]， 最后在内外色之间做含 alpha 的线性插值；全程无分配，标记 noexcept。
## ASL/Drawing/Drawing2D/GraphicsPath.h

#### `FillMode`（类型）

```cpp
enum class FillMode : UInt8 {
```

类型 `FillMode`：职责与用法见下列公开成员。

#### `Alternate`（枚举值）

```cpp
Alternate = 0
```

枚举值 `Alternate`。

#### `Winding`（枚举值）

```cpp
Winding = 1
```

枚举值 `Winding`。

#### `PathPointType`（类型）

```cpp
enum class PathPointType : UInt8 {
```

路径点类型（与 .NET 的 PathPointType 对齐的子集）

#### `Start`（枚举值）

```cpp
Start = 0
```

枚举值 `Start`。

#### `Line`（枚举值）

```cpp
Line = 1
```

枚举值 `Line`。

#### `Bezier`（枚举值）

```cpp
Bezier = 3
```

枚举值 `Bezier`。

#### `Bezier3`（枚举值）

```cpp
Bezier3 = 3
```

枚举值 `Bezier3`。

#### `CloseSubpath`（枚举值）

```cpp
CloseSubpath = 0x80
```

枚举值 `CloseSubpath`。

#### `GraphicsPath`（类型）

```cpp
class GraphicsPath {
```

一条由若干图元组成的 2D 路径，可描边也可填充。

- 说明：**精度**：曲线（`AddCurve` / `AddClosedCurve`）以三次贝塞尔表示， `Flatten` 对每条贝塞尔固定采样 16 段，即每个控制点区间输出 16 个折线顶点； 椭圆与扇形固定 32 段、`AddArc` 固定 24 段。采样是均匀参数采样而非按曲率自适应， 因此大半径或高张力曲线的弦高误差会随尺度线性增长。 **可见性**：`IsVisible` 先 `Flatten`，再对每个图元按"隐式闭合"的 多边形做射线法判定，复杂度 O(段数)：一次调用会遍历全部展平后的边， 逐像素做命中测试时应先把路径缓存成位图或改用 `Region`。 **加粗**：`Widen` 用偏移 + 半圆端帽拼出一条近似轮廓， 顶点处只做平均法线斜接（等效于固定斜切），既不处理自交也不与自身求并， 得到的闭合路径可以直接交给 `FillPath`，但不是严格意义上的布尔加粗。
#### `GraphicsPath::GraphicsPath`（方法）

```cpp
GraphicsPath()
```

提供 `GraphicsPath` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::GraphicsPath`（方法）

```cpp
explicit GraphicsPath(FillMode mode) : fillMode(mode)
```

提供 `GraphicsPath` 相关的功能；具体语义见实现。

- 参数 `mode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::Mode`（方法）

```cpp
FillMode Mode() const noexcept
```

提供 `Mode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::SetFillMode`（方法）

```cpp
void SetFillMode(FillMode mode) noexcept
```

设置 `SetFillMode` 对应的值；校验与副作用见实现。

- 参数 `mode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GraphicsPath::Points`（方法）

```cpp
const Collections::List<PointF>& Points() const noexcept
```

提供 `Points` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::Types`（方法）

```cpp
const Collections::List<Byte>& Types() const noexcept
```

提供 `Types` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::Reset`（方法）

```cpp
void Reset()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::StartFigure`（方法）

```cpp
void StartFigure()
```

开始一个新图元：下一个写入的点成为新图元的起点。

- 说明：只置位"待起始"标记，真正的 `Start` 类型点在下一个点写入时由 `EnsureStarted` 补上，因此不会产生多余的点。路径为空时无操作（新图元本来 就从头开始）；已有内容时无论上一图元是否闭合都会断开，不会从上一图元的末点连线。 连续多次调用等价于一次。
#### `GraphicsPath::CloseFigure`（方法）

```cpp
void CloseFigure()
```

执行 `CloseFigure` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddLine`（方法）

```cpp
void AddLine(const PointF& from, const PointF& to)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `from`：其类型与用途由方法签名决定。
- 参数 `to`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddLine`（方法）

```cpp
void AddLine(Float32 x1, Float32 y1, Float32 x2, Float32 y2)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `x1`：其类型与用途由方法签名决定。
- 参数 `y1`：其类型与用途由方法签名决定。
- 参数 `x2`：其类型与用途由方法签名决定。
- 参数 `y2`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddLines`（方法）

```cpp
void AddLines(const Collections::List<PointF>& linePoints)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `linePoints`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddPolygon`（方法）

```cpp
void AddPolygon(const Collections::List<PointF>& polygonPoints)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `polygonPoints`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddRectangle`（方法）

```cpp
void AddRectangle(const RectangleF& rectangle)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `rectangle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddEllipse`（方法）

```cpp
void AddEllipse(const RectangleF& rectangle)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `rectangle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddArc`（方法）

```cpp
void AddArc(const RectangleF& rectangle, Float32 startAngle, Float32 sweepAngle)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `rectangle`：其类型与用途由方法签名决定。
- 参数 `startAngle`：其类型与用途由方法签名决定。
- 参数 `sweepAngle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddBezier`（方法）

```cpp
void AddBezier(const PointF& p1, const PointF& p2, const PointF& p3, const PointF& p4)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `p1`：其类型与用途由方法签名决定。
- 参数 `p2`：其类型与用途由方法签名决定。
- 参数 `p3`：其类型与用途由方法签名决定。
- 参数 `p4`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GraphicsPath::AddBezier`（方法）

```cpp
void AddBezier(Float32 x1, Float32 y1, Float32 x2, Float32 y2, Float32 x3, Float32 y3, Float32 x4, Float32 y4)
```

函数 `AddBezier`：按参数完成对应操作。

- 参数 `x1`：输入参数 `x1`。
- 参数 `y1`：输入参数 `y1`。
- 参数 `x2`：输入参数 `x2`。
- 参数 `y2`：输入参数 `y2`。
- 参数 `x3`：输入参数 `x3`。
- 参数 `y3`：输入参数 `y3`。
- 参数 `x4`：输入参数 `x4`。
- 参数 `y4`：输入参数 `y4`。
- 返回：操作结果。
#### `GraphicsPath::AddCurve`（方法）

```cpp
void AddCurve(const Collections::List<PointF>& curvePoints, Float32 tension = 0.5f)
```

追加一条经过全部给定点的基数样条（cardinal spline）。

- 参数 `curvePoints`：样条依次经过的点；少于 2 个时不做任何改动。
- 参数 `tension`：张力，先钳到 [0, 1]；0.5 等价于 Catmull-Rom， 0 退化为折线，越接近 1 曲线越松弛（控制点越靠近端点）。
- 说明：每两个相邻点之间的曲线转成一条三次贝塞尔，切线取 `(next - previous) * tension / 3`：张力 0.5 时系数恰为 1/6，与 Catmull-Rom 的标准控制点一致。首点用自身充当"前一个点"、尾点用自身充当 "后一个点"，因此端点处的切线只受单侧邻点影响。写入路径的是贝塞尔控制点 （每段 3 个），`Flatten` 再对每段采样 16 点。
#### `GraphicsPath::AddClosedCurve`（方法）

```cpp
void AddClosedCurve(const Collections::List<PointF>& curvePoints, Float32 tension = 0.5f)
```

追加一条首尾相连的闭合基数样条。

- 参数 `curvePoints`：样条依次经过的点；少于 2 个时不做任何改动， 恰好 2 个时退化为一条闭合直线段。
- 参数 `tension`：张力，先钳到 [0, 1]；0.5 等价于 Catmull-Rom。
- 说明：与 `AddCurve` 使用同一套 Catmull-Rom 转贝塞尔公式，区别是邻点按 环形索引取模，最后一段从尾点回到首点，因此路径的最后一个点精确等于首点， 随后由 `CloseFigure` 打上闭合标记。少于 3 个点时环上没有足够邻点， 直接按 `AddPolygon` 处理。
#### `GraphicsPath::AddPie`（方法）

```cpp
void AddPie(const RectangleF& rectangle, Float32 startAngle, Float32 sweepAngle)
```

追加一个扇形：圆心 + 一段圆弧 + 两条半径围成的区域。

- 参数 `rectangle`：外接矩形；扇形取该矩形的内切椭圆。
- 参数 `startAngle`：起始角，单位度；0 度指向 x 轴正向。
- 参数 `sweepAngle`：扫过角度，单位度；正值按屏幕坐标顺时针（y 向下）推进。
- 说明：角度换算与 `AddArc` 完全一致，保证同一组角度下两者的弧线重合。 圆弧固定 32 段（33 个采样点，首尾都写入），首点写圆心、末点闭合， 因此路径上一定包含圆心本身。负的 合法， 表示逆时针画弧。
#### `GraphicsPath::AddRectangles`（方法）

```cpp
void AddRectangles(const Collections::List<RectangleF>& rectangles)
```

追加若干个矩形，等价于按顺序逐个调用 `AddRectangle`。

- 参数 `rectangles`：矩形序列，允许为空。
- 说明：每个矩形都会独立 `StartFigure`（由 `EnsureStarted` 完成）， 上一图元未闭合时会先补一条到新矩形左上角的连线，与逐个调用的行为一致。
#### `GraphicsPath::AddEllipses`（方法）

```cpp
void AddEllipses(const Collections::List<RectangleF>& ellipses)
```

追加若干个椭圆，等价于按顺序逐个调用 `AddEllipse`。

- 参数 `ellipses`：椭圆的外接矩形序列，允许为空。
- 说明：每个椭圆固定 32 段采样并闭合；图元之间的连接规则同 `AddRectangles`。
#### `GraphicsPath::AddPath`（方法）

```cpp
void AddPath(const GraphicsPath& other, Float32 dx = 0.0f, Float32 dy = 0.0f)
```

把另一条路径的全部图元追加到当前路径末尾，可整体平移。

- 参数 `other`：被追加的路径；允许传入当前对象自身。
- 参数 `dx`：追加点的水平偏移，正数向右。
- 参数 `dy`：追加点的垂直偏移，正数向下。
- 说明：点与类型成对复制，类型里的闭合标记（0x80）原样保留，因此图元边界不会 因为拼接而丢失。不对图元做去重或自动闭合：若当前路径的最后一个图元尚未闭合， 追加进来的图元紧随其后，交点判定与填充时按各自独立的子路径处理。 偏移只作用于坐标，不改变 `FillMode`。自追加时先复制一份再写入， 避免遍历期间容器扩容导致迭代失效。
#### `GraphicsPath::Assign`（方法）

```cpp
void Assign(const GraphicsPath& other)
```

用另一条路径的内容整体替换当前路径（不是追加）。

- 参数 `other`：作为新内容的路径；允许传入当前对象自身（此时无操作）。
- 说明：点、类型、填充模式与"待起始图元"标记一并复制，替换后当前路径与 内容相同但互相独立。适用于复用同一个对象绘制不同路径， 避免反复构造 `GraphicsPath`。
#### `GraphicsPath::Flatten`（方法）

```cpp
Collections::List<Collections::List<PointF>> Flatten() const
```

把路径展开成若干折线（每个图元一段）。

- 返回：展平后的图元列表；闭合图元的首尾点重合，开放图元保持原样。
- 说明：曲线按固定段数采样成折线，每个图元单独一段。构建期写入的闭合标记 （`CloseSubpath`，0x80 位）不体现在坐标里，因此这里按图元跟踪：只要该图元 内出现过闭合标记，且末点与首点不重合（容差 1e-6，按坐标量级缩放），就把首点 追加到该图元末尾。 于是**闭合图元返回的折线首尾点一定重合**，下游的 `DrawPath` / `Widen` / `FillPath` 直接按"相邻点连线"处理即可，无需再关心闭合标记； 开放图元（无闭合标记）保持原样、不追加首点。`AddEllipse` / `AddClosedCurve` 的末点本就等于首点，不会重复追加。
#### `GraphicsPath::GetBounds`（方法）

```cpp
RectangleF GetBounds() const
```

获取 `GetBounds` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `GraphicsPath::IsVisible`（方法）

```cpp
bool IsVisible(const PointF& point) const
```

判断一个点是否落在路径的填充区域内。

- 参数 `point`：待判定的点，坐标与路径点同一坐标系。
- 返回：点在填充区域内或恰好落在边界上时返回 `true`，否则返回 `false`。
- 说明：先把路径 `Flatten` 成折线，再对每个图元按隐式闭合处理（与填充语义一致： 开放图元在填充时同样会补上收尾边）。`FillMode::Alternate` 用奇偶规则、 `Winding` 用非零环绕数，环绕数的正负由边与射线的叉积符号累计。 边界判定用点到线段的距离（容差 1e-3），命中即视为可见，避免射线正好穿过顶点时 因浮点误差翻转结果。复杂度 O(段数)，每次调用都会重新展平，逐像素测试代价很高。
#### `GraphicsPath::IsVisible`（方法）

```cpp
bool IsVisible(Float32 x, Float32 y) const
```

判断坐标 (x, y) 是否落在路径的填充区域内。

- 参数 `x`：点的横坐标。
- 参数 `y`：点的纵坐标。
- 返回：等价于 `IsVisible(PointF(x, y))`。
- 说明：坐标按原值使用，不做像素取整；规则与容差见 `IsVisible(const PointF&)`。
#### `GraphicsPath::Transform`（方法）

```cpp
void Transform(const Matrix& matrix)
```

用仿射矩阵就地变换路径中的全部点。

- 参数 `matrix`：作用于每个点的 3x2 仿射矩阵，含平移分量。
- 说明：逐点调用 `Matrix::TransformPoint`，`types` 原样保留（闭合标记、 贝塞尔控制点角色都不变）。曲线控制点一并变换，因此变换后的贝塞尔与"先变换 采样点再重建"在仿射变换下等价（仿射保持参数曲线的形状）。奇异矩阵不会报错， 所有点会被压到一条线或一个点上。
#### `GraphicsPath::Widen`（方法）

```cpp
GraphicsPath Widen(Float32 penWidth) const
```

按画笔宽度把路径偏移成一条闭合轮廓，可直接交给 `FillPath` 填充。

- 参数 `penWidth`：画笔宽度（直径）；小于等于 0 时返回空路径。
- 返回：新的路径，填充模式与当前路径相同；每个展平图元输出一条闭合子路径。
- 说明：**算法**：先 `Flatten`，对每条折线逐顶点计算左右两侧的平均法线 （相邻段方向旋转 90° 后求和再归一化，即固定斜切式的简单斜接，不做 miter 长度限制）， 顺序写入"左侧正向 → 末端半圆（8 段近似）→ 右侧反向 → 首端半圆"， 最后闭合，得到一个宽 的带状轮廓。 **近似性**：这是几何偏移而非布尔加粗——曲线以 16 段折线近似， 半圆端帽以 8 段折线近似，尖角处不做延伸限制，自交处也不求并， 因此锐角外侧会略微收窄、窄于笔宽的缝隙不会被填平。需要精确轮廓时应使用 真正的布尔运算库。空路径或展平后不足两点的图元会被跳过。
## ASL/Drawing/Drawing2D/Matrix.h

#### `Matrix`（类型）

```cpp
class Matrix final {
```

3x2 仿射矩阵，把 2D 点映射为 2D 点。

- 说明：**行向量约定**：点按行向量放在左侧参与乘法，矩阵补成 3x3 齐次形式， 第三列恒为 (0, 0, 1)： | M11 M12 0 | [x' y' 1] = [x y 1] * | M21 M22 0 | | dx dy 1 | 展开即：`x' = x * M11 + y * M21 + dx`，`y' = x * M12 + y * M22 + dy`。 这与 .NET 的 `System.Drawing.Drawing2D.Matrix` 完全一致，因此 `Multiply(other)` 表示"先应用 this、再应用 other"（`this = this * other`）， 与数学上的右乘链保持一致，阅读级联代码时按从左到右的应用顺序理解即可。 **角度**：一律以度为单位，且顺时针为正。屏幕坐标系 y 轴向下， 所以顺时针旋转把 (1, 0) 送到 (0, 1)，即 `M11 = cos`、`M12 = sin`、 `M21 = -sin`、`M22 = cos`。 **范围**：只建模 2D 仿射（旋转、缩放、切变、平移），不含透视投影。 可逆性由线性部分的行列式 `M11 * M22 - M12 * M21` 判定， 绝对值大于 1e-12 视为可逆；奇异时 `Invert` 静默保持原值、不抛异常， `TryInvert` 返回 false。 **成员布局**：六个 `Float32` 依次为 m11、m12、m21、m22、dx、dy， 与 .NET 的字段顺序相同，可安全地按值拷贝、放入容器或按地址传给图形后端。
#### `Matrix::Matrix`（方法）

```cpp
Matrix() noexcept : m11(1.0f), m12(0.0f), m21(0.0f), m22(1.0f), dx(0.0f), dy(0.0f)
```

构造单位矩阵（不变换任何点）。

- 说明：等价于 `Identity()`；元素为 m11 = m22 = 1，其余为 0。
#### `Matrix::Matrix`（方法）

```cpp
Matrix(Float32 m11, Float32 m12, Float32 m21, Float32 m22, Float32 dx, Float32 dy) noexcept : m11(m11), m12(m12), m21(m21), m22(m22), dx(dx), dy(dy)
```

用六个元素直接构造矩阵。

- 参数 `m11`：第一行第一列，x 对 x' 的贡献系数。
- 参数 `m12`：第一行第二列，x 对 y' 的贡献系数（y 向下时即顺时针切变/旋转项）。
- 参数 `m21`：第二行第一列，y 对 x' 的贡献系数。
- 参数 `m22`：第二行第二列，y 对 y' 的贡献系数。
- 参数 `dx`：水平平移量（第三行第一列）。
- 参数 `dy`：垂直平移量（第三行第二列）。
- 说明：不做任何校验：允许奇异矩阵，可逆性由调用方通过 `IsInvertible` 判断。
#### `Matrix::Identity`（方法）

```cpp
static Matrix Identity() noexcept
```

返回单位矩阵。

- 返回：m11 = m22 = 1、其余元素为 0 的矩阵。
#### `Matrix::Translation`（方法）

```cpp
static Matrix Translation(Float32 dx, Float32 dy) noexcept
```

构造纯平移矩阵，把点整体右移 dx、下移 dy。

- 参数 `dx`：水平平移量，正数向右。
- 参数 `dy`：垂直平移量，正数向下（屏幕坐标）。
- 返回：线性部分为单位阵、偏移为 (dx, dy) 的矩阵。
#### `Matrix::Scaling`（方法）

```cpp
static Matrix Scaling(Float32 sx, Float32 sy) noexcept
```

构造以原点为中心的缩放矩阵。

- 参数 `sx`：x 方向缩放系数，1 表示不变，负数表示镜像。
- 参数 `sy`：y 方向缩放系数，1 表示不变，负数表示镜像。
- 返回：对角为 (sx, sy)、无平移的矩阵；任一分量为 0 时矩阵奇异。
#### `Matrix::Rotation`（方法）

```cpp
static Matrix Rotation(Float32 degrees) noexcept
```

构造绕原点顺时针旋转的矩阵。

- 参数 `degrees`：旋转角度，单位为度；正数表示顺时针（配合 y 向下的屏幕坐标）。
- 返回：线性部分为 (cos, sin; -sin, cos)、无平移的矩阵。
- 说明：内部先换算成弧度再取 sin / cos；大角度与负角度同样有效。
#### `Matrix::RotationAt`（方法）

```cpp
static Matrix RotationAt(Float32 degrees, Float32 centerX, Float32 centerY) noexcept
```

构造绕任意中心点顺时针旋转的矩阵。

- 参数 `degrees`：旋转角度，单位为度，正数表示顺时针。
- 参数 `centerX`：旋转中心的 x 坐标，该点在变换后保持不动。
- 参数 `centerY`：旋转中心的 y 坐标，该点在变换后保持不动。
- 返回：与 `Translation(center).Multiply(Rotation).Multiply(Translation(-center))` 等价的合并矩阵，但一次算完偏移，不产生中间矩阵。
- 说明：实现上是先把中心平移到原点、旋转、再平移回去；这里直接写偏移量， 省掉两次矩阵乘法。`RotationAt(0, ...)` 得到单位矩阵（误差为浮点舍入级别）。
#### `Matrix::M11`（方法）

```cpp
Float32 M11() const noexcept
```

取第一行第一列元素（x 到 x' 的系数）。

- 返回：当前矩阵的 M11。
#### `Matrix::M12`（方法）

```cpp
Float32 M12() const noexcept
```

取第一行第二列元素（x 到 y' 的系数）。

- 返回：当前矩阵的 M12。
#### `Matrix::M21`（方法）

```cpp
Float32 M21() const noexcept
```

取第二行第一列元素（y 到 x' 的系数）。

- 返回：当前矩阵的 M21。
#### `Matrix::M22`（方法）

```cpp
Float32 M22() const noexcept
```

取第二行第二列元素（y 到 y' 的系数）。

- 返回：当前矩阵的 M22。
#### `Matrix::OffsetX`（方法）

```cpp
Float32 OffsetX() const noexcept
```

取水平平移量（第三行第一列，对应 .NET 的 OffsetX）。

- 返回：变换后附加到 x' 的偏移。
#### `Matrix::OffsetY`（方法）

```cpp
Float32 OffsetY() const noexcept
```

取垂直平移量（第三行第二列，对应 .NET 的 OffsetY）。

- 返回：变换后附加到 y' 的偏移。
#### `Matrix::SetElements`（方法）

```cpp
void SetElements(Float32 m11, Float32 m12, Float32 m21, Float32 m22, Float32 dx, Float32 dy) noexcept
```

一次性改写全部六个元素。

- 参数 `m11`：第一行第一列。
- 参数 `m12`：第一行第二列。
- 参数 `m21`：第二行第一列。
- 参数 `m22`：第二行第二列。
- 参数 `dx`：水平平移量。
- 参数 `dy`：垂直平移量。
- 说明：不做校验，可直接写入奇异矩阵；不改变对象的其他状态（本类无其他状态）。
#### `Matrix::IsIdentity`（方法）

```cpp
bool IsIdentity() const noexcept
```

判断矩阵是否严格等于单位矩阵。

- 返回：六个元素逐个精确相等时为 `true`。
- 说明：这里是精确比较（与 .NET 的 `IsIdentity` 相同）：经过旋转/求逆等 浮点运算后，即使结果"看起来"是单位阵也可能返回 false。需要容差判断时用 `Equals(Identity())`。
#### `Matrix::IsInvertible`（方法）

```cpp
bool IsInvertible() const noexcept
```

判断矩阵是否可逆（线性部分行列式绝对值大于 1e-12）。

- 返回：可逆时为 `true`；退化（如某方向缩放为 0）或含 NaN 时为 `false`。
- 说明：阈值 1e-12 针对 `Float32` 单精度设计：既能挡掉真正奇异的矩阵， 又不会因为旋转累积误差把正常的近似正交矩阵判成奇异。
#### `Matrix::TryInvert`（方法）

```cpp
bool TryInvert(Matrix& out) const noexcept
```

尝试求逆矩阵，结果写入 。

- 参数 `out`：输出参数；仅在返回 `true` 时被写入，失败时保持原值。
- 返回：矩阵可逆时返回 `true`，奇异时返回 `false` 且不改动 。
- 说明：不抛异常，适合在渲染循环等无异常路径中调用。逆矩阵满足 `this.Multiply(out)` 为单位矩阵（在浮点误差内成立）。
#### `Matrix::Invert`（方法）

```cpp
void Invert() noexcept
```

就地求逆。

- 说明：矩阵奇异时静默保持原值、不抛异常（与 .NET 抛 `InvalidOperationException` 不同，便于在绘制路径中无条件调用）。 需要区分"是否真的求逆成功"时改用 `TryInvert`。
#### `Matrix::Translate`（方法）

```cpp
void Translate(Float32 dx, Float32 dy) noexcept
```

在当前变换之后再追加一次平移。

- 参数 `dx`：水平平移量，正数向右。
- 参数 `dy`：垂直平移量，正数向下。
- 说明：语义等价于 `Multiply(Translation(dx, dy))`：线性部分不变，偏移量直接 加上 (dx, dy)。"追加"意味着平移作用在已有变换的**输出**坐标系里， 所以它不会被当前矩阵的缩放或旋转再放大一次；.NET 的同名方法相反， 会先把平移量过一遍线性部分。
#### `Matrix::Scale`（方法）

```cpp
void Scale(Float32 sx, Float32 sy) noexcept
```

在当前变换之后再追加一次以原点为中心的缩放。

- 参数 `sx`：x 方向缩放系数。
- 参数 `sy`：y 方向缩放系数。
- 说明：语义等价于 `Multiply(Scaling(sx, sy))`：两列线性系数各乘一份缩放， 偏移量也按 (sx, sy) 缩放——先平移后缩放时，已经产生的位移同样被放大或缩小。 想保持某个点不动，请围绕该点缩放（先 `Translation(-p)` 再 `Scale` 再 `Translation(p)`，或直接用静态工厂组合）。
#### `Matrix::Rotate`（方法）

```cpp
void Rotate(Float32 degrees) noexcept
```

在当前变换之后再追加一次绕原点的顺时针旋转。

- 参数 `degrees`：旋转角度，单位为度，正数表示顺时针。
- 说明：语义等价于 `Multiply(Rotation(degrees))`：旋转作用在输出坐标系里， 因此偏移量也会绕原点被转过去（先平移再旋转 ≠ 绕平移后的点旋转）。 需要绕某个固定点旋转时用 `RotateAt`。
#### `Matrix::RotateAt`（方法）

```cpp
void RotateAt(Float32 degrees, Float32 centerX, Float32 centerY) noexcept
```

在当前变换之后再追加一次绕指定中心的顺时针旋转。

- 参数 `degrees`：旋转角度，单位为度，正数表示顺时针。
- 参数 `centerX`：旋转中心的 x 坐标。
- 参数 `centerY`：旋转中心的 y 坐标。
- 说明：等价于 `Multiply(RotationAt(degrees, centerX, centerY))`。 中心点在**当前变换的输出坐标系**中保持不动。
#### `Matrix::Multiply`（方法）

```cpp
void Multiply(const Matrix& other) noexcept
```

级联另一个矩阵：`this = this * other`。

- 参数 `other`：要追加的矩阵，允许传入 `*this` 自身。
- 说明：按行向量约定，结果是"先应用 this、再应用 other"，与 `MatrixOrder.Append` 的含义相同（.NET 的 `Multiply` 默认是前置）。 展开后六个元素为： m11' = m11*M11 + m12*M21 m12' = m11*M12 + m12*M22 m21' = m21*M11 + m22*M21 m22' = m21*M12 + m22*M22 dx' = dx*M11 + dy*M21 + Dx dy' = dx*M12 + dy*M22 + Dy 全部元素先读入局部变量再写回，因此 `m.Multiply(m)` 不会读到半新半旧的值。
#### `Matrix::Reset`（方法）

```cpp
void Reset() noexcept
```

恢复成单位矩阵。

- 说明：等价于 `*this = Matrix()`；对象依旧可用，不释放任何资源。
#### `Matrix::TransformPoint`（方法）

```cpp
PointF TransformPoint(const PointF& point) const noexcept
```

把点按当前矩阵变换（含平移）。

- 参数 `point`：待变换的点。
- 返回：变换后的点：`(x*M11 + y*M21 + dx, x*M12 + y*M22 + dy)`。
- 说明：纯算术，不分配内存，因此是 `noexcept`。
#### `Matrix::TransformVector`（方法）

```cpp
PointF TransformVector(const PointF& vector) const noexcept
```

把向量按当前矩阵的线性部分变换（忽略平移）。

- 参数 `vector`：待变换的向量，语义上不是位置而是方向/长度。
- 返回：只经线性部分变换的向量：`(x*M11 + y*M21, x*M12 + y*M22)`。
- 说明：用于变换法线、方向、速度等量：平移不改变它们，若走 `TransformPoint` 会把偏移错误地累加进去。
#### `Matrix::TransformPoints`（方法）

```cpp
Collections::List<PointF> TransformPoints(const Collections::List<PointF>& points) const
```

批量变换点序列，返回新列表，不修改入参。

- 参数 `points`：待变换的点序列，允许为空。
- 返回：与入参等长、顺序一致的变换结果；入参为空时返回空列表。
- 说明：会分配内存，所以不是 `noexcept`。内部先 `Reserve` 再逐个 `PushBack`，避免扩容搬移。
#### `Matrix::Equals`（方法）

```cpp
bool Equals(const Matrix& other, Float32 tolerance = 1e-5f) const noexcept
```

按容差逐元素比较两个矩阵。

- 参数 `other`：参与比较的另一个矩阵。
- 参数 `tolerance`：允许的最大绝对误差（应取非负值）；用绝对值比较，不区分正负偏差。
- 返回：六个元素的绝对差都不超过 时返回 `true`。
- 说明：用于断言与测试：浮点运算（旋转、求逆）之后用精确比较几乎必然失败， 单精度下 1e-5f 左右的容差即可稳定判断"是否为同一变换"。
#### `Matrix::ToText`（方法）

```cpp
String ToText() const
```

导出便于阅读与断言的文本表示。

- 返回：形如 `"M11=1,M12=0,M21=0,M22=1,OffsetX=10,OffsetY=20"` 的字符串。
- 说明：字段顺序与元素访问器的声明顺序一致，数值按最短往返格式输出 （整数值不带小数点）。仅用于日志与测试，格式不保证跨版本稳定。
## ASL/Drawing/Drawing2D/Region.h

#### `Region`（类型）

```cpp
class Region {
```

类型 `Region`：职责与用法见下列公开成员。

#### `Region::Region`（方法）

```cpp
Region()
```

提供 `Region` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Region`（方法）

```cpp
explicit Region(const Rectangle& rectangle)
```

提供 `Region` 相关的功能；具体语义见实现。

- 参数 `rectangle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Region`（方法）

```cpp
explicit Region(const RectangleF& rectangle)
```

提供 `Region` 相关的功能；具体语义见实现。

- 参数 `rectangle`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Region`（方法）

```cpp
explicit Region(const GraphicsPath& path)
```

提供 `Region` 相关的功能；具体语义见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Region::IsInfinite`（方法）

```cpp
bool IsInfinite() const noexcept
```

判断 `IsInfinite` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Region::GetBounds`（方法）

```cpp
Rectangle GetBounds() const
```

获取 `GetBounds` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Region::IsVisible`（方法）

```cpp
bool IsVisible(Int32 x, Int32 y) const
```

判断 `IsVisible` 描述的条件是否成立。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Region::IsVisible`（方法）

```cpp
bool IsVisible(Float32 x, Float32 y) const
```

判断 `IsVisible` 描述的条件是否成立。

- 参数 `x`：横坐标（列）。
- 参数 `y`：纵坐标（行）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Region::GetRegionScans`（方法）

```cpp
Collections::List<Rectangle> GetRegionScans() const
```

按行合并成矩形列表（对应 Region.GetRegionScans）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Region::Union`（方法）

```cpp
void Union(const Region& other)
```

把另一个对象的内容合并进当前对象；冲突处理见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Intersect`（方法）

```cpp
void Intersect(const Region& other)
```

提供 `Intersect` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Except`（方法）

```cpp
void Except(const Region& other)
```

提供 `Except` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Xor`（方法）

```cpp
void Xor(const Region& other)
```

提供 `Xor` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Complement`（方法）

```cpp
void Complement(const Region& other)
```

提供 `Complement` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Translate`（方法）

```cpp
void Translate(Int32 dx, Int32 dy) noexcept
```

提供 `Translate` 相关的功能；具体语义见实现。

- 参数 `dx`：其类型与用途由方法签名决定。
- 参数 `dy`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Translate`（方法）

```cpp
void Translate(Float32 dx, Float32 dy) noexcept
```

提供 `Translate` 相关的功能；具体语义见实现。

- 参数 `dx`：其类型与用途由方法签名决定。
- 参数 `dy`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Clone`（方法）

```cpp
Region Clone() const
```

提供 `Clone` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Region::Equals`（方法）

```cpp
bool Equals(const Region& other) const
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Region::ClipTo`（方法）

```cpp
void ClipTo(Int32 clipWidth, Int32 clipHeight)
```

与目标位图求交（裁剪用），原地修改

- 参数 `clipWidth`：其类型与用途由方法签名决定。
- 参数 `clipHeight`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## Extension/Drawing/AccessiblePalette.h

#### `AccessiblePalette`（类型）

```cpp
struct AccessiblePalette {
```

一套可访问性配色。

#### `AccessiblePalette::Brand`（字段）

```cpp
Color Brand
```

品牌主色。

#### `AccessiblePalette::OnBrand`（字段）

```cpp
Color OnBrand
```

品牌色上的文字色。

#### `AccessiblePalette::Surface`（字段）

```cpp
Color Surface
```

页面表面色。

#### `AccessiblePalette::OnSurface`（字段）

```cpp
Color OnSurface
```

表面上的正文色。

#### `AccessiblePalette::Border`（字段）

```cpp
Color Border
```

边框 / 分隔线。

#### `AccessiblePalette::Hover`（字段）

```cpp
Color Hover
```

悬停态主色。

#### `AccessiblePalette::Active`（字段）

```cpp
Color Active
```

按下态主色。

#### `AccessiblePalette::Disabled`（字段）

```cpp
Color Disabled
```

禁用态主色。

#### `AccessiblePalette::OnDisabled`（字段）

```cpp
Color OnDisabled
```

禁用态文字色。

#### `AccessiblePalette::IsDark`（字段）

```cpp
bool IsDark = false
```

是否为深色模式。

#### `PaletteBuilder`（类型）

```cpp
class PaletteBuilder final {
```

可访问性配色生成器。

#### `PaletteBuilder::EnsureContrast`（方法）

```cpp
static Color EnsureContrast(const Color& foreground, const Color& background, Float64 minimumRatio, bool preferLighter)
```

把颜色向目标端调整到满足最小对比度。

- 参数 `foreground`：前景色。
- 参数 `background`：背景色。
- 参数 `minimumRatio`：最小对比度。
- 参数 `preferLighter`：为真时向白色调整，否则向黑色调整。
- 返回：满足对比度的颜色；无法满足时返回目标端点。
#### `PaletteBuilder::Build`（方法）

```cpp
static AccessiblePalette Build(const Color& brand, bool darkMode = false)
```

由品牌色生成整套配色。

- 参数 `brand`：品牌主色。
- 参数 `darkMode`：是否深色模式。
- 返回：配色方案。
## Extension/Drawing/ColorSpaces.h

#### `HslColor`（类型）

```cpp
struct HslColor {
```

HSL 颜色（H 为度，S / L 为 0 到 1）。

#### `HslColor::H`（字段）

```cpp
Float64 H = 0.0
```

色相，0 到 360。

#### `HslColor::S`（字段）

```cpp
Float64 S = 0.0
```

饱和度，0 到 1。

#### `HslColor::L`（字段）

```cpp
Float64 L = 0.0
```

亮度，0 到 1。

#### `HsvColor`（类型）

```cpp
struct HsvColor {
```

HSV 颜色（H 为度，S / V 为 0 到 1）。

#### `HsvColor::H`（字段）

```cpp
Float64 H = 0.0
```

色相，0 到 360。

#### `HsvColor::S`（字段）

```cpp
Float64 S = 0.0
```

饱和度，0 到 1。

#### `HsvColor::V`（字段）

```cpp
Float64 V = 0.0
```

明度，0 到 1。

#### `ColorSpaces`（类型）

```cpp
class ColorSpaces final {
```

色彩空间与可访问性计算。

#### `ColorSpaces::ToHsl`（方法）

```cpp
static HslColor ToHsl(const Color& color)
```

RGB 转 HSL。

- 参数 `color`：颜色。
- 返回：HSL 值。
#### `ColorSpaces::FromHsl`（方法）

```cpp
static Color FromHsl(const HslColor& hsl)
```

HSL 转 RGB（alpha 恒为 255）。

- 参数 `hsl`：HSL 值。
- 返回：颜色。
#### `ColorSpaces::ToHsv`（方法）

```cpp
static HsvColor ToHsv(const Color& color)
```

RGB 转 HSV。

- 参数 `color`：颜色。
- 返回：HSV 值。
#### `ColorSpaces::FromHsv`（方法）

```cpp
static Color FromHsv(const HsvColor& hsv)
```

HSV 转 RGB（alpha 恒为 255）。

- 参数 `hsv`：HSV 值。
- 返回：颜色。
#### `ColorSpaces::TryParseHex`（方法）

```cpp
static bool TryParseHex(const String& text, Color& color)
```

解析 #RGB / #RRGGBB（# 可省略）。

- 参数 `text`：Hex 文本。
- 参数 `color`：成功时写入颜色（A=255）。
- 返回：合法时 true。
#### `ColorSpaces::ToHex`（方法）

```cpp
static String ToHex(const Color& color, bool includeAlpha = false)
```

输出大写 Hex。

- 参数 `color`：颜色。
- 参数 `includeAlpha`：是否输出 #AARRGGBB。
- 返回：Hex 文本。
#### `ColorSpaces::Mix`（方法）

```cpp
static Color Mix(const Color& left, const Color& right, Float64 t)
```

在 sRGB 数值空间线性混合两色。

- 参数 `left`：起点颜色。
- 参数 `right`：终点颜色。
- 参数 `t`：混合比例，自动裁剪到 0 到 1。
- 返回：混合颜色。
#### `ColorSpaces::RelativeLuminance`（方法）

```cpp
static Float64 RelativeLuminance(const Color& color)
```

WCAG 相对亮度（0 到 1）。

- 参数 `color`：颜色。
- 返回：相对亮度。
#### `ColorSpaces::ContrastRatio`（方法）

```cpp
static Float64 ContrastRatio(const Color& first, const Color& second)
```

WCAG 对比度（1 到 21）。

- 参数 `first`：颜色一。
- 参数 `second`：颜色二。
- 返回：对比度。
#### `ColorSpaces::MeetsWcagAA`（方法）

```cpp
static bool MeetsWcagAA(const Color& foreground, const Color& background, bool largeText = false)
```

是否满足 WCAG AA 文本对比度。

- 参数 `foreground`：前景色。
- 参数 `background`：背景色。
- 参数 `largeText`：是否为大文本（阈值 3.0）。
- 返回：满足时 true。
#### `ColorSpaces::ReadableForeground`（方法）

```cpp
static Color ReadableForeground(const Color& background)
```

按对比度选择黑色或白色前景。

- 参数 `background`：背景色。
- 返回：对比度更高的纯黑或纯白。
#### `ColorSpaces::Complement`（方法）

```cpp
static Color Complement(const Color& color)
```

色相旋转 180 度的补色（保持 S / L）。

- 参数 `color`：颜色。
- 返回：补色。
## Extension/Drawing/ThemeExport.h

#### `ThemeExport`（类型）

```cpp
class ThemeExport final {
```

配色主题导出。

#### `ThemeExport::ToCssVariables`（方法）

```cpp
static String ToCssVariables( const AccessiblePalette& palette, const String& prefix = String("--color"))
```

导出为 CSS 变量声明列表。

- 参数 `palette`：配色。
- 参数 `prefix`：变量前缀，默认 --color。
- 返回：每行一条声明。
#### `ThemeExport::ToCssRule`（方法）

```cpp
static String ToCssRule( const AccessiblePalette& palette, const String& selector = String(":root"), const String& prefix = String("--color"))
```

导出为一条 CSS 规则。

- 参数 `palette`：配色。
- 参数 `selector`：选择器，默认 :root。
- 参数 `prefix`：变量前缀。
- 返回：CSS 规则文本。
#### `ThemeExport::ToJson`（方法）

```cpp
static String ToJson(const AccessiblePalette& palette, bool pretty = true)
```

导出为 JSON（camelCase 字段）。

- 参数 `palette`：配色。
- 参数 `pretty`：是否缩进。
- 返回：JSON 文本。