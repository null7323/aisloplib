# ASL API 参考 · Numerics

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 18 |
| 类型 / 别名 | 70 |
| 方法 / 函数 | 563 |
| 字段 | 69 |
| 枚举值 | 10 |
| 符号总数 | 712 |
| 已文档化 | 712 |

## 头文件

- `ASL/Numerics/BitOperations.h`
- `ASL/Numerics/Complex.h`
- `ASL/Numerics/Convolution.h`
- `ASL/Numerics/FixedPoint.h`
- `ASL/Numerics/Geometry.h`
- `ASL/Numerics/ImageKernels.h`
- `ASL/Numerics/ImageProcessingFilter.h`
- `ASL/Numerics/IntervalEnclosure.h`
- `ASL/Numerics/LinearAlgebraKernels.h`
- `ASL/Numerics/MatrixPerfKernels.h`
- `ASL/Numerics/NumericalMethods.h`
- `ASL/Numerics/Numerics.h`
- `ASL/Numerics/PrefixScan.h`
- `ASL/Numerics/ReverseAutodiff.h`
- `ASL/Numerics/SignalKernels.h`
- `ASL/Numerics/SignalTransforms.h`
- `ASL/Numerics/SimdLite.h`
- `ASL/Numerics/Statistics.h`

## ASL/Numerics/BitOperations.h

#### `BitOperations`（类型）

```cpp
class BitOperations final {
```

类型 `BitOperations`：职责与用法见下列公开成员。

#### `BitOperations::PopCount`（方法）

```cpp
static Int32 PopCount(UInt32 value) noexcept
```

移除 `PopCount` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::PopCount`（方法）

```cpp
static Int32 PopCount(UInt64 value) noexcept
```

移除 `PopCount` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::LeadingZeroCount`（方法）

```cpp
static Int32 LeadingZeroCount(UInt32 value) noexcept
```

提供 `LeadingZeroCount` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::LeadingZeroCount`（方法）

```cpp
static Int32 LeadingZeroCount(UInt64 value) noexcept
```

提供 `LeadingZeroCount` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::TrailingZeroCount`（方法）

```cpp
static Int32 TrailingZeroCount(UInt32 value) noexcept
```

提供 `TrailingZeroCount` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::TrailingZeroCount`（方法）

```cpp
static Int32 TrailingZeroCount(UInt64 value) noexcept
```

提供 `TrailingZeroCount` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RotateLeft`（方法）

```cpp
static UInt32 RotateLeft(UInt32 value, Int32 offset) noexcept
```

提供 `RotateLeft` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RotateLeft`（方法）

```cpp
static UInt64 RotateLeft(UInt64 value, Int32 offset) noexcept
```

提供 `RotateLeft` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RotateRight`（方法）

```cpp
static UInt32 RotateRight(UInt32 value, Int32 offset) noexcept
```

提供 `RotateRight` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RotateRight`（方法）

```cpp
static UInt64 RotateRight(UInt64 value, Int32 offset) noexcept
```

提供 `RotateRight` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `offset`：相对起始位置的偏移量。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::IsPow2`（方法）

```cpp
static bool IsPow2(UInt32 value) noexcept
```

判断 `IsPow2` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BitOperations::IsPow2`（方法）

```cpp
static bool IsPow2(UInt64 value) noexcept
```

判断 `IsPow2` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BitOperations::Log2`（方法）

```cpp
static Int32 Log2(UInt32 value) noexcept
```

最高有效位下标；0 返回 0（与 .NET 一致）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `BitOperations::Log2`（方法）

```cpp
static Int32 Log2(UInt64 value) noexcept
```

提供 `Log2` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RoundUpToPowerOf2`（方法）

```cpp
static UInt32 RoundUpToPowerOf2(UInt32 value) noexcept
```

向上取整到 2 的幂（0 → 1）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::RoundUpToPowerOf2`（方法）

```cpp
static UInt64 RoundUpToPowerOf2(UInt64 value) noexcept
```

提供 `RoundUpToPowerOf2` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::BitLength`（方法）

```cpp
static Int32 BitLength(UInt32 value) noexcept
```

返回表示 value 所需的最少位数（0 → 0；对应 C++20 `std::bit_width` / Boost.Core `bit_width`）。

- 参数 `value`：待测量的无符号整数。
- 返回：最高有效位下标加一；value 为 0 时返回 0。
#### `BitOperations::BitLength`（方法）

```cpp
static Int32 BitLength(UInt64 value) noexcept
```

返回表示 value 所需的最少位数（0 → 0；对应 C++20 `std::bit_width` / Boost.Core `bit_width`）。

- 参数 `value`：待测量的无符号整数。
- 返回：最高有效位下标加一；value 为 0 时返回 0。
#### `BitOperations::ResetLowestSetBit`（方法）

```cpp
static UInt32 ResetLowestSetBit(UInt32 value) noexcept
```

清除最低位的 1（Boost.Core `boost::core::reset_lowest_set_bit` 风格）；0 保持为 0。

- 参数 `value`：待处理的无符号整数。
- 返回：清掉最低位 1 之后的值。
#### `BitOperations::ResetLowestSetBit`（方法）

```cpp
static UInt64 ResetLowestSetBit(UInt64 value) noexcept
```

清除最低位的 1（Boost.Core `boost::core::reset_lowest_set_bit` 风格）；0 保持为 0。

- 参数 `value`：待处理的无符号整数。
- 返回：清掉最低位 1 之后的值。
#### `BitOperations::Crc32C`（方法）

```cpp
static UInt32 Crc32C(UInt32 crc, Byte data) noexcept
```

对应 .NET 10 `System.Numerics.BitOperations.Crc32C(uint, byte)`。

- 参数 `crc`：上一段数据的 CRC32C 累积值（不做初始/末尾取反）。
- 参数 `data`：参与计算的 1 字节数据。
- 返回：新的 CRC32C 累积值。
#### `BitOperations::Crc32C`（方法）

```cpp
static UInt32 Crc32C(UInt32 crc, UInt16 data) noexcept
```

对应 .NET 10 `System.Numerics.BitOperations.Crc32C(uint, ushort)`（小端逐字节）。

- 参数 `crc`：上一段数据的 CRC32C 累积值。
- 参数 `data`：参与计算的 2 字节数据。
- 返回：新的 CRC32C 累积值。
#### `BitOperations::Crc32C`（方法）

```cpp
static UInt32 Crc32C(UInt32 crc, UInt32 data) noexcept
```

对应 .NET 10 `System.Numerics.BitOperations.Crc32C(uint, uint)`（小端逐字节）。

- 参数 `crc`：上一段数据的 CRC32C 累积值。
- 参数 `data`：参与计算的 4 字节数据。
- 返回：新的 CRC32C 累积值。
#### `BitOperations::Crc32C`（方法）

```cpp
static UInt32 Crc32C(UInt32 crc, UInt64 data) noexcept
```

对应 .NET 10 `System.Numerics.BitOperations.Crc32C(uint, ulong)`（小端逐字节）。

- 参数 `crc`：上一段数据的 CRC32C 累积值。
- 参数 `data`：参与计算的 8 字节数据。
- 返回：新的 CRC32C 累积值。
#### `BitOperations::Crc32CByte`（方法）

```cpp
static UInt32 Crc32CByte(UInt32 crc, Byte value) noexcept
```

无分支的反射 CRC32C 多项式（0x82F63B78）单字节推进。

- 参数 `crc`：当前累积值。
- 参数 `value`：当前字节。
- 返回：推进后的累积值。
#### `BitOperations::Crc32CBytes`（方法）

```cpp
static UInt32 Crc32CBytes(UInt32 crc, UInt64 data, Int32 byteCount) noexcept
```

按小端字节序推进指定字节数（与硬件 CRC32C 指令的增量语义一致）。

- 参数 `crc`：当前累积值。
- 参数 `data`：待处理数据，低字节在前。
- 参数 `byteCount`：要处理的字节数。
- 返回：推进后的累积值。
#### `BitOperations::BigMul`（方法）

```cpp
static UInt64 BigMul(UInt32 left, UInt32 right) noexcept
```

无符号 32×32 → 64 位乘法

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BitOperations::BigMul`（方法）

```cpp
static UInt64 BigMul(UInt64 left, UInt64 right, UInt64& high) noexcept
```

无符号 64×64 → 128 位乘法，高位通过 high 返回

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `high`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Numerics/Complex.h

#### `Complex`（类型）

```cpp
struct Complex {
```

类型 `Complex`：职责与用法见下列公开成员。

#### `Complex::Real`（字段）

```cpp
double Real
```

保存 `Real` 的状态；类型与取值范围见声明。

#### `Complex::Imaginary`（字段）

```cpp
double Imaginary
```

保存 `Imaginary` 的状态；类型与取值范围见声明。

#### `Complex::Complex`（方法）

```cpp
constexpr Complex() noexcept : Real(0.0) , Imaginary(0.0)
```

提供 `Complex` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Complex`（方法）

```cpp
constexpr Complex(double real, double imaginary) noexcept : Real(real) , Imaginary(imaginary)
```

提供 `Complex` 相关的功能；具体语义见实现。

- 参数 `real`：其类型与用途由方法签名决定。
- 参数 `imaginary`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Zero`（方法）

```cpp
static constexpr Complex Zero() noexcept
```

提供 `Zero` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::One`（方法）

```cpp
static constexpr Complex One() noexcept
```

提供 `One` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::ImaginaryOne`（方法）

```cpp
static constexpr Complex ImaginaryOne() noexcept
```

提供 `ImaginaryOne` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::FromPolarCoordinates`（方法）

```cpp
static Complex FromPolarCoordinates(double magnitude, double phase)
```

从输入构造或解析出 `FromPolarCoordinates` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `magnitude`：其类型与用途由方法签名决定。
- 参数 `phase`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Magnitude`（方法）

```cpp
double Magnitude() const
```

提供 `Magnitude` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Phase`（方法）

```cpp
double Phase() const
```

提供 `Phase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Conjugate`（方法）

```cpp
Complex Conjugate() const
```

提供 `Conjugate` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Negate`（方法）

```cpp
Complex Negate() const
```

提供 `Negate` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Reciprocal`（方法）

```cpp
Complex Reciprocal() const
```

提供 `Reciprocal` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::operator`（方法）

```cpp
Complex operator+(const Complex& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex operator-(const Complex& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex operator*(const Complex& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex operator/(const Complex& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex operator-() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex& operator+=(const Complex& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex& operator-=(const Complex& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex& operator*=(const Complex& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
Complex& operator/=(const Complex& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
bool operator==(const Complex& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::operator`（方法）

```cpp
bool operator!=(const Complex& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Complex::Abs`（方法）

```cpp
static double Abs(const Complex& value)
```

提供 `Abs` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Exp`（方法）

```cpp
static Complex Exp(const Complex& value)
```

提供 `Exp` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Log`（方法）

```cpp
static Complex Log(const Complex& value)
```

输出 `Log` 对应的日志级别消息。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Log10`（方法）

```cpp
static Complex Log10(const Complex& value)
```

提供 `Log10` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Sqrt`（方法）

```cpp
static Complex Sqrt(const Complex& value)
```

提供 `Sqrt` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Pow`（方法）

```cpp
static Complex Pow(const Complex& value, const Complex& exponent)
```

提供 `Pow` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `exponent`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Sin`（方法）

```cpp
static Complex Sin(const Complex& value)
```

提供 `Sin` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Cos`（方法）

```cpp
static Complex Cos(const Complex& value)
```

提供 `Cos` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Tan`（方法）

```cpp
static Complex Tan(const Complex& value)
```

提供 `Tan` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Sinh`（方法）

```cpp
static Complex Sinh(const Complex& value)
```

双曲正弦 sinh(z) = (e^z − e^−z)/2（对应 `Complex.Sinh`）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Cosh`（方法）

```cpp
static Complex Cosh(const Complex& value)
```

双曲余弦 cosh(z) = (e^z + e^−z)/2（对应 `Complex.Cosh`）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Tanh`（方法）

```cpp
static Complex Tanh(const Complex& value)
```

双曲正切 tanh(z) = sinh(z)/cosh(z)（对应 `Complex.Tanh`）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Asin`（方法）

```cpp
static Complex Asin(const Complex& value)
```

反正弦 asin(z) = −i·log(iz + √(1 − z²))（对应 `Complex.Asin`）。 与 .NET 的差异：.NET 对实部在 [−1,1] 之外的**实参**直接返回 NaN， 这里给出数学上正确的复数值（与 Python cmath 一致）。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Acos`（方法）

```cpp
static Complex Acos(const Complex& value)
```

反余弦 acos(z) = π/2 − asin(z)（对应 `Complex.Acos`）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::Atan`（方法）

```cpp
static Complex Atan(const Complex& value)
```

反正切 atan(z) = (i/2)·(log(1 − iz) − log(1 + iz))（对应 `Complex.Atan`）。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::IsNaN`（方法）

```cpp
bool IsNaN() const noexcept
```

任一分量是否为 NaN（对应 `Complex.IsNaN`）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::IsInfinity`（方法）

```cpp
bool IsInfinity() const noexcept
```

任一分量是否为无穷（对应 `Complex.IsInfinity`）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::IsFinite`（方法）

```cpp
bool IsFinite() const noexcept
```

两个分量是否都是有限值（对应 `Complex.IsFinite`）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::ToStd`（方法）

```cpp
std::complex<double> ToStd() const
```

提供 `ToStd` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Complex::FromStd`（方法）

```cpp
static Complex FromStd(const std::complex<double>& value)
```

从输入构造或解析出 `FromStd` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Complex::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Numerics/Convolution.h

#### `Convolution`（类型）

```cpp
class Convolution final {
```

卷积内核（零填充、同尺寸输出）。

#### `Convolution::SimdAvailable`（方法）

```cpp
static bool SimdAvailable() noexcept
```

是否启用 SSE2 一维卷积路径。

#### `Convolution::Convolve1D`（方法）

```cpp
static void Convolve1D(const Float32* input, SizeType count, const Float32* kernel, SizeType kernelSize, Float32* output) noexcept
```

一维卷积（标量）。

#### `Convolution::Convolve1DSimd`（方法）

```cpp
static void Convolve1DSimd(const Float32* input, SizeType count, const Float32* kernel, SizeType kernelSize, Float32* output) noexcept
```

一维卷积（SSE2 加速，尾部与边界自动回退标量）。

#### `Convolution::Convolve2D`（方法）

```cpp
static void Convolve2D(const Float32* input, SizeType width, SizeType height, const Float32* kernel, SizeType kernelWidth, SizeType kernelHeight, Float32* output) noexcept
```

二维直接卷积（任意核）。

#### `Convolution::Convolve2DSeparable`（方法）

```cpp
static void Convolve2DSeparable(const Float32* input, SizeType width, SizeType height, const Float32* rowKernel, SizeType rowSize, const Float32* columnKernel, SizeType columnSize, Float32* output)
```

可分离二维卷积：先横向 rowKernel，再纵向 columnKernel。

- 说明：结果等价于用 outer(rowKernel, columnKernel) 做二维直接卷积（zero padding、 中心取 size/2）。内部临时图按 width×height 申请一次。
#### `Convolution::BoxBlur2D`（方法）

```cpp
static void BoxBlur2D(const Float32* input, SizeType width, SizeType height, UInt32 radius, Float32* output)
```

盒式模糊：窗口半径 radius，边界按可用像素数取平均。

- 说明：积分图实现，复杂度 O(width×height)，与半径无关。
## ASL/Numerics/FixedPoint.h

#### `FixedPoint`（类型）

```cpp
class FixedPoint final {
```

Q 格式定点数。

- 类型参数 `Storage`：底层整数类型（通常 Int64）。
- 类型参数 `FractionBits`：小数位数。
#### `FixedPoint::StorageType`（别名）

```cpp
using StorageType = Storage
```

底层存储类型。

#### `FixedPoint::Fraction`（字段）

```cpp
static constexpr Int32 Fraction = FractionBits
```

小数位数。

#### `FixedPoint::Half`（字段）

```cpp
static constexpr Storage Half = One >> 1
```

半个 1.0，用于四舍五入。

#### `FixedPoint::FixedPoint`（方法）

```cpp
FixedPoint()
```

零值。

#### `FixedPoint::FromRaw`（方法）

```cpp
static FixedPoint FromRaw(Storage value) noexcept
```

从原始缩放值构造。

- 参数 `value`：缩放值。
- 返回：定点数。
#### `FixedPoint::FromInteger`（方法）

```cpp
static FixedPoint FromInteger(Int64 value) noexcept
```

从整数构造（精确）。

- 参数 `value`：整数。
- 返回：定点数。
#### `FixedPoint::FromDouble`（方法）

```cpp
static FixedPoint FromDouble(double value) noexcept
```

从浮点构造（四舍五入到最近的缩放值）。

- 参数 `value`：浮点值。
- 返回：定点数。
#### `FixedPoint::TryParse`（方法）

```cpp
static bool TryParse(const String& text, FixedPoint& value)
```

从形如 `-12.5` 的十进制文本解析。

- 参数 `text`：文本。
- 参数 `value`：输出。
- 返回：解析失败时 false。
#### `FixedPoint::Raw`（方法）

```cpp
Storage Raw() const noexcept
```

原始缩放值。

- 返回：缩放值。
#### `FixedPoint::ToDouble`（方法）

```cpp
double ToDouble() const noexcept
```

转成 double（可能丢精度）。

- 返回：浮点值。
#### `FixedPoint::ToInteger`（方法）

```cpp
Int64 ToInteger() const noexcept
```

转成整数（四舍五入到最近）。

- 返回：整数部分。
#### `FixedPoint::ToString`（方法）

```cpp
String ToString(Int32 decimals = 4) const
```

按指定小数位输出十进制文本（四舍五入）。

- 参数 `decimals`：小数位数，0 表示只输出整数。
- 返回：形如 `-12.50` 的文本。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint operator-() const noexcept
```

取负；最小值取负饱和到最大值（避免有符号溢出）。

- 返回：相反数。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint operator+(const FixedPoint& other) const noexcept
```

加法（精确）。

- 参数 `other`：另一个定点数。
- 返回：和。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint operator-(const FixedPoint& other) const noexcept
```

减法（精确）。

- 参数 `other`：另一个定点数。
- 返回：差。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint operator*(const FixedPoint& other) const noexcept
```

乘法（一次舍入）。

- 参数 `other`：另一个定点数。
- 返回：积。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint operator/(const FixedPoint& other) const noexcept
```

除法（一次舍入）。除数为零时返回零。

- 参数 `other`：除数。
- 返回：商。
#### `FixedPoint::SaturatingAdd`（方法）

```cpp
FixedPoint SaturatingAdd(const FixedPoint& other) const noexcept
```

饱和加法：溢出时夹到可表示的最大值 / 最小值。

- 参数 `other`：加数。
- 返回：和，溢出时饱和。
#### `FixedPoint::SaturatingSub`（方法）

```cpp
FixedPoint SaturatingSub(const FixedPoint& other) const noexcept
```

饱和减法：溢出时夹到可表示的最大值 / 最小值。

- 参数 `other`：减数。
- 返回：差，溢出时饱和。
#### `FixedPoint::SaturatingMul`（方法）

```cpp
FixedPoint SaturatingMul(const FixedPoint& other) const noexcept
```

饱和乘法：真实值超出可表示范围时夹到端点。

- 参数 `other`：乘数。
- 返回：积，溢出时饱和。
#### `FixedPoint::IsSaturated`（方法）

```cpp
bool IsSaturated() const noexcept
```

是否处于可表示范围的端点（用于判断上一次运算是否饱和）。

- 返回：缩放值等于最大或最小时 true。
#### `FixedPoint::SaturatingNegate`（方法）

```cpp
FixedPoint SaturatingNegate() const noexcept
```

取负，最小值取负时饱和到最大值。

- 返回：相反数。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint& operator+=(const FixedPoint& other) noexcept
```

复合赋值加法。

- 参数 `other`：加数。
- 返回：自身引用。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint& operator-=(const FixedPoint& other) noexcept
```

复合赋值减法。

- 参数 `other`：减数。
- 返回：自身引用。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint& operator*=(const FixedPoint& other) noexcept
```

复合赋值乘法。

- 参数 `other`：乘数。
- 返回：自身引用。
#### `FixedPoint::operator`（方法）

```cpp
FixedPoint& operator/=(const FixedPoint& other) noexcept
```

复合赋值除法。

- 参数 `other`：除数。
- 返回：自身引用。
#### `FixedPoint::operator`（方法）

```cpp
bool operator==(const FixedPoint& other) const noexcept
```

相等比较（按缩放值）。

- 参数 `other`：另一个定点数。
- 返回：相等时 true。
#### `FixedPoint::operator`（方法）

```cpp
bool operator!=(const FixedPoint& other) const noexcept
```

不等比较。

- 参数 `other`：另一个定点数。
- 返回：不等时 true。
#### `FixedPoint::operator`（方法）

```cpp
bool operator<(const FixedPoint& other) const noexcept
```

小于比较。

- 参数 `other`：另一个定点数。
- 返回：小于时 true。
#### `FixedPoint::operator`（方法）

```cpp
bool operator<=(const FixedPoint& other) const noexcept
```

小于等于比较。

- 参数 `other`：另一个定点数。
- 返回：小于等于时 true。
#### `FixedPoint::operator`（方法）

```cpp
bool operator>(const FixedPoint& other) const noexcept
```

大于比较。

- 参数 `other`：另一个定点数。
- 返回：大于时 true。
#### `FixedPoint::operator`（方法）

```cpp
bool operator>=(const FixedPoint& other) const noexcept
```

大于等于比较。

- 参数 `other`：另一个定点数。
- 返回：大于等于时 true。
#### `FixedPoint::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

是否为零。

- 返回：为零时 true。
#### `FixedPoint::Abs`（方法）

```cpp
FixedPoint Abs() const noexcept
```

取绝对值。

- 返回：绝对值。
#### `FixedPoint::Min`（方法）

```cpp
FixedPoint Min(const FixedPoint& other) const noexcept
```

最小 / 最大。

- 参数 `other`：另一个定点数。
- 返回：较小者。
#### `FixedPoint::Max`（方法）

```cpp
FixedPoint Max(const FixedPoint& other) const noexcept
```

取较大者。

- 参数 `other`：另一个定点数。
- 返回：较大者。
#### `FixedPoint::Clamp`（方法）

```cpp
FixedPoint Clamp(const FixedPoint& low, const FixedPoint& high) const noexcept
```

限制到区间 [low, high]。

- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：夹取后的值。
#### `FixedPoint::Round`（方法）

```cpp
FixedPoint Round(Int32 decimals) const noexcept
```

四舍五入到指定**十进制**小数位（返回新的定点数）。

- 参数 `decimals`：保留的小数位。
- 返回：舍入后的值。
#### `Q16_16`（别名）

```cpp
using Q16_16 = FixedPoint<Int64, 16>
```

常用的 Q16.16。

#### `Q32_32`（别名）

```cpp
using Q32_32 = FixedPoint<Int64, 32>
```

常用的 Q32.32（范围小、精度高）。

#### `Q8_24`（别名）

```cpp
using Q8_24 = FixedPoint<Int32, 24>
```

Q8.24，适合音频样本。

## ASL/Numerics/Geometry.h

#### `Vector2`（类型）

```cpp
struct Vector2 {
```

类型 `Vector2`：职责与用法见下列公开成员。

#### `Vector2::X`（字段）

```cpp
float X
```

向量在 X 轴（水平方向）上的分量，单精度浮点；坐标系为库的默认二维笛卡尔系。

#### `Vector2::Y`（字段）

```cpp
float Y
```

向量在 Y 轴（垂直方向）上的分量，单精度浮点。

#### `Vector2::Vector2`（方法）

```cpp
constexpr Vector2() noexcept : X(0.0f), Y(0.0f)
```

构造零向量 (0, 0)。各分量确定为零，可作为累加初值或空位置使用；constexpr，可在编译期构造。

#### `Vector2::Vector2`（方法）

```cpp
constexpr Vector2(float x, float y) noexcept : X(x), Y(y)
```

用给定的 X、Y 分量构造二维向量，分量即笛卡尔坐标，无单位约束（由调用方约定是位置、方向还是纹理坐标）。

- 参数 `x`：X 轴分量，可为任意有限或无穷浮点值。
- 参数 `y`：Y 轴分量，可为任意有限或无穷浮点值。
#### `Vector2::Zero`（方法）

```cpp
static constexpr Vector2 Zero() noexcept
```

返回零向量 (0, 0)，各分量皆为零；常作为归一化失败时的退化返回值。

- 返回：分量为 (0, 0) 的常量向量。
#### `Vector2::One`（方法）

```cpp
static constexpr Vector2 One() noexcept
```

返回各分量均为 1 的向量 (1, 1)，常用于按分量缩放的乘数。

- 返回：分量为 (1, 1) 的常量向量。
#### `Vector2::UnitX`（方法）

```cpp
static constexpr Vector2 UnitX() noexcept
```

返回 X 轴单位向量 (1, 0)，长度为 1，可作为水平基向量。

- 返回：分量为 (1, 0) 的常量单位向量。
#### `Vector2::UnitY`（方法）

```cpp
static constexpr Vector2 UnitY() noexcept
```

返回 Y 轴单位向量 (0, 1)，长度为 1，可作为垂直基向量。

- 返回：分量为 (0, 1) 的常量单位向量。
#### `Vector2::LengthSquared`（方法）

```cpp
float LengthSquared() const noexcept
```

返回向量长度的平方（X²+Y²），避免开方，常用于距离比较与规范化前的判定。退化情形：零向量返回 0。

- 返回：非负的长度平方；零向量为 0，溢出时为无穷大。
#### `Vector2::Length`（方法）

```cpp
float Length() const noexcept
```

返回欧几里得长度 √(X²+Y²)，采用标准 sqrt。退化情形：零向量长度为 0。

- 返回：非负长度；零向量返回 0。
#### `Vector2::Dot`（方法）

```cpp
static float Dot(const Vector2& left, const Vector2& right) noexcept
```

计算两个二维向量的点积（内积），结果等于两者长度乘积再乘夹角余弦。几何上可用于判断垂直（点积为 0）与同向/反向。

- 参数 `left`：第一个向量，可为任意方向。
- 参数 `right`：第二个向量，可为任意方向。
- 返回：点积标量：大于 0 表示夹角小于 90°，等于 0 表示垂直，小于 0 表示夹角大于 90°。
#### `Vector2::Distance`（方法）

```cpp
static float Distance(const Vector2& left, const Vector2& right) noexcept
```

计算两点之间的欧几里得距离，等价于 (left-right) 的长度。适合需要真实距离（含开方）的场合。

- 参数 `left`：第一个点的坐标。
- 参数 `right`：第二个点的坐标。
- 返回：非负距离；两点重合时为 0。若只想比较远近应使用 DistanceSquared 避免开方。
#### `Vector2::DistanceSquared`（方法）

```cpp
static float DistanceSquared(const Vector2& left, const Vector2& right) noexcept
```

返回两点间距离的平方，避免开方运算。用于距离排序、半径比较等只需相对大小的场景。

- 参数 `left`：第一个点的坐标。
- 参数 `right`：第二个点的坐标。
- 返回：非负的距离平方；两点重合时为 0。
#### `Vector2::Normalize`（方法）

```cpp
Vector2 Normalize() const noexcept
```

把向量归一化为长度 1 的单位向量，保持方向不变。退化情形：零向量无法定义方向，返回 Zero() 而非除零。

- 返回：单位向量；若原向量长度为 0 则返回零向量 (0, 0)。
#### `Vector2::Lerp`（方法）

```cpp
static Vector2 Lerp(const Vector2& a, const Vector2& b, float amount) noexcept
```

按分量在两向量之间做线性插值（a + (b-a)*amount）。amount 为 0 精确返回 a，为 1 精确返回 b，中间值按比例混合；不做夹取，超出范围会外插。

- 参数 `a`：插值起点，对应 amount=0。
- 参数 `b`：插值终点，对应 amount=1。
- 参数 `amount`：插值权重，通常在 [0, 1] 内；可超出以实现外插。
- 返回：各分量分别插值得到的向量。
#### `Vector2::Min`（方法）

```cpp
static Vector2 Min(const Vector2& a, const Vector2& b) noexcept
```

对两个向量逐分量取较小值，用于把点限制在矩形区域的左下边界。

- 参数 `a`：第一个向量。
- 参数 `b`：第二个向量。
- 返回：各分量均为两者对应分量较小者的向量。
#### `Vector2::Max`（方法）

```cpp
static Vector2 Max(const Vector2& a, const Vector2& b) noexcept
```

对两个向量逐分量取较大值，用于把点限制在矩形区域的右上边界。

- 参数 `a`：第一个向量。
- 参数 `b`：第二个向量。
- 返回：各分量均为两者对应分量较大者的向量。
#### `Vector2::Abs`（方法）

```cpp
static Vector2 Abs(const Vector2& value) noexcept
```

对向量各分量取绝对值，常用于求包围盒尺寸或忽略符号的差异度量。

- 参数 `value`：输入向量，分量可为负。
- 返回：各分量均非负的向量。
#### `Vector2::Transform`（方法）

```cpp
static Vector2 Transform(const Vector2& position, const Matrix3x2& matrix) noexcept
```

用 3×2 仿射矩阵变换二维点（行向量约定 v' = v·M，含平移）。矩阵第三行的 M31/M32 为平移量；注意与 TransformNormal 的区别在于本函数包含平移。

- 参数 `position`：待变换的点坐标。
- 参数 `matrix`：2D 仿射变换矩阵，按行向量约定解释。
- 返回：变换后的点坐标；若矩阵为单位矩阵则结果不变。
#### `Vector2::operator`（方法）

```cpp
Vector2 operator+(const Vector2& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector2::operator`（方法）

```cpp
Vector2 operator-(const Vector2& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector2::operator`（方法）

```cpp
Vector2 operator*(float scalar) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Vector2::operator`（方法）

```cpp
Vector2 operator/(float scalar) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Vector2::operator`（方法）

```cpp
Vector2 operator-() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Vector2::operator`（方法）

```cpp
bool operator==(const Vector2& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector2::operator`（方法）

```cpp
bool operator!=(const Vector2& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector2::ToString`（方法）

```cpp
String ToString() const
```

把向量格式化为 "<X, Y>" 的可读字符串，分量以双精度输出以保留精度。用于调试与日志，非本地化。

- 返回：形如 "<1, 2>" 的字符串。
#### `Vector3`（类型）

```cpp
struct Vector3 {
```

类型 `Vector3`：职责与用法见下列公开成员。

#### `Vector3::X`（字段）

```cpp
float X
```

向量的 X 分量，对应默认右手系中的水平轴，单精度浮点。

#### `Vector3::Y`（字段）

```cpp
float Y
```

向量的 Y 分量，对应默认右手系中的垂直轴，单精度浮点。

#### `Vector3::Z`（字段）

```cpp
float Z
```

向量的 Z 分量，对应默认右手系中的深度轴；在右手系中相机默认看向 -Z。

#### `Vector3::Vector3`（方法）

```cpp
constexpr Vector3() noexcept : X(0.0f), Y(0.0f), Z(0.0f)
```

构造零向量 (0, 0, 0)。constexpr，可在编译期使用；常作为累加初值或退化返回值。

#### `Vector3::Vector3`（方法）

```cpp
constexpr Vector3(float x, float y, float z) noexcept : X(x), Y(y), Z(z)
```

用给定的 X、Y、Z 分量构造三维向量，分量即笛卡尔坐标，无单位约束（由调用方约定为位置、方向或法线等）。

- 参数 `x`：X 轴分量，可为任意浮点值。
- 参数 `y`：Y 轴分量，可为任意浮点值。
- 参数 `z`：Z 轴分量，可为任意浮点值。
#### `Vector3::Zero`（方法）

```cpp
static constexpr Vector3 Zero() noexcept
```

返回零向量 (0, 0, 0)，各分量皆为零；常用于归一化退化情形的返回值。

- 返回：分量为 (0, 0, 0) 的常量向量。
#### `Vector3::One`（方法）

```cpp
static constexpr Vector3 One() noexcept
```

返回各分量均为 1 的向量 (1, 1, 1)，常用作按分量缩放的统一乘数。

- 返回：分量为 (1, 1, 1) 的常量向量。
#### `Vector3::UnitX`（方法）

```cpp
static constexpr Vector3 UnitX() noexcept
```

返回 X 轴单位向量 (1, 0, 0)，长度为 1，右手系中的水平基向量。

- 返回：分量为 (1, 0, 0) 的常量单位向量。
#### `Vector3::UnitY`（方法）

```cpp
static constexpr Vector3 UnitY() noexcept
```

返回 Y 轴单位向量 (0, 1, 0)，长度为 1，右手系中的垂直基向量。

- 返回：分量为 (0, 1, 0) 的常量单位向量。
#### `Vector3::UnitZ`（方法）

```cpp
static constexpr Vector3 UnitZ() noexcept
```

返回 Z 轴单位向量 (0, 0, 1)，长度为 1，右手系中的深度基向量。

- 返回：分量为 (0, 0, 1) 的常量单位向量。
#### `Vector3::LengthSquared`（方法）

```cpp
float LengthSquared() const noexcept
```

返回向量长度的平方（X²+Y²+Z²），避免开方，用于长度比较与归一化判定。退化情形：零向量返回 0。

- 返回：非负的长度平方；零向量为 0。
#### `Vector3::Length`（方法）

```cpp
float Length() const noexcept
```

返回欧几里得长度 √(X²+Y²+Z²)。退化情形：零向量长度为 0。

- 返回：非负长度；零向量返回 0。
#### `Vector3::Dot`（方法）

```cpp
static float Dot(const Vector3& left, const Vector3& right) noexcept
```

计算两个三维向量的点积，等于长度乘积乘夹角余弦；可用于判定垂直、同向或反向，也是平面方程与投影运算的基础。

- 参数 `left`：第一个向量。
- 参数 `right`：第二个向量。
- 返回：点积标量：大于 0 夹角小于 90°，为 0 垂直，小于 0 夹角大于 90°。
#### `Vector3::Cross`（方法）

```cpp
static Vector3 Cross(const Vector3& left, const Vector3& right) noexcept
```

计算两个向量的叉积，结果同时垂直于两者，方向遵循右手定则（右手系）。退化情形：两向量平行（含共线的零向量）时结果必为零向量，因为 sin(0)=0。

- 参数 `left`：第一个向量。
- 参数 `right`：第二个向量。
- 返回：垂直向量，其长度等于两向量长度与夹角正弦的乘积；平行或任一为零时返回零向量。
#### `Vector3::Distance`（方法）

```cpp
static float Distance(const Vector3& left, const Vector3& right) noexcept
```

计算三维空间中两点间的欧几里得距离，等价于 (left-right) 的长度。需要真实距离（含开方）时使用。

- 参数 `left`：第一个点的坐标。
- 参数 `right`：第二个点的坐标。
- 返回：非负距离；两点重合时为 0。仅比较远近时优先用 DistanceSquared。
#### `Vector3::DistanceSquared`（方法）

```cpp
static float DistanceSquared(const Vector3& left, const Vector3& right) noexcept
```

返回两点间距离的平方，避免开方；适合距离排序、剔除半径比较等场景。

- 参数 `left`：第一个点的坐标。
- 参数 `right`：第二个点的坐标。
- 返回：非负的距离平方；两点重合时为 0。
#### `Vector3::Normalize`（方法）

```cpp
Vector3 Normalize() const noexcept
```

把向量归一化为长度 1 的单位向量，保持方向。退化情形：零向量方向未定义，返回 Zero() 而非除零。

- 返回：单位向量；原向量长度为 0 时返回零向量。
#### `Vector3::Normalize`（方法）

```cpp
static Vector3 Normalize(const Vector3& value) noexcept
```

Normalize 的静态重载，对给定向量求单位向量，语义与实例版本一致。

- 参数 `value`：待归一化的向量；零向量返回 Zero()。
- 返回：单位向量，或零向量（输入为零时）。
#### `Vector3::Lerp`（方法）

```cpp
static Vector3 Lerp(const Vector3& a, const Vector3& b, float amount) noexcept
```

按分量在两向量间做线性插值（a + (b-a)*amount）。amount=0 返回 a，=1 返回 b；不夹取，超出区间可外插。

- 参数 `a`：插值起点，对应 amount=0。
- 参数 `b`：插值终点，对应 amount=1。
- 参数 `amount`：插值权重，通常位于 [0, 1]。
- 返回：各分量分别插值得到的向量。
#### `Vector3::Min`（方法）

```cpp
static Vector3 Min(const Vector3& a, const Vector3& b) noexcept
```

对两个向量逐分量取较小值，用于构造包围盒的最小角点。

- 参数 `a`：第一个向量。
- 参数 `b`：第二个向量。
- 返回：各分量为对应分量较小者的向量。
#### `Vector3::Max`（方法）

```cpp
static Vector3 Max(const Vector3& a, const Vector3& b) noexcept
```

对两个向量逐分量取较大值，用于构造包围盒的最大角点。

- 参数 `a`：第一个向量。
- 参数 `b`：第二个向量。
- 返回：各分量为对应分量较大者的向量。
#### `Vector3::Abs`（方法）

```cpp
static Vector3 Abs(const Vector3& value) noexcept
```

对向量各分量取绝对值，常用于求包围盒尺寸或忽略符号的差异度量。

- 参数 `value`：输入向量，分量可为负。
- 返回：各分量均非负的向量。
#### `Vector3::Clamp`（方法）

```cpp
static Vector3 Clamp(const Vector3& value, const Vector3& min, const Vector3& max) noexcept
```

把向量逐分量限制在 [min, max] 区间内，用于约束点到轴对齐包围盒中。约定 min 的各分量不大于 max，否则结果未定义。

- 参数 `value`：待夹取的值。
- 参数 `min`：各轴下界。
- 参数 `max`：各轴上界，应逐分量不小于 min。
- 返回：各分量均在对应上下界内的向量。
#### `Vector3::Transform`（方法）

```cpp
static Vector3 Transform(const Vector3& position, const Matrix4x4& matrix) noexcept
```

用 4×4 矩阵变换三维点（行向量约定 v'=v·M），包含平移。实现中按 w 分量做透视除法：当 w 非 0 且非 1 时把结果除以 w。

- 参数 `position`：待变换的点坐标（w 隐含为 1）。
- 参数 `matrix`：变换矩阵，其 M41/M42/M43 为平移项。
- 返回：变换后的点；w=1 时即为仿射变换结果。
#### `Vector3::TransformNormal`（方法）

```cpp
static Vector3 TransformNormal(const Vector3& normal, const Matrix4x4& matrix) noexcept
```

用矩阵的左上 3×3 部分变换法线，忽略平移项（法线是方向而非位置）。注意非等比缩放下直接用此函数会产生偏差，严格做法应使用逆转置矩阵。

- 参数 `normal`：待变换的法线方向，无需为单位向量。
- 参数 `matrix`：变换矩阵，仅其旋转/缩放部分参与。
- 返回：变换后的法线方向，通常需再归一化。
#### `Vector3::Transform`（方法）

```cpp
static Vector3 Transform(const Vector3& position, const Quaternion& rotation) noexcept
```

用四元数表示的旋转变换点，等价于先把四元数转成旋转矩阵再做点变换，无平移。

- 参数 `position`：待旋转的点坐标。
- 参数 `rotation`：表示旋转的四元数，理想情况为单位四元数；非单位时结果包含缩放。
- 返回：绕原点旋转后的点坐标。
#### `Vector3::operator`（方法）

```cpp
Vector3 operator+(const Vector3& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
Vector3 operator-(const Vector3& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
Vector3 operator*(float scalar) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
Vector3 operator/(float scalar) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
Vector3 operator-() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
Vector3& operator+=(const Vector3& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
Vector3& operator-=(const Vector3& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
Vector3& operator*=(float scalar) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
bool operator==(const Vector3& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector3::operator`（方法）

```cpp
bool operator!=(const Vector3& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector3::ToString`（方法）

```cpp
String ToString() const
```

把向量格式化为 "<X, Y, Z>" 的可读字符串，分量以双精度输出。用于调试与日志。

- 返回：形如 "<1, 2, 3>" 的字符串。
#### `Vector4`（类型）

```cpp
struct Vector4 {
```

类型 `Vector4`：职责与用法见下列公开成员。

#### `Vector4::X`（字段）

```cpp
float X
```

向量的 X 分量；作为齐次坐标时对应 x/w，作为颜色时对应红通道。

#### `Vector4::Y`（字段）

```cpp
float Y
```

向量的 Y 分量；作为齐次坐标时对应 y/w，作为颜色时对应绿通道。

#### `Vector4::Z`（字段）

```cpp
float Z
```

向量的 Z 分量；作为齐次坐标时对应 z/w，作为颜色时对应蓝通道。

#### `Vector4::W`（字段）

```cpp
float W
```

向量的 W 分量；语义取决于用途：齐次坐标为缩放因子（点通常取 1、方向取 0），颜色为 alpha，也可作通用第四分量。

#### `Vector4::Vector4`（方法）

```cpp
constexpr Vector4() noexcept : X(0.0f), Y(0.0f), Z(0.0f), W(0.0f)
```

构造四分量全为 0 的向量 (0, 0, 0, 0)。constexpr，可作为累加初值。

#### `Vector4::Vector4`（方法）

```cpp
constexpr Vector4(float x, float y, float z, float w) noexcept : X(x), Y(y), Z(z), W(w)
```

用四个分量直接构造四维向量，各分量含义由调用方约定（位置/方向齐次坐标或 RGBA）。

- 参数 `x`：X 分量。
- 参数 `y`：Y 分量。
- 参数 `z`：Z 分量。
- 参数 `w`：W 分量，齐次坐标中 1 表示点、0 表示方向。
#### `Vector4::Vector4`（方法）

```cpp
constexpr Vector4(const Vector3& value, float w) noexcept : X(value.X), Y(value.Y), Z(value.Z), W(w)
```

用三维向量加一个 W 分量构造四维向量，常用于把三维位置 (x,y,z,1) 或方向 (x,y,z,0) 提升为齐次坐标。

- 参数 `value`：提供 X/Y/Z 的三维向量。
- 参数 `w`：W 分量，1 表示点、0 表示方向。
#### `Vector4::Zero`（方法）

```cpp
static constexpr Vector4 Zero() noexcept
```

返回零向量 (0, 0, 0, 0)，各分量皆为零。

- 返回：分量为 (0, 0, 0, 0) 的常量向量。
#### `Vector4::One`（方法）

```cpp
static constexpr Vector4 One() noexcept
```

返回各分量均为 1 的向量 (1, 1, 1, 1)。

- 返回：分量为 (1, 1, 1, 1) 的常量向量。
#### `Vector4::UnitX`（方法）

```cpp
static constexpr Vector4 UnitX() noexcept
```

返回 X 轴单位向量 (1, 0, 0, 0)。

- 返回：分量为 (1, 0, 0, 0) 的常量单位向量。
#### `Vector4::UnitY`（方法）

```cpp
static constexpr Vector4 UnitY() noexcept
```

返回 Y 轴单位向量 (0, 1, 0, 0)。

- 返回：分量为 (0, 1, 0, 0) 的常量单位向量。
#### `Vector4::UnitZ`（方法）

```cpp
static constexpr Vector4 UnitZ() noexcept
```

返回 Z 轴单位向量 (0, 0, 1, 0)。

- 返回：分量为 (0, 0, 1, 0) 的常量单位向量。
#### `Vector4::UnitW`（方法）

```cpp
static constexpr Vector4 UnitW() noexcept
```

返回 W 轴单位向量 (0, 0, 0, 1)，齐次坐标中表示缩放因子为 1。

- 返回：分量为 (0, 0, 0, 1) 的常量单位向量。
#### `Vector4::LengthSquared`（方法）

```cpp
float LengthSquared() const noexcept
```

返回四分量长度的平方（X²+Y²+Z²+W²），避免开方。退化情形：零向量为 0。

- 返回：非负的长度平方。
#### `Vector4::Length`（方法）

```cpp
float Length() const noexcept
```

返回四分量的欧几里得长度 √(X²+Y²+Z²+W²)。退化情形：零向量长度为 0。

- 返回：非负长度；零向量返回 0。
#### `Vector4::Dot`（方法）

```cpp
static float Dot(const Vector4& left, const Vector4& right) noexcept
```

计算两个四维向量的点积，含 W 分量；几何上可判定四维夹角，图形中常用于齐次坐标的点积运算。

- 参数 `left`：第一个向量。
- 参数 `right`：第二个向量。
- 返回：点积标量：为 0 表示四维正交。
#### `Vector4::Normalize`（方法）

```cpp
Vector4 Normalize() const noexcept
```

把四分向量归一化为长度 1，保持方向。退化情形：零向量返回 Zero() 而非除零。

- 返回：单位向量；原向量长度为 0 时返回零向量。
#### `Vector4::Lerp`（方法）

```cpp
static Vector4 Lerp(const Vector4& a, const Vector4& b, float amount) noexcept
```

按分量在两向量间做线性插值（a + (b-a)*amount），含 W 分量。amount=0 返回 a，=1 返回 b；不夹取。

- 参数 `a`：插值起点，对应 amount=0。
- 参数 `b`：插值终点，对应 amount=1。
- 参数 `amount`：插值权重，通常位于 [0, 1]。
- 返回：四个分量分别插值得到的向量。
#### `Vector4::Transform`（方法）

```cpp
static Vector4 Transform(const Vector4& vector, const Matrix4x4& matrix) noexcept
```

用 4×4 矩阵变换四维向量（行向量约定 v'=v·M），四个分量都参与运算，不做透视除法（与 Vector3::Transform 不同）。适合齐次坐标与法线的完整变换。

- 参数 `vector`：待变换的四维向量，各分量含义由调用方约定。
- 参数 `matrix`：4×4 变换矩阵。
- 返回：变换后的四维向量。
#### `Vector4::operator`（方法）

```cpp
Vector4 operator+(const Vector4& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector4::operator`（方法）

```cpp
Vector4 operator-(const Vector4& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector4::operator`（方法）

```cpp
Vector4 operator*(float scalar) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Vector4::operator`（方法）

```cpp
Vector4 operator/(float scalar) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Vector4::operator`（方法）

```cpp
bool operator==(const Vector4& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Vector4::operator`（方法）

```cpp
bool operator!=(const Vector4& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Quaternion`（类型）

```cpp
struct Quaternion {
```

类型 `Quaternion`：职责与用法见下列公开成员。

#### `Quaternion::X`（字段）

```cpp
float X
```

四元数的虚部 X 分量，与 Y/Z 一起编码旋转轴方向（轴乘以半角正弦）。

#### `Quaternion::Y`（字段）

```cpp
float Y
```

四元数的虚部 Y 分量。

#### `Quaternion::Z`（字段）

```cpp
float Z
```

四元数的虚部 Z 分量。

#### `Quaternion::W`（字段）

```cpp
float W
```

四元数的实部 W 分量，等于旋转半角的余弦；单位四元数要求 X²+Y²+Z²+W²=1。

#### `Quaternion::Quaternion`（方法）

```cpp
constexpr Quaternion() noexcept : X(0.0f), Y(0.0f), Z(0.0f), W(0.0f)
```

构造 (0, 0, 0, 0) 四元数。注意这既不是单位四元数也不代表任何旋转，常作为待赋值的占位；需要单位旋转请用 Identity()。

#### `Quaternion::Quaternion`（方法）

```cpp
constexpr Quaternion(float x, float y, float z, float w) noexcept : X(x), Y(y), Z(z), W(w)
```

用四个分量直接构造四元数。调用方应保证表示旋转时满足单位长度约束，否则先调用 Normalize()。

- 参数 `x`：虚部 X 分量。
- 参数 `y`：虚部 Y 分量。
- 参数 `z`：虚部 Z 分量。
- 参数 `w`：实部 W 分量。
#### `Quaternion::Quaternion`（方法）

```cpp
constexpr Quaternion(const Vector3& vector, float w) noexcept : X(vector.X), Y(vector.Y), Z(vector.Z), W(w)
```

用三维虚部向量与实部标量构造四元数，常见于从轴角或矩阵提取的结果。

- 参数 `vector`：虚部 (X, Y, Z)，编码旋转轴与半角正弦。
- 参数 `w`：实部，旋转半角的余弦。
#### `Quaternion::Identity`（方法）

```cpp
static constexpr Quaternion Identity() noexcept
```

返回单位四元数 (0, 0, 0, 1)，表示恒等旋转（无任何旋转）。可作为旋转累加的初值。

- 返回：代表恒等旋转的单位四元数。
#### `Quaternion::LengthSquared`（方法）

```cpp
float LengthSquared() const noexcept
```

返回四个分量平方和，即四元数模长的平方。单位四元数该值为 1；用于避免开方的长度判定。

- 返回：非负的模长平方。
#### `Quaternion::Length`（方法）

```cpp
float Length() const noexcept
```

返回四元数的模长 √(X²+Y²+Z²+W²)。表示旋转时应为 1，否则需归一化。

- 返回：非负模长；零四元数为 0。
#### `Quaternion::Normalize`（方法）

```cpp
Quaternion Normalize() const noexcept
```

把四元数归一化为单位长度，保持所表示的旋转不变。退化情形：零四元数无法定义旋转，返回 Identity() 而非除零。

- 返回：单位四元数；若原模长为 0 则返回恒等四元数。
#### `Quaternion::Conjugate`（方法）

```cpp
Quaternion Conjugate() const noexcept
```

返回四元数的共轭 (-X, -Y, -Z, W)，即虚部取反。对单位四元数，共轭等于逆，可表示反向旋转。

- 返回：共轭四元数；对单位四元数即为逆旋转。
#### `Quaternion::Inverse`（方法）

```cpp
Quaternion Inverse() const noexcept
```

返回四元数的逆（共轭除以模长平方），满足 q·q⁻¹=Identity。退化情形：零四元数无逆，返回 Identity() 而非除零。单位四元数的逆等于其共轭。

- 返回：逆四元数；零四元数返回恒等四元数。
#### `Quaternion::Dot`（方法）

```cpp
static float Dot(const Quaternion& left, const Quaternion& right) noexcept
```

计算两个四元数的点积。对单位四元数，其绝对值等于两者夹角半角的余弦，常用于 Slerp 中判定是否需翻转符号以走最短路径。

- 参数 `left`：第一个四元数。
- 参数 `right`：第二个四元数。
- 返回：点积标量；单位四元数下越接近 1 表示旋转越接近。
#### `Quaternion::CreateFromAxisAngle`（方法）

```cpp
static Quaternion CreateFromAxisAngle(const Vector3& axis, float radians) noexcept
```

由旋转轴与绕轴角度（弧度）构造单位四元数。轴内部会被归一化，退化情形：零向量轴归一化后为零，所得四元数不代表有效旋转。

- 参数 `axis`：旋转轴方向，无需为单位向量，但不能为零向量。
- 参数 `radians`：绕轴旋转角度，单位为弧度，正值遵循右手定则。
- 返回：表示指定旋转的单位四元数。
#### `Quaternion::CreateFromYawPitchRoll`（方法）

```cpp
static Quaternion CreateFromYawPitchRoll(float yaw, float pitch, float roll) noexcept
```

偏航（绕 Y）- 俯仰（绕 X）- 翻滚（绕 Z）组合旋转，参数顺序与 .NET 一致。应用顺序为先 roll 再 pitch 最后 yaw（内旋）。

- 参数 `yaw`：偏航角（绕 Y 轴），单位为弧度。
- 参数 `pitch`：俯仰角（绕 X 轴），单位为弧度。
- 参数 `roll`：翻滚角（绕 Z 轴），单位为弧度。
- 返回：表示三者组合旋转的单位四元数。
#### `Quaternion::CreateFromRotationMatrix`（方法）

```cpp
static Quaternion CreateFromRotationMatrix(const Matrix4x4& matrix) noexcept
```

从纯旋转矩阵提取等价四元数，内部按矩阵迹（trace）分情况选取最稳定的分支以避免开方放大误差。输入应为正交旋转矩阵；含缩放的矩阵结果不代表纯旋转。

- 参数 `matrix`：4×4 变换矩阵，其左上 3×3 应为旋转部分。
- 返回：表示相同旋转的单位四元数。
#### `Quaternion::Multiply`（方法）

```cpp
static Quaternion Multiply(const Quaternion& left, const Quaternion& right) noexcept
```

四元数乘法：结果表示先施加 left 再施加 right 的复合旋转（与 .NET 的 Multiply 语义一致）。对单位四元数结果仍为单位四元数。

- 参数 `left`：先作用的旋转四元数。
- 参数 `right`：后作用的旋转四元数。
- 返回：复合旋转四元数；顺序不可交换。
#### `Quaternion::Concatenate`（方法）

```cpp
static Quaternion Concatenate(const Quaternion& left, const Quaternion& right) noexcept
```

连接两个旋转，使结果等价于先应用 left 旋转再应用 right 旋转；内部通过 Multiply(right, left) 实现，与矩阵乘法的连接顺序对应。

- 参数 `left`：先应用的旋转。
- 参数 `right`：后应用的旋转。
- 返回：连接后的复合旋转四元数。
#### `Quaternion::Lerp`（方法）

```cpp
static Quaternion Lerp(const Quaternion& a, const Quaternion& b, float amount) noexcept
```

对两个四元数逐分量线性插值后再归一化（nlerp）。比 Slerp 更快，但中间角度变化非匀速；适用于对精度要求不高或需要高频调用的场景。

- 参数 `a`：插值起点旋转。
- 参数 `b`：插值终点旋转。
- 参数 `amount`：插值权重，通常在 [0, 1] 内。
- 返回：插值并归一化后的单位四元数。
#### `Quaternion::Slerp`（方法）

```cpp
static Quaternion Slerp(const Quaternion& a, Quaternion b, float amount) noexcept
```

球面线性插值，在四元数超球面上匀速插值，得到恒定角速度的旋转过渡，适合相机与刚体动画。内部会翻转 b 的符号以走最短弧；当两者极为接近时退化为 Lerp 以避免除以接近零的正弦。

- 参数 `a`：起点单位四元数。
- 参数 `b`：终点单位四元数，按值传入以便内部翻转符号。
- 参数 `amount`：插值参数，通常在 [0, 1] 内；0 返回 a，1 返回 b。
- 返回：球面插值后的单位四元数。
#### `Quaternion::operator`（方法）

```cpp
Quaternion operator+(const Quaternion& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Quaternion::operator`（方法）

```cpp
Quaternion operator-(const Quaternion& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Quaternion::operator`（方法）

```cpp
Quaternion operator*(float scalar) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `scalar`：输入参数 `scalar`。
- 返回：操作结果。
#### `Quaternion::operator`（方法）

```cpp
Quaternion operator*(const Quaternion& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Quaternion::operator`（方法）

```cpp
bool operator==(const Quaternion& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Quaternion::operator`（方法）

```cpp
bool operator!=(const Quaternion& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Quaternion::ToString`（方法）

```cpp
String ToString() const
```

把四元数格式化为 "{X:x Y:y Z:z W:w}" 的可读字符串，分量以双精度输出。用于调试与日志。

- 返回：形如 "{X:0 Y:0 Z:0 W:1}" 的字符串。
#### `Matrix3x2`（类型）

```cpp
struct Matrix3x2 {
```

类型 `Matrix3x2`：职责与用法见下列公开成员。

#### `Matrix3x2::M12`（字段）

```cpp
float M11, M12
```

矩阵第一行元素 M11、M12：按行向量约定参与 v'=v·M 变换，分别把输入 X 贡献到结果 X、Y。

#### `Matrix3x2::M22`（字段）

```cpp
float M21, M22
```

矩阵第二行元素 M21、M22：分别把输入 Y 贡献到结果 X、Y。

#### `Matrix3x2::M32`（字段）

```cpp
float M31, M32
```

矩阵第三行元素 M31、M32：二维仿射变换的平移分量，分别加到结果 X、Y 上。

#### `Matrix3x2::Matrix3x2`（方法）

```cpp
constexpr Matrix3x2() noexcept : M11(0.0f), M12(0.0f), M21(0.0f), M22(0.0f), M31(0.0f), M32(0.0f)
```

构造全零矩阵。注意零矩阵不是单位矩阵，用作变换会塌缩所有点；需要恒等变换请用 Identity()。

#### `Matrix3x2::Matrix3x2`（方法）

```cpp
constexpr Matrix3x2(float m11, float m12, float m21, float m22, float m31, float m32) noexcept : M11(m11), M12(m12), M21(m21), M22(m22), M31(m31), M32(m32)
```

按行主序用六个分量构造 3×2 仿射矩阵，参数与字段 M11..M32 一一对应。

- 参数 `m11`：第一行第一列，输入 X 到输出 X 的系数。
- 参数 `m12`：第一行第二列，输入 X 到输出 Y 的系数。
- 参数 `m21`：第二行第一列，输入 Y 到输出 X 的系数。
- 参数 `m22`：第二行第二列，输入 Y 到输出 Y 的系数。
- 参数 `m31`：第三行第一列，X 方向平移量。
- 参数 `m32`：第三行第二列，Y 方向平移量。
#### `Matrix3x2::Identity`（方法）

```cpp
static constexpr Matrix3x2 Identity() noexcept
```

返回 3×2 单位矩阵：左上 2×2 为单位阵、平移为 0。对任何点或向量施加该变换结果不变。

- 返回：表示恒等变换的矩阵。
#### `Matrix3x2::CreateTranslation`（方法）

```cpp
static Matrix3x2 CreateTranslation(const Vector2& position) noexcept
```

构造把点平移指定偏移的仿射矩阵，平移量写入 M31/M32。对方向向量无影响（方向不含平移）。

- 参数 `position`：平移向量，其 X/Y 分别作为 X/Y 方向平移量，单位为坐标单位。
- 返回：纯平移矩阵。
#### `Matrix3x2::CreateScale`（方法）

```cpp
static Matrix3x2 CreateScale(float x, float y) noexcept
```

构造按 X、Y 分别缩放的非均匀缩放矩阵，平移为 0。任一缩放为 0 会塌缩对应维度，行列式为 0（不可逆）。

- 参数 `x`：X 轴缩放因子，1 表示不变，负值会镜像。
- 参数 `y`：Y 轴缩放因子。
- 返回：缩放矩阵。
#### `Matrix3x2::CreateRotation`（方法）

```cpp
static Matrix3x2 CreateRotation(float radians) noexcept
```

构造绕原点旋转指定角度的矩阵（二维无轴向歧义）。按行向量约定，正角度为逆时针方向。

- 参数 `radians`：旋转角度，单位为弧度。
- 返回：纯旋转矩阵，行列式恒为 1。
#### `Matrix3x2::Determinant`（方法）

```cpp
float Determinant() const noexcept
```

返回左上 2×2 线性部分的行列式（M11·M22 − M12·M21），反映面积缩放比例与方向。行列式为 0 表示矩阵奇异、不可逆（例如某维缩放为 0）。平移分量不影响结果。

- 返回：行列式值：正值保向、负值翻向、0 表示奇异。
#### `Matrix3x2::Multiply`（方法）

```cpp
static Matrix3x2 Multiply(const Matrix3x2& left, const Matrix3x2& right) noexcept
```

计算两个 3×2 仿射矩阵的乘积，等价于先施加 left 再施加 right 的复合变换；平移部分按行向量约定正确累积。矩阵乘法不满足交换律。

- 参数 `left`：先施加的变换矩阵。
- 参数 `right`：后施加的变换矩阵。
- 返回：复合变换矩阵。
#### `Matrix3x2::operator`（方法）

```cpp
Matrix3x2 operator*(const Matrix3x2& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Matrix3x2::Invert`（方法）

```cpp
Matrix3x2 Invert() const noexcept
```

求仿射矩阵的逆变换，可抵消原矩阵的平移、旋转与缩放效果。退化情形：行列式为 0（奇异矩阵，如零缩放）时返回 Identity() 而非报错，与 .NET 的容错行为一致。

- 返回：逆矩阵；奇异时返回单位矩阵。对可逆矩阵，满足 M·M⁻¹=Identity。
#### `Matrix4x4`（类型）

```cpp
struct Matrix4x4 {
```

类型 `Matrix4x4`：职责与用法见下列公开成员。

#### `Matrix4x4::M14`（字段）

```cpp
float M11, M12, M13, M14
```

矩阵第一行的四个元素 M11..M14：按行向量约定 v'=v·M，M14 参与透视投影的 w 分量计算。

#### `Matrix4x4::M24`（字段）

```cpp
float M21, M22, M23, M24
```

矩阵第二行的四个元素 M21..M24。

#### `Matrix4x4::M34`（字段）

```cpp
float M31, M32, M33, M34
```

矩阵第三行的四个元素 M31..M34，其中 M34 通常置 -1 用于透视除法。

#### `Matrix4x4::M44`（字段）

```cpp
float M41, M42, M43, M44
```

矩阵第四行的四个元素 M41..M44：M41/M42/M43 为平移分量（行向量约定），M44 为齐次缩放。

#### `Matrix4x4::Matrix4x4`（方法）

```cpp
constexpr Matrix4x4() noexcept : M11(0.0f), M12(0.0f), M13(0.0f), M14(0.0f) , M21(0.0f), M22(0.0f), M23(0.0f), M24(0.0f) , M31(0.0f), M32(0.0f), M33(0.0f), M34(0.0f) , M41(0.0f), M42(0.0f), M43(0.0f), M44(0.0f)
```

构造全零矩阵。零矩阵不是单位矩阵，作为变换会塌缩所有点；需要恒等变换请用 Identity()。

#### `Matrix4x4::Data`（方法）

```cpp
float* Data() noexcept
```

返回指向 M11 的可写浮点指针，把矩阵视为行主序的 16 元素连续数组，便于填充 GPU 常量缓冲或调用原生 API。static_assert 保证 16 个 float 紧密排列无填充。

- 返回：指向第一个元素 M11 的可写指针，索引顺序为 row*4+column。
#### `Matrix4x4::Data`（方法）

```cpp
const float* Data() const noexcept
```

Data 的常量重载，返回只读的行主序 16 元素数组视图。

- 返回：指向 M11 的只读指针。
#### `Matrix4x4::At`（方法）

```cpp
float At(SizeType row, SizeType column) const noexcept
```

按行、列索引读取矩阵元素（0 基）。内部按 row*4+column 线性寻址，与行主序布局一致。

- 参数 `row`：行索引，有效范围 [0, 3]；越界会导致越界访问。
- 参数 `column`：列索引，有效范围 [0, 3]；越界会导致越界访问。
- 返回：位于指定行列的浮点元素。
#### `Matrix4x4::SetAt`（方法）

```cpp
void SetAt(SizeType row, SizeType column, float value) noexcept
```

按行、列索引写入矩阵元素（0 基）。

- 参数 `row`：行索引，有效范围 [0, 3]。
- 参数 `column`：列索引，有效范围 [0, 3]。
- 参数 `value`：要写入的浮点值。
#### `Matrix4x4::Identity`（方法）

```cpp
static Matrix4x4 Identity() noexcept
```

返回 4×4 单位矩阵：对角线为 1、其余为 0。对点、向量或矩阵施加该变换结果不变，是所有工厂方法的累积起点。

- 返回：表示恒等变换的矩阵。
#### `Matrix4x4::CreateTranslation`（方法）

```cpp
static Matrix4x4 CreateTranslation(const Vector3& position) noexcept
```

构造三维平移矩阵，把平移量写入 M41/M42/M43（行向量约定的第四行）。对方向向量无影响。

- 参数 `position`：平移向量，各分量为对应轴的平移距离，单位为坐标单位。
- 返回：纯平移矩阵。
#### `Matrix4x4::CreateScale`（方法）

```cpp
static Matrix4x4 CreateScale(float scale) noexcept
```

构造三轴等比缩放矩阵（M11/M22/M33 均为 scale）。scale 为 0 时矩阵奇异、不可逆。

- 参数 `scale`：统一的缩放因子；1 表示不变，负值会翻转所有轴。
- 返回：等比缩放矩阵。
#### `Matrix4x4::CreateScale`（方法）

```cpp
static Matrix4x4 CreateScale(const Vector3& scale) noexcept
```

构造三轴非等比缩放矩阵，各分量分别作为 X/Y/Z 的缩放因子。

- 参数 `scale`：分别对应 X、Y、Z 轴缩放因子的向量；任一为 0 会使矩阵奇异。
- 返回：非等比缩放矩阵。
#### `Matrix4x4::CreateRotationX`（方法）

```cpp
static Matrix4x4 CreateRotationX(float radians) noexcept
```

构造绕 X 轴旋转的矩阵，仅影响 Y/Z 平面内的坐标，X 分量保持不变。正角度方向遵循右手定则。

- 参数 `radians`：绕 X 轴的旋转角度，单位为弧度。
- 返回：绕 X 轴的纯旋转矩阵。
#### `Matrix4x4::CreateRotationY`（方法）

```cpp
static Matrix4x4 CreateRotationY(float radians) noexcept
```

构造绕 Y 轴旋转的矩阵，仅影响 X/Z 平面内的坐标，Y 分量保持不变。正角度方向遵循右手定则。

- 参数 `radians`：绕 Y 轴的旋转角度，单位为弧度。
- 返回：绕 Y 轴的纯旋转矩阵。
#### `Matrix4x4::CreateRotationZ`（方法）

```cpp
static Matrix4x4 CreateRotationZ(float radians) noexcept
```

构造绕 Z 轴旋转的矩阵，仅影响 X/Y 平面内的坐标，Z 分量保持不变。正角度方向遵循右手定则。

- 参数 `radians`：绕 Z 轴的旋转角度，单位为弧度。
- 返回：绕 Z 轴的纯旋转矩阵。
#### `Matrix4x4::CreateFromAxisAngle`（方法）

```cpp
static Matrix4x4 CreateFromAxisAngle(const Vector3& axis, float radians) noexcept
```

构造绕任意轴旋转的矩阵（罗德里格斯公式）。轴会被归一化；退化情形：零向量轴归一化后为零，所得矩阵不代表有效旋转。

- 参数 `axis`：旋转轴方向，无需单位长度，但不能为零向量。
- 参数 `radians`：绕轴旋转角度，单位为弧度，正方向遵循右手定则。
- 返回：绕指定轴的旋转矩阵。
#### `Matrix4x4::CreateFromQuaternion`（方法）

```cpp
static Matrix4x4 CreateFromQuaternion(const Quaternion& rotation) noexcept
```

把表示旋转的四元数转换为等价的 4×4 旋转矩阵。要求输入为单位四元数；若非单位长度，所得矩阵的旋转部分会被额外缩放。

- 参数 `rotation`：单位旋转四元数。
- 返回：对应的纯旋转矩阵。
#### `Matrix4x4::CreateLookAt`（方法）

```cpp
static Matrix4x4 CreateLookAt(const Vector3& cameraPosition, const Vector3& cameraTarget, const Vector3& cameraUpVector) noexcept
```

右手系视图矩阵（相机看向 -Z）

#### `Matrix4x4::CreatePerspectiveFieldOfView`（方法）

```cpp
static Matrix4x4 CreatePerspectiveFieldOfView(float fieldOfView, float aspectRatio, float nearPlaneDistance, float farPlaneDistance) noexcept
```

函数 `CreatePerspectiveFieldOfView`：按参数完成对应操作。

- 参数 `fieldOfView`：输入参数 `fieldOfView`。
- 参数 `aspectRatio`：输入参数 `aspectRatio`。
- 参数 `nearPlaneDistance`：输入参数 `nearPlaneDistance`。
- 参数 `farPlaneDistance`：输入参数 `farPlaneDistance`。
- 返回：操作结果。
#### `Matrix4x4::CreateOrthographic`（方法）

```cpp
static Matrix4x4 CreateOrthographic(float width, float height, float nearPlaneDistance, float farPlaneDistance) noexcept
```

函数 `CreateOrthographic`：按参数完成对应操作。

- 参数 `width`：输入参数 `width`。
- 参数 `height`：输入参数 `height`。
- 参数 `nearPlaneDistance`：输入参数 `nearPlaneDistance`。
- 参数 `farPlaneDistance`：输入参数 `farPlaneDistance`。
- 返回：操作结果。
#### `Matrix4x4::CreateBillboard`（方法）

```cpp
static Matrix4x4 CreateBillboard(const Vector3& objectPosition, const Vector3& cameraPosition, const Vector3& cameraUpVector, const Vector3& cameraForwardVector) noexcept
```

公告板：让物体始终正对相机（.NET 的右手系版本）

#### `Matrix4x4::CreateBillboardLeftHanded`（方法）

```cpp
static Matrix4x4 CreateBillboardLeftHanded(const Vector3& objectPosition, const Vector3& cameraPosition, const Vector3& cameraUpVector, const Vector3& cameraForwardVector) noexcept
```

公告板（左手系）：.NET 10 新增的对应版本

#### `Matrix4x4::CreateConstrainedBillboard`（方法）

```cpp
static Matrix4x4 CreateConstrainedBillboard(const Vector3& objectPosition, const Vector3& cameraPosition, const Vector3& rotateAxis, const Vector3& cameraForwardVector, const Vector3& objectForwardVector) noexcept
```

受约束公告板：只绕上方向轴旋转

#### `Matrix4x4::CreateConstrainedBillboardLeftHanded`（方法）

```cpp
static Matrix4x4 CreateConstrainedBillboardLeftHanded(const Vector3& objectPosition, const Vector3& cameraPosition, const Vector3& rotateAxis, const Vector3& cameraForwardVector, const Vector3& objectForwardVector) noexcept
```

受约束公告板（左手系）

#### `Matrix4x4::Multiply`（方法）

```cpp
static Matrix4x4 Multiply(const Matrix4x4& left, const Matrix4x4& right) noexcept
```

计算两个 4×4 矩阵的乘积，等价于先施加 left 再施加 right 的复合变换（行向量约定 v' = v·left·right）。采用三重循环的点积实现；矩阵乘法不满足交换律。

- 参数 `left`：先施加的变换矩阵。
- 参数 `right`：后施加的变换矩阵。
- 返回：复合变换矩阵，元素 r[i][j] = Σk left[i][k]·right[k][j]。
#### `Matrix4x4::operator`（方法）

```cpp
Matrix4x4 operator*(const Matrix4x4& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Matrix4x4::Transpose`（方法）

```cpp
Matrix4x4 Transpose() const noexcept
```

返回矩阵的转置，交换行与列（结果[j][i] = 原[i][j]）。对旋转矩阵，转置等于逆；也用于把行主序布局转换为其他 API 期望的列主序。

- 返回：转置矩阵。
#### `Matrix4x4::Determinant`（方法）

```cpp
float Determinant() const noexcept
```

行列式：带部分主元的高斯消元（O(n³)，n = 4 时开销可忽略）。结果反映体积缩放比例与是否翻向。

- 返回：行列式值；绝对值接近 0 表示矩阵接近奇异（不可逆），负值表示变换翻转手性。
#### `Matrix4x4::Invert`（方法）

```cpp
Matrix4x4 Invert() const noexcept
```

求逆：高斯-约当消元；奇异矩阵返回单位矩阵（与 .NET 的容错行为一致），不抛异常。对可逆矩阵满足 M·M⁻¹=Identity。

- 返回：逆矩阵；当主元绝对值小于 1e-15（视为奇异）时返回 Identity()。
#### `Plane`（类型）

```cpp
struct Plane {
```

类型 `Plane`：职责与用法见下列公开成员。

#### `Plane::Normal`（字段）

```cpp
Vector3 Normal
```

平面的法向量，决定平面朝向；与 D 共同定义方程 Dot(Normal, point) + D = 0。调用方应保证其为单位向量以便距离计算有意义。

#### `Plane::Dot`（方法）

```cpp
float D; ///< 平面方程：Dot(Normal, point) + D
```

函数 `Dot`：按参数完成对应操作。

- 参数 `Normal`：输入参数 `Normal`。
- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `Plane::Plane`（方法）

```cpp
constexpr Plane() noexcept : Normal(Vector3::UnitY()), D(0.0f)
```

构造默认平面：法线为 Y 轴单位向量、D=0，即 y=0 的水平面。

#### `Plane::Plane`（方法）

```cpp
Plane(const Vector3& normal, float d) noexcept : Normal(normal), D(d)
```

用给定的法向量与常数 D 构造平面，满足 Dot(normal, point) + d = 0 的点在平面上。约定 normal 为单位向量，否则距离计算需先归一化。

- 参数 `normal`：平面法向量，理想为单位向量；零向量定义无效平面。
- 参数 `d`：平面方程常数项，等于法线方向上原点到平面的有符号距离的负值。
#### `Plane::CreateFromVertices`（方法）

```cpp
static Plane CreateFromVertices(const Vector3& point1, const Vector3& point2, const Vector3& point3) noexcept
```

由三点构造平面（逆时针顺序决定法线方向）。退化情形：三点共线时叉积为零，归一化得到零法线，平面无效。

#### `Plane::Normalize`（方法）

```cpp
static Plane Normalize(const Plane& plane) noexcept
```

把平面的法向量归一化为单位长度，并按相同比例缩放 D，使平面方程不变但距离计算直接有效。退化情形：法线为零时原样返回，避免除零。

- 参数 `plane`：待归一化的平面，其法线可为任意非零长度。
- 返回：法线为单位长度的等价平面；原法线为零时返回原平面。
#### `Plane::Normalize`（方法）

```cpp
Plane Normalize() const noexcept
```

Normalize 的实例重载，返回法线已归一化的等价平面。

- 返回：法线为单位长度的平面；原法线为零时返回自身。
#### `Plane::DotCoordinate`（方法）

```cpp
float DotCoordinate(const Vector3& point) const noexcept
```

点到平面的有符号距离：Dot(Normal, point) + D。法线为单位向量时结果即真实距离，符号表示点位于法线正向还是负向一侧。

- 参数 `point`：待求距离的点坐标。
- 返回：有符号距离；0 表示点恰在平面上，正值在法线正向一侧，负值在另一侧。
#### `Plane::DotNormal`（方法）

```cpp
float DotNormal(const Vector3& normal) const noexcept
```

计算平面法向量与给定向量的点积，用于判断某方向与平面法线的夹角关系（平行、垂直或同向）。

- 参数 `normal`：参与点积的方向向量，无需为单位向量。
- 返回：点积标量：为 0 表示该方向平行于平面。
#### `Transform`（方法）

```cpp
inline Vector2 Vector2::Transform(const Vector2& position, const Matrix3x2& matrix) noexcept
```

函数 `Transform`：按参数完成对应操作。

- 参数 `position`：输入参数 `position`。
- 参数 `matrix`：输入参数 `matrix`。
- 返回：操作结果。
#### `Transform`（方法）

```cpp
inline Vector3 Vector3::Transform(const Vector3& position, const Matrix4x4& matrix) noexcept
```

函数 `Transform`：按参数完成对应操作。

- 参数 `position`：输入参数 `position`。
- 参数 `matrix`：输入参数 `matrix`。
- 返回：操作结果。
#### `TransformNormal`（方法）

```cpp
inline Vector3 Vector3::TransformNormal(const Vector3& normal, const Matrix4x4& matrix) noexcept
```

函数 `TransformNormal`：按参数完成对应操作。

- 参数 `normal`：输入参数 `normal`。
- 参数 `matrix`：输入参数 `matrix`。
- 返回：操作结果。
#### `Transform`（方法）

```cpp
inline Vector3 Vector3::Transform(const Vector3& position, const Quaternion& rotation) noexcept
```

函数 `Transform`：按参数完成对应操作。

- 参数 `position`：输入参数 `position`。
- 参数 `rotation`：输入参数 `rotation`。
- 返回：操作结果。
#### `Transform`（方法）

```cpp
inline Vector4 Vector4::Transform(const Vector4& vector, const Matrix4x4& matrix) noexcept
```

函数 `Transform`：按参数完成对应操作。

- 参数 `vector`：输入参数 `vector`。
- 参数 `matrix`：输入参数 `matrix`。
- 返回：操作结果。
#### `CreateFromRotationMatrix`（方法）

```cpp
inline Quaternion Quaternion::CreateFromRotationMatrix(const Matrix4x4& matrix) noexcept
```

函数 `CreateFromRotationMatrix`：按参数完成对应操作。

- 参数 `matrix`：输入参数 `matrix`。
- 返回：操作结果。
## ASL/Numerics/ImageKernels.h

#### `CannyKernels`（类型）

```cpp
class CannyKernels final {
```

Canny 边缘收尾内核。

#### `CannyKernels::Strong`（字段）

```cpp
static constexpr UInt8 Strong = 2
```

强边标记。

#### `CannyKernels::Weak`（字段）

```cpp
static constexpr UInt8 Weak = 1
```

弱边标记。

#### `CannyKernels::Background`（字段）

```cpp
static constexpr UInt8 Background
```

背景标记。

#### `CannyKernels::CannyKernels`（方法）

```cpp
CannyKernels()
```

构造 `CannyKernels`：按参数初始化实例。

#### `CannyKernels::DoubleThreshold`（方法）

```cpp
static void DoubleThreshold(const Float32* thinned, SizeType width, SizeType height, Float32 low, Float32 high, UInt8* states) noexcept
```

双阈值分类（0/1/2 三态）。

#### `CannyKernels::Hysteresis`（方法）

```cpp
static void Hysteresis(UInt8* states, SizeType width, SizeType height) noexcept
```

滞后连接：弱边与强边 8 邻域连通则升级。

#### `CannyKernels::ToBinary`（方法）

```cpp
static void ToBinary(const UInt8* states, SizeType width, SizeType height, UInt8* output) noexcept
```

从三态生成最终二值边缘图。

#### `EdgeKernels`（类型）

```cpp
class EdgeKernels final {
```

边缘检测内核。

#### `EdgeKernels::EdgeKernels`（方法）

```cpp
EdgeKernels()
```

构造 `EdgeKernels`：按参数初始化实例。

#### `EdgeKernels::Sobel`（方法）

```cpp
static void Sobel(const Float32* gray, SizeType width, SizeType height, Float32* gx, Float32* gy, Float32* magnitude) noexcept
```

Sobel 梯度与幅值。

#### `EdgeKernels::NonMaxSuppression`（方法）

```cpp
static void NonMaxSuppression(const Float32* gx, const Float32* gy, const Float32* magnitude, SizeType width, SizeType height, Float32* thinned) noexcept
```

非极大值抑制（4 方向量化）。

#### `MorphologyKernels`（类型）

```cpp
class MorphologyKernels final {
```

灰度形态学内核。

#### `MorphologyKernels::MorphologyKernels`（方法）

```cpp
MorphologyKernels()
```

构造 `MorphologyKernels`：按参数初始化实例。

#### `MorphologyKernels::Erode`（方法）

```cpp
static void Erode(const Float32* source, SizeType width, SizeType height, SizeType radius, Float32* destination, Float32* scratch) noexcept
```

腐蚀（邻域最小值）。

#### `MorphologyKernels::Dilate`（方法）

```cpp
static void Dilate(const Float32* source, SizeType width, SizeType height, SizeType radius, Float32* destination, Float32* scratch) noexcept
```

膨胀（邻域最大值）。

#### `MorphologyKernels::Open`（方法）

```cpp
static void Open(const Float32* source, SizeType width, SizeType height, SizeType radius, Float32* destination, Float32* scratch) noexcept
```

开运算（先腐蚀后膨胀）。

#### `MorphologyKernels::Close`（方法）

```cpp
static void Close(const Float32* source, SizeType width, SizeType height, SizeType radius, Float32* destination, Float32* scratch) noexcept
```

闭运算（先膨胀后腐蚀）。

#### `MorphologyKernels::RequiredScratch`（方法）

```cpp
static constexpr SizeType RequiredScratch(SizeType width, SizeType height) noexcept
```

开/闭运算所需的 scratch 元素数。

- 说明：布局：[中间结果 width*height][单趟工作区 width*height]， 开/闭需要中间结果，单趟滤波需要工作区，所以按两倍留。
#### `HistogramKernels`（类型）

```cpp
class HistogramKernels final {
```

直方图内核。

#### `HistogramKernels::HistogramKernels`（方法）

```cpp
HistogramKernels()
```

构造 `HistogramKernels`：按参数初始化实例。

#### `HistogramKernels::BuildHistogram`（方法）

```cpp
static UInt32 BuildHistogram(const Float32* values, SizeType count, Float32 low, Float32 high, UInt32* bins, SizeType binCount) noexcept
```

等宽分桶计数；返回写入总计数。

#### `HistogramKernels::PercentileBin`（方法）

```cpp
static SizeType PercentileBin(const UInt32* bins, SizeType binCount, Float32 percent) noexcept
```

百分位所在的桶下标（累计计数首次达到 p%）。

#### `HistogramKernels::BinCenter`（方法）

```cpp
static Float32 BinCenter(Float32 low, Float32 high, SizeType binCount, SizeType index) noexcept
```

桶中心值。

#### `HistogramKernels::EqualizeMap`（方法）

```cpp
static void EqualizeMap(const UInt32* bins, SizeType binCount, UInt32* mapping) noexcept
```

均衡映射：输入桶 → 输出桶。

#### `NoiseKernels`（类型）

```cpp
class NoiseKernels final {
```

噪声内核。

#### `NoiseKernels::NoiseKernels`（方法）

```cpp
NoiseKernels()
```

构造 `NoiseKernels`：按参数初始化实例。

#### `NoiseKernels::Next`（方法）

```cpp
static UInt32 Next(UInt32 state) noexcept
```

推进一次 xorshift32 状态。

#### `NoiseKernels::Uniform`（方法）

```cpp
static Float32 Uniform(UInt32 state) noexcept
```

[0,1) 均匀分布。

#### `NoiseKernels::White`（方法）

```cpp
static UInt32 White(UInt32 state, Float32* output, SizeType count, Float32 amplitude) noexcept
```

白噪声写入输出，返回最终状态。

#### `NoiseKernels::Pink`（方法）

```cpp
static UInt32 Pink(UInt32 state, Float32* output, SizeType count, Float32 amplitude) noexcept
```

粉噪声（三个一阶低通叠加），返回最终状态。

#### `NoiseKernels::RmsNormalize`（方法）

```cpp
static void RmsNormalize(Float32* data, SizeType count, Float32 targetRms) noexcept
```

按目标 RMS 归一化（全零输入不改）。

#### `NormalizationKernels`（类型）

```cpp
class NormalizationKernels final {
```

归一化内核。

#### `NormalizationKernels::NormalizationKernels`（方法）

```cpp
NormalizationKernels()
```

构造 `NormalizationKernels`：按参数初始化实例。

#### `NormalizationKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2 累加。

#### `NormalizationKernels::MaxOf`（方法）

```cpp
static Float32 MaxOf(const Float32* values, SizeType dims) noexcept
```

最大值。

#### `NormalizationKernels::Mean`（方法）

```cpp
static Float32 Mean(const Float32* values, SizeType dims) noexcept
```

均值。

#### `NormalizationKernels::Variance`（方法）

```cpp
static Float32 Variance(const Float32* values, SizeType dims, Float32 mean) noexcept
```

总体方差（除以 dims）。

#### `NormalizationKernels::Softmax`（方法）

```cpp
static void Softmax(const Float32* values, Float32* output, SizeType dims) noexcept
```

数值稳定 softmax（先减最大值）。

#### `NormalizationKernels::LayerNorm`（方法）

```cpp
static void LayerNorm(const Float32* values, Float32* output, SizeType dims, Float32 epsilon, const Float32* gamma, const Float32* beta) noexcept
```

LayerNorm：gamma/beta 为空时按 1 / 0。

## ASL/Numerics/ImageProcessingFilter.h

#### `IntegralImage`（类型）

```cpp
class IntegralImage final {
```

积分图内核。

#### `IntegralImage::IntegralImage`（方法）

```cpp
IntegralImage()
```

构造 `IntegralImage`：按参数初始化实例。

#### `IntegralImage::TableSize`（方法）

```cpp
static constexpr SizeType TableSize(SizeType width, SizeType height) noexcept
```

表所需的 Float64 个数。

#### `IntegralImage::Build`（方法）

```cpp
static void Build(const Float32* image, SizeType width, SizeType height, Float64* table) noexcept
```

构建和表（table 需 (w+1)*(h+1) 个元素）。

#### `IntegralImage::BuildSquared`（方法）

```cpp
static void BuildSquared(const Float32* image, SizeType width, SizeType height, Float64* table) noexcept
```

构建平方和表。

#### `IntegralImage::BoxSum`（方法）

```cpp
static Float64 BoxSum(const Float64* table, SizeType width, SizeType height, SizeType x0, SizeType y0, SizeType x1, SizeType y1) noexcept
```

半开矩形 [x0,x1) × [y0,y1) 的和。

#### `IntegralImage::BoxMean`（方法）

```cpp
static Float32 BoxMean(const Float64* table, SizeType width, SizeType height, SizeType x0, SizeType y0, SizeType x1, SizeType y1) noexcept
```

矩形均值。

#### `IntegralImage::BoxVariance`（方法）

```cpp
static Float32 BoxVariance(const Float64* sumTable, const Float64* squaredTable, SizeType width, SizeType height, SizeType x0, SizeType y0, SizeType x1, SizeType y1) noexcept
```

矩形方差（E[x²] − E[x]²）。

#### `AdaptiveThreshold`（类型）

```cpp
class AdaptiveThreshold final {
```

自适应阈值内核。

#### `AdaptiveThreshold::AdaptiveThreshold`（方法）

```cpp
AdaptiveThreshold()
```

构造 `AdaptiveThreshold`：按参数初始化实例。

#### `AdaptiveThreshold::Otsu`（方法）

```cpp
static UInt8 Otsu(const UInt8* pixels, SizeType count) noexcept
```

Otsu 全局阈值（UInt8 灰度直方图）。

#### `AdaptiveThreshold::LocalMean`（方法）

```cpp
static bool LocalMean(const Float32* image, SizeType width, SizeType height, SizeType window, Float32 offset, UInt8* binary, Float64* table, SizeType tableFloats) noexcept
```

局部均值阈值（积分图加速，表由调用方提供）。

- 返回：参数非法或表容量不足时返回 false。
#### `BlockConvolution`（类型）

```cpp
class BlockConvolution final {
```

重叠保留卷积。

#### `BlockConvolution::BlockConvolution`（方法）

```cpp
BlockConvolution()
```

构造 `BlockConvolution`：按参数初始化实例。

#### `BlockConvolution::OutputLength`（方法）

```cpp
static constexpr SizeType OutputLength(SizeType signalLength, SizeType kernelLength) noexcept
```

输出长度。

#### `BlockConvolution::RequiredScratch`（方法）

```cpp
static constexpr SizeType RequiredScratch(SizeType blockSize) noexcept
```

所需 scratch 的 float 数（4 个 FFT 长度）。

#### `BlockConvolution::Convolve`（方法）

```cpp
static bool Convolve(const Float32* signal, SizeType signalLength, const Float32* kernel, SizeType kernelLength, SizeType blockSize, Float32* output, SizeType outputCapacity, Float32* scratch, SizeType scratchFloats) noexcept
```

分块卷积。

#### `ImageFilters`（类型）

```cpp
class ImageFilters final {
```

图像滤波内核。

#### `ImageFilters::ImageFilters`（方法）

```cpp
ImageFilters()
```

构造 `ImageFilters`：按参数初始化实例。

#### `ImageFilters::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2 卷积。

#### `ImageFilters::BlurSeparable`（方法）

```cpp
static void BlurSeparable(const Float32* src, Float32* dst, SizeType width, SizeType height, SizeType radius, Float32* scratch) noexcept
```

可分离盒式模糊：水平滑动窗口 + 垂直滑动窗口。

#### `ImageFilters::Convolve3x3`（方法）

```cpp
static void Convolve3x3(const Float32* src, Float32* dst, SizeType width, SizeType height, const Float32* kernel) noexcept
```

标量 3x3 卷积（边界 clamp）。

#### `ImageFilters::Convolve3x3Simd`（方法）

```cpp
static void Convolve3x3Simd(const Float32* src, Float32* dst, SizeType width, SizeType height, const Float32* kernel) noexcept
```

SSE2 3x3 卷积：4 个相邻像素一组，余下走标量。

#### `Stencil`（类型）

```cpp
class Stencil final {
```

三维 7 点模板内核。

#### `Stencil::Stencil`（方法）

```cpp
Stencil()
```

构造 `Stencil`：按参数初始化实例。

#### `Stencil::SimdAvailable`（方法）

```cpp
static bool SimdAvailable() noexcept
```

SSE2 是否可用。

#### `Stencil::Stencil7`（方法）

```cpp
static void Stencil7(const Float32* input, SizeType width, SizeType height, SizeType depth, Float32 center, Float32 neighbor, Float32* output) noexcept
```

朴素实现（全量边界判断）。

#### `Stencil::Stencil7Simd`（方法）

```cpp
static void Stencil7Simd(const Float32* input, SizeType width, SizeType height, SizeType depth, Float32 center, Float32 neighbor, Float32* output) noexcept
```

SSE2 实现（边界行回退标量）。

#### `Stencil::Stencil7Tiled`（方法）

```cpp
static void Stencil7Tiled(const Float32* input, SizeType width, SizeType height, SizeType depth, Float32 center, Float32 neighbor, Float32* output, SizeType tileZ = DefaultTile, SizeType tileY = DefaultTile) noexcept
```

缓存分块标量实现。

#### `Stencil::Stencil7TiledSimd`（方法）

```cpp
static void Stencil7TiledSimd(const Float32* input, SizeType width, SizeType height, SizeType depth, Float32 center, Float32 neighbor, Float32* output, SizeType tileZ = DefaultTile, SizeType tileY = DefaultTile) noexcept
```

缓存分块 + SSE2 实现。

#### `ComponentStats`（类型）

```cpp
struct ComponentStats final {
```

连通域统计。

#### `ComponentStats::Area`（字段）

```cpp
SizeType Area
```

像素数。

#### `ComponentStats::MinX`（字段）

```cpp
UInt32 MinX
```

最小 X。

#### `ComponentStats::MinY`（字段）

```cpp
UInt32 MinY
```

最小 Y。

#### `ComponentStats::MaxX`（字段）

```cpp
UInt32 MaxX
```

最大 X。

#### `ComponentStats::MaxY`（字段）

```cpp
UInt32 MaxY
```

最大 Y。

#### `ConnectedComponents`（类型）

```cpp
class ConnectedComponents final {
```

连通域标记内核。

#### `ConnectedComponents::MaximumPixels`（字段）

```cpp
static constexpr SizeType MaximumPixels = 4096
```

支持的像素数上限。

#### `ConnectedComponents::ConnectedComponents`（方法）

```cpp
ConnectedComponents()
```

构造 `ConnectedComponents`：按参数初始化实例。

#### `ConnectedComponents::Label`（方法）

```cpp
static SizeType Label(const UInt8* mask, SizeType width, SizeType height, UInt32* labels, bool eightConnected) noexcept
```

标记连通域，返回分量数（标签从 1 开始）。

#### `ConnectedComponents::Collect`（方法）

```cpp
static SizeType Collect(const UInt32* labels, SizeType width, SizeType height, ComponentStats* stats, SizeType capacity) noexcept
```

收集每个分量的面积与包围盒。

## ASL/Numerics/IntervalEnclosure.h

#### `Enclosure`（类型）

```cpp
class Enclosure final {
```

一个闭区间 [Lower, Upper]，保证包含对应的精确实数结果。

- 类型参数 `T`：底层浮点类型。
- 说明：空区间用 Lower > Upper 表示（例如除以含零区间时产生），此时 IsEmpty() 为真， 任何参与空区间的运算结果也是空。这条约定让「无定义」沿表达式传播， 而不是退化成某个看起来合法的数。
#### `Enclosure::ValueType`（别名）

```cpp
using ValueType = T
```

底层标量类型。

#### `Enclosure::TranscendentalUlps`（字段）

```cpp
static constexpr Int32 TranscendentalUlps = 2
```

超越函数外扩的 ulp 数。这是本模块唯一的外来假设： C 标准库不保证 exp/log/sin/cos 正确舍入，这里按「相对误差 ≤ 该值」处理。 默认 2；目标平台 libm 更差时调大。

#### `Enclosure::Enclosure`（方法）

```cpp
Enclosure()
```

构造退化为单点的区间 [0, 0]。

#### `Enclosure::Enclosure`（方法）

```cpp
explicit Enclosure(T value) : Lower(value) , Upper(value)
```

构造单点区间 [value, value]。

- 参数 `value`：取值；NaN 会产生空区间。
#### `Enclosure::Enclosure`（方法）

```cpp
Enclosure(T lower, T upper) : Lower(lower) , Upper(upper)
```

构造区间 [lower, upper]。

- 参数 `lower`：下界。
- 参数 `upper`：上界；小于下界时得到空区间。
#### `Enclosure::Entire`（方法）

```cpp
static Enclosure Entire()
```

全实数轴 (-∞, +∞)。

- 返回：无界区间。
#### `Enclosure::Empty`（方法）

```cpp
static Enclosure Empty()
```

空区间（Lower > Upper）。

- 返回：空区间。
#### `Enclosure::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空区间。

- 返回：Lower 大于 Upper（含 NaN 情形）时返回 true。
#### `Enclosure::IsPoint`（方法）

```cpp
bool IsPoint() const noexcept
```

是否为单点区间。

- 返回：上下界相等时返回 true。
#### `Enclosure::IsUnbounded`（方法）

```cpp
bool IsUnbounded() const noexcept
```

是否为无界区间。

- 返回：区间真实且任一端为无穷时返回 true；空区间返回 false。
- 说明：空区间用 Lower=+∞、Upper=−∞ 编码，两端都是无穷，但它表达的是「无定义」而不是 「覆盖整个实轴」。若这里返回 true，调用方把 Infinite/Entire 与 Empty 混为一谈， 就会把「除零导致无解」当成「结果很大」继续算下去。因此必须先排除空区间。
#### `Enclosure::Width`（方法）

```cpp
T Width() const noexcept
```

区间宽度（上界 − 下界）。

- 返回：宽度；空区间返回 0，无界返回 +∞。
#### `Enclosure::Midpoint`（方法）

```cpp
T Midpoint() const noexcept
```

区间中点。

- 返回：中点；非有限区间返回 0。
- 说明：用 Lower + (Upper − Lower)/2 而不是 (Lower+Upper)/2：后者在两端同号且 接近极值时会溢出成 ±∞。
#### `Enclosure::RelativeWidth`（方法）

```cpp
T RelativeWidth() const noexcept
```

区间的相对宽度（宽度 / 量级）。

- 返回：相对宽度；区间含 0 或无界时返回 +∞。
#### `Enclosure::Contains`（方法）

```cpp
bool Contains(T value) const noexcept
```

是否包含某个值。

- 参数 `value`：待检查的值。
- 返回：Lower ≤ value ≤ Upper 时返回 true；空区间恒为 false。
#### `Enclosure::Contains`（方法）

```cpp
bool Contains(const Enclosure& other) const noexcept
```

是否包含另一个区间。

- 参数 `other`：待检查的区间。
- 返回：other 完全落在本区间内时返回 true。
#### `Enclosure::Intersects`（方法）

```cpp
bool Intersects(const Enclosure& other) const noexcept
```

两个区间是否有交。

- 参数 `other`：另一个区间。
- 返回：存在公共点时返回 true。
#### `Enclosure::Intersection`（方法）

```cpp
Enclosure Intersection(const Enclosure& other) const noexcept
```

交集。

- 参数 `other`：另一个区间。
- 返回：交集；无交时为空区间。
#### `Enclosure::Hull`（方法）

```cpp
Enclosure Hull(const Enclosure& other) const noexcept
```

并的凸包（最小包含区间）。

- 参数 `other`：另一个区间。
- 返回：同时包含两者的最小区间；任一为空时返回另一个。
#### `Enclosure::Widen`（方法）

```cpp
Enclosure Widen(Int32 ulps) const noexcept
```

把区间两侧各外扩若干 ulp。

- 参数 `ulps`：外扩的 ulp 数；0 表示不扩。
- 返回：外扩后的区间。
#### `Enclosure::operator`（方法）

```cpp
Enclosure operator+(const Enclosure& other) const noexcept
```

加法。

- 参数 `other`：另一个区间。
- 返回：包含所有 a+b 的区间。
- 说明：四个端点加法各用一次 TwoSum：舍入误差 e 是**精确**算出来的， 只按 e 扩界，因此精确结果（如 2+3）仍是点区间。
#### `Enclosure::operator`（方法）

```cpp
Enclosure operator-(const Enclosure& other) const noexcept
```

减法。

- 参数 `other`：另一个区间。
- 返回：包含所有 a−b 的区间。
#### `Enclosure::operator`（方法）

```cpp
Enclosure operator*(const Enclosure& other) const noexcept
```

乘法。

- 参数 `other`：另一个区间。
- 返回：包含所有 a·b 的区间。
- 说明：取四个端点积的最小/最大值（对实数域是精确外包络）， 每个积用 fma 残差修正。0·∞ 产生 NaN 时退回全轴。
#### `Enclosure::operator`（方法）

```cpp
Enclosure operator/(const Enclosure& other) const noexcept
```

除法。

- 参数 `other`：除数区间。
- 返回：包含所有 a/b 的区间；除数含 0 时返回空区间。
- 说明：除法没有误差无损变换。这里对每个端点商取残差 r = fma(-s, b, a)： 真值 = s + r/b。r ≠ 0 时把该端外扩 1 ulp；r = 0 时商是精确的，不扩。
#### `Enclosure::operator`（方法）

```cpp
Enclosure operator-() const noexcept
```

取负（精确，不需扩界）。

- 返回：[−Upper, −Lower]。
#### `Enclosure::Sqrt`（方法）

```cpp
Enclosure Sqrt() const noexcept
```

平方根。

- 返回：包含所有 √x 的区间；区间含负数时把定义域截到 0。
- 说明：sqrt 在 IEEE-754 下正确舍入（误差 < 0.5 ulp）。这里只在结果不是精确平方数时 扩 1 ulp，因此 sqrt([4,4]) 仍是点区间 [2,2]。
#### `Enclosure::Exp`（方法）

```cpp
Enclosure Exp() const noexcept
```

指数函数。

- 返回：包含所有 e^x 的区间。
#### `Enclosure::Log`（方法）

```cpp
Enclosure Log() const noexcept
```

自然对数。

- 返回：包含所有 ln x 的区间；区间含非正数时按最小正数截断。
#### `Enclosure::Sin`（方法）

```cpp
Enclosure Sin() const noexcept
```

正弦。

- 返回：包含所有 sin x 的区间。
- 说明：宽度 ≥ 2π 直接返回 [−1,1]；否则取端点值并检查区间内是否含 (2k+1)π/2 型极值点，含则把对应一侧扩到 ±1。极值点检测用一次 floor， 不会漏掉跨周期的情况（宽度已先被 2π 上界拦住）。
#### `Enclosure::Cos`（方法）

```cpp
Enclosure Cos() const noexcept
```

余弦。

- 返回：包含所有 cos x 的区间。
- 说明：极值点在 kπ；其余逻辑与 Sin 相同，包括「绝不用浮点做循环变量」这条。
#### `Enclosure::Abs`（方法）

```cpp
Enclosure Abs() const noexcept
```

绝对值的区间（精确，不需扩界）。

- 返回：包含所有 |x| 的区间。
## ASL/Numerics/LinearAlgebraKernels.h

#### `MatrixKernels`（类型）

```cpp
class MatrixKernels final {
```

稠密矩阵乘法内核。

#### `MatrixKernels::MatrixKernels`（方法）

```cpp
MatrixKernels()
```

构造 `MatrixKernels`：按参数初始化实例。

#### `MatrixKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2 内核。

#### `MatrixKernels::NaiveMultiply`（方法）

```cpp
static void NaiveMultiply(const Float32* a, const Float32* b, Float32* output, SizeType m, SizeType n, SizeType k) noexcept
```

朴素 i-k-j 矩阵乘法。

#### `MatrixKernels::BlockedMultiply`（方法）

```cpp
static void BlockedMultiply(const Float32* a, const Float32* b, Float32* output, SizeType m, SizeType n, SizeType k) noexcept
```

缓存分块矩阵乘法（32×32×128 块）。

#### `MatrixKernels::SimdMultiply`（方法）

```cpp
static void SimdMultiply(const Float32* a, const Float32* b, Float32* output, SizeType m, SizeType n, SizeType k) noexcept
```

AVX2/SSE2 外积矩阵乘法（F32）。

#### `MatrixKernels::SimdMultiplyF64`（方法）

```cpp
static void SimdMultiplyF64(const Float64* a, const Float64* b, Float64* output, SizeType m, SizeType n, SizeType k) noexcept
```

AVX2/SSE2 外积矩阵乘法（F64）。

#### `MatrixKernels::Transpose`（方法）

```cpp
static void Transpose(const Float32* input, SizeType rows, SizeType cols, Float32* output) noexcept
```

矩阵转置。

#### `MatrixMultiplyKernels`（类型）

```cpp
class MatrixMultiplyKernels final {
```

稠密矩阵乘内核。

#### `MatrixMultiplyKernels::MatrixMultiplyKernels`（方法）

```cpp
MatrixMultiplyKernels()
```

构造 `MatrixMultiplyKernels`：按参数初始化实例。

#### `MatrixMultiplyKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2 axpy。

#### `MatrixMultiplyKernels::MultiplyNaive`（方法）

```cpp
static void MultiplyNaive(const Float32* a, const Float32* b, Float32* c, SizeType m, SizeType k, SizeType n) noexcept
```

朴素三循环。

#### `MatrixMultiplyKernels::MultiplyAxpy`（方法）

```cpp
static void MultiplyAxpy(const Float32* a, const Float32* b, Float32* c, SizeType m, SizeType k, SizeType n) noexcept
```

AVX2/SSE2 axpy 形式：一行 C += 标量 × 一行 B。

#### `MatrixMultiplyKernels::MultiplyTiled`（方法）

```cpp
static void MultiplyTiled(const Float32* a, const Float32* b, Float32* c, SizeType m, SizeType k, SizeType n, SizeType tile = 32) noexcept
```

分块形式：按 tile 划分 i/j，提高 B 行复用。

#### `TransposeKernels`（类型）

```cpp
class TransposeKernels final {
```

矩阵转置内核。

#### `TransposeKernels::TransposeKernels`（方法）

```cpp
TransposeKernels()
```

构造 `TransposeKernels`：按参数初始化实例。

#### `TransposeKernels::SimdAvailable`（方法）

```cpp
static bool SimdAvailable() noexcept
```

SSE2 是否可用。

#### `TransposeKernels::Scalar`（方法）

```cpp
static void Scalar(const Float32* input, SizeType rows, SizeType cols, Float32* output) noexcept
```

朴素转置。

#### `TransposeKernels::Blocked`（方法）

```cpp
static void Blocked(const Float32* input, SizeType rows, SizeType cols, Float32* output, SizeType block = 32) noexcept
```

缓存分块转置。

#### `TransposeKernels::Simd`（方法）

```cpp
static void Simd(const Float32* input, SizeType rows, SizeType cols, Float32* output) noexcept
```

SSE2 4×4 转置（边缘标量）。

#### `TransposeKernels::BlockedSimd`（方法）

```cpp
static void BlockedSimd(const Float32* input, SizeType rows, SizeType cols, Float32* output, SizeType block = 32) noexcept
```

分块 + SSE2 转置。

#### `VectorDistanceKernels`（类型）

```cpp
class VectorDistanceKernels final {
```

向量距离内核。

#### `VectorDistanceKernels::VectorDistanceKernels`（方法）

```cpp
VectorDistanceKernels()
```

构造 `VectorDistanceKernels`：按参数初始化实例。

#### `VectorDistanceKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2。

#### `VectorDistanceKernels::Dot`（方法）

```cpp
static Float32 Dot(const Float32* a, const Float32* b, SizeType dims) noexcept
```

点积。

#### `VectorDistanceKernels::SquaredL2`（方法）

```cpp
static Float32 SquaredL2(const Float32* a, const Float32* b, SizeType dims) noexcept
```

平方欧氏距离。

#### `VectorDistanceKernels::L1`（方法）

```cpp
static Float32 L1(const Float32* a, const Float32* b, SizeType dims) noexcept
```

曼哈顿距离。

#### `VectorDistanceKernels::CosineSimilarity`（方法）

```cpp
static Float32 CosineSimilarity(const Float32* a, const Float32* b, SizeType dims) noexcept
```

余弦相似度（任一向量范数为 0 时返回 0）。

#### `VectorDistanceKernels::NearestNeighbor`（方法）

```cpp
static SizeType NearestNeighbor(const Float32* query, const Float32* dataset, SizeType rows, SizeType dims) noexcept
```

在 rows×dims 数据集中找平方 L2 最小的行（并列取靠前）。

#### `SparseKernels`（类型）

```cpp
class SparseKernels final {
```

CSR 稀疏矩阵内核。

#### `SparseKernels::SparseKernels`（方法）

```cpp
SparseKernels()
```

构造 `SparseKernels`：按参数初始化实例。

#### `SparseKernels::TransposeCsr`（方法）

```cpp
static bool TransposeCsr(const Float64* values, const UInt32* colIndices, const UInt64* rowPtr, SizeType rows, SizeType cols, std::vector<Float64>& transposedValues, std::vector<UInt32>& transposedColumns, std::vector<UInt64>& transposedRowPtr)
```

构造 A^T 的 CSR（值、列号、行偏移）。

- 参数 `values`：A 的非零元。
- 参数 `colIndices`：A 的列号。
- 参数 `rowPtr`：A 的行偏移（rows + 1 项）。
- 参数 `rows`：A 的行数。
- 参数 `cols`：A 的列数（转置后的行数）。
- 参数 `transposedValues`：输出 A^T 的值。
- 参数 `transposedColumns`：输出 A^T 的列号。
- 参数 `transposedRowPtr`：输出 A^T 的行偏移（cols + 1 项）。
- 返回：结构合法返回 true；失败时输出被清空。
- 说明：计数排序实现：O(rows + cols + nnz)，同一列内按原行号升序，结果确定。
#### `SparseKernels::NonZeros`（方法）

```cpp
static bool NonZeros(const UInt64* rowPtr, SizeType rows, UInt64& nnz) noexcept
```

非零元个数（rowPtr[rows]）。

#### `SparseKernels::SpMV`（方法）

```cpp
static bool SpMV(const Float64* values, const UInt32* colIndices, const UInt64* rowPtr, SizeType rows, SizeType cols, const Float64* x, Float64* y) noexcept
```

y = A x。

- 参数 `values`：非零元值。
- 参数 `colIndices`：列号。
- 参数 `rowPtr`：行偏移（rows + 1 项）。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `x`：输入向量（cols 项）。
- 参数 `y`：输出向量（rows 项）。
- 返回：成功返回 true；结构非法返回 false。
#### `SparseKernels::SpMVTranspose`（方法）

```cpp
static bool SpMVTranspose(const Float64* values, const UInt32* colIndices, const UInt64* rowPtr, SizeType rows, SizeType cols, const Float64* x, Float64* y) noexcept
```

y = A^T x。

- 参数 `values`：非零元值。
- 参数 `colIndices`：列号。
- 参数 `rowPtr`：行偏移（rows + 1 项）。
- 参数 `rows`：A 的行数。
- 参数 `cols`：A 的列数（输出长度）。
- 参数 `x`：输入向量（rows 项）。
- 参数 `y`：输出向量（cols 项）。
- 返回：成功返回 true。
#### `SparseKernels::SpMM`（方法）

```cpp
static bool SpMM(const Float64* values, const UInt32* colIndices, const UInt64* rowPtr, SizeType rows, SizeType cols, const Float64* dense, SizeType denseColumns, Float64* output) noexcept
```

C = A × B（B 稠密、行优先）。

- 参数 `values`：A 的非零元值。
- 参数 `colIndices`：A 的列号。
- 参数 `rowPtr`：A 的行偏移。
- 参数 `rows`：A 的行数。
- 参数 `cols`：A 的列数（等于 B 的行数）。
- 参数 `dense`：B，行优先，cols × denseColumns。
- 参数 `denseColumns`：B 的列数。
- 参数 `output`：C，行优先，rows × denseColumns。
- 返回：成功返回 true。
#### `BitPackKernels`（类型）

```cpp
class BitPackKernels final {
```

位压缩内核。

#### `BitPackKernels::BitPackKernels`（方法）

```cpp
BitPackKernels()
```

构造 `BitPackKernels`：按参数初始化实例。

#### `BitPackKernels::PackedBytes`（方法）

```cpp
static constexpr SizeType PackedBytes(SizeType count, UInt32 bits) noexcept
```

定宽打包所需字节数。

#### `BitPackKernels::Pack`（方法）

```cpp
static void Pack(const UInt32* values, SizeType count, UInt32 bits, unsigned char* output) noexcept
```

打包：先清零输出区，再写入 LSB-first 位流。

#### `BitPackKernels::Unpack`（方法）

```cpp
static void Unpack(const unsigned char* data, SizeType count, UInt32 bits, UInt32* output) noexcept
```

解包：按 LSB-first 还原 count 项。

#### `BitPackKernels::PopCount`（方法）

```cpp
static UInt32 PopCount(const unsigned char* data, SizeType bytes) noexcept
```

统计整个缓冲里 1 的个数。

#### `BitPackKernels::Rank`（方法）

```cpp
static UInt32 Rank(const unsigned char* data, SizeType bytes, SizeType bitIndex) noexcept
```

前 bitIndex 位里 1 的个数。

#### `QuantizeKernels`（类型）

```cpp
class QuantizeKernels final {
```

量化内核。

#### `QuantizeKernels::QuantizeKernels`（方法）

```cpp
QuantizeKernels()
```

构造 `QuantizeKernels`：按参数初始化实例。

#### `QuantizeKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2 批量转换。

#### `QuantizeKernels::ComputeScale`（方法）

```cpp
static Float32 ComputeScale(Float32 minimum, Float32 maximum) noexcept
```

由范围计算 int8 量化步长。

#### `QuantizeKernels::Quantize`（方法）

```cpp
static Int8 Quantize(Float32 value, Float32 scale) noexcept
```

标量量化（round + clamp）。

#### `QuantizeKernels::Dequantize`（方法）

```cpp
static Float32 Dequantize(Int8 value, Float32 scale) noexcept
```

反量化。

#### `QuantizeKernels::QuantizeBatch`（方法）

```cpp
static void QuantizeBatch(const Float32* src, Int8* dst, SizeType count, Float32 scale) noexcept
```

批量量化（SSE2 16 个一组）。

#### `QuantizeKernels::DequantizeBatch`（方法）

```cpp
static void DequantizeBatch(const Int8* src, Float32* dst, SizeType count, Float32 scale) noexcept
```

批量反量化（SSE2 4 个一组）。

#### `InterpolationKernels`（类型）

```cpp
class InterpolationKernels final {
```

插值内核。

#### `InterpolationKernels::InterpolationKernels`（方法）

```cpp
InterpolationKernels()
```

构造 `InterpolationKernels`：按参数初始化实例。

#### `InterpolationKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2。

#### `InterpolationKernels::Lerp`（方法）

```cpp
static constexpr Float32 Lerp(Float32 a, Float32 b, Float32 t) noexcept
```

线性插值（允许外插）。

#### `InterpolationKernels::LerpArray`（方法）

```cpp
static void LerpArray(const Float32* a, const Float32* b, Float32 t, Float32* output, SizeType count) noexcept
```

数组线性插值。

#### `InterpolationKernels::Smoothstep`（方法）

```cpp
static Float32 Smoothstep(Float32 edge0, Float32 edge1, Float32 x) noexcept
```

smoothstep：edge0 == edge1 时退化为阶跃。

#### `InterpolationKernels::Bilinear`（方法）

```cpp
static Float32 Bilinear(const Float32* image, SizeType width, SizeType height, Float32 x, Float32 y) noexcept
```

双线性采样（坐标夹到图像内，边缘 clamp）。

#### `InterpolationKernels::CatmullRom`（方法）

```cpp
static Float32 CatmullRom(Float32 p0, Float32 p1, Float32 p2, Float32 p3, Float32 t) noexcept
```

Catmull-Rom 样条（标准系数形式）。

## ASL/Numerics/MatrixPerfKernels.h

#### `MatrixPerfKernels`（类型）

```cpp
class MatrixPerfKernels final {
```

稠密矩阵分块与向量内核。

#### `MatrixPerfKernels::MatrixPerfKernels`（方法）

```cpp
MatrixPerfKernels()
```

静态类，禁止实例化。

#### `MatrixPerfKernels::MatrixPerfKernelsBlockedMatMul4`（方法）

```cpp
static void MatrixPerfKernelsBlockedMatMul4(const double* a, const double* b, double* out, SizeType n) noexcept
```

4x4 分块矩阵乘加（寄存器累加 + AVX2 4 路，对比朴素三重循环）。

- 参数 `a`：左矩阵（row-major，维度 n×n）。
- 参数 `b`：右矩阵（row-major，维度 n×n）。
- 参数 `out`：结果矩阵（row-major，维度 n×n）。
- 参数 `n`：矩阵阶数（4 的倍数）。
- 返回：无。
#### `MatrixPerfKernels::MatrixPerfKernelsEvaluatePoly`（方法）

```cpp
static double MatrixPerfKernelsEvaluatePoly(double x, const double* c) noexcept
```

7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。

- 参数 `x`：求值点。
- 参数 `c`：8 项系数数组（从常数项起）。
- 返回：多项式值。
#### `MatrixPerfKernels::MatrixPerfKernelsPrefixSum`（方法）

```cpp
static void MatrixPerfKernelsPrefixSum(const double* src, SizeType length, double* dst) noexcept
```

就地前缀和（单次运行累加 O(n)，对比逐位置重算 O(n^2)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `dst`：输出前缀和数组。
- 返回：无。
## ASL/Numerics/NumericalMethods.h

#### `Polynomial`（类型）

```cpp
class Polynomial final {
```

多项式内核。

#### `Polynomial::Polynomial`（方法）

```cpp
Polynomial()
```

构造 `Polynomial`：按参数初始化实例。

#### `Polynomial::EvaluateHorner`（方法）

```cpp
static Float64 EvaluateHorner(const Float64* coefficients, SizeType count, Float64 x) noexcept
```

Horner 求值（低次到高次系数）。

#### `Polynomial::EvaluateEstrin`（方法）

```cpp
static Float64 EvaluateEstrin(const Float64* coefficients, SizeType count, Float64 x) noexcept
```

Estrin 求值（两两合并，缩短依赖链）。

#### `Polynomial::Evaluate4Simd`（方法）

```cpp
static void Evaluate4Simd(const Float64* coefficients, SizeType count, const Float64 x[4], Float64 output[4]) noexcept
```

一次对 4 个点求值（SSE2，两对双精度并行）。

#### `Polynomial::SimdAvailable`（方法）

```cpp
static bool SimdAvailable() noexcept
```

是否启用 SSE2 四点求值。

#### `Polynomial::Derivative`（方法）

```cpp
static SizeType Derivative(const Float64* coefficients, SizeType count, Float64* output) noexcept
```

导数（低次到高次），返回输出项数。

#### `Polynomial::Integral`（方法）

```cpp
static SizeType Integral(const Float64* coefficients, SizeType count, Float64* output) noexcept
```

不定积分（常数项为 0），返回输出项数。

#### `Polynomial::EvaluateChebyshev`（方法）

```cpp
static Float64 EvaluateChebyshev(const Float64* coefficients, SizeType count, Float64 x) noexcept
```

Chebyshev 级数求值（Clenshaw）。

#### `RootMethod`（类型）

```cpp
enum class RootMethod : UInt8 {
```

求根方法。

#### `Bisection`（枚举值）

```cpp
Bisection = 0
```

二分法。

#### `Secant`（枚举值）

```cpp
Secant = 1
```

割线法。

#### `Newton`（枚举值）

```cpp
Newton = 2
```

牛顿法。

#### `RootResult`（类型）

```cpp
struct RootResult final {
```

求根结果。

#### `RootResult::Value`（字段）

```cpp
Float64 Value = 0.0
```

根的近似值。

#### `RootResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际迭代次数。

#### `RootFinding`（类型）

```cpp
class RootFinding final {
```

求根内核。

#### `RootFinding::RootFinding`（方法）

```cpp
RootFinding()
```

构造 `RootFinding`：按参数初始化实例。

#### `RootFinding::Bisection`（方法）

```cpp
static bool Bisection(Function&& function, Float64 low, Float64 high, Float64 tolerance, SizeType maximumIterations, RootResult& result) noexcept
```

二分法。

#### `RootFinding::Secant`（方法）

```cpp
static bool Secant(Function&& function, Float64 first, Float64 second, Float64 tolerance, SizeType maximumIterations, RootResult& result) noexcept
```

割线法。

#### `RootFinding::Newton`（方法）

```cpp
static bool Newton(Function&& function, Derivative&& derivative, Float64 initial, Float64 tolerance, SizeType maximumIterations, RootResult& result) noexcept
```

牛顿法。

#### `ScalingMode`（类型）

```cpp
enum class ScalingMode : UInt8 {
```

缩放方式。

#### `Standard`（枚举值）

```cpp
Standard = 0
```

z-score 标准化。

#### `MinMax`（枚举值）

```cpp
MinMax = 1
```

最小-最大归一化。

#### `FeatureScaler`（类型）

```cpp
class FeatureScaler final {
```

特征缩放器（按维统计）。

#### `FeatureScaler::MaximumDims`（字段）

```cpp
static constexpr SizeType MaximumDims = 16
```

最多维度。

#### `FeatureScaler::FeatureScaler`（方法）

```cpp
FeatureScaler()
```

构造 `FeatureScaler`：按参数初始化实例。

#### `FeatureScaler::Fit`（方法）

```cpp
bool Fit(ScalingMode mode, const Float32* data, SizeType rows, SizeType dims) noexcept
```

在数据上拟合统计量。

#### `FeatureScaler::Transform`（方法）

```cpp
void Transform(const Float32* input, SizeType rows, Float32* output) const noexcept
```

变换（行主序）。

#### `FeatureScaler::InverseTransform`（方法）

```cpp
void InverseTransform(const Float32* input, SizeType rows, Float32* output) const noexcept
```

逆变换。

#### `FeatureScaler::Dims`（方法）

```cpp
SizeType Dims() const noexcept
```

维度数。

#### `FeatureScaler::Mode`（方法）

```cpp
ScalingMode Mode() const noexcept
```

缩放方式。

#### `FeatureScaler::Center`（方法）

```cpp
Float64 Center(SizeType index) const noexcept
```

第 index 维中心。

#### `FeatureScaler::Scale`（方法）

```cpp
Float64 Scale(SizeType index) const noexcept
```

第 index 维尺度。

## ASL/Numerics/PrefixScan.h

#### `PrefixScan`（类型）

```cpp
class PrefixScan final {
```

前缀和内核。

#### `PrefixScan::PrefixScan`（方法）

```cpp
PrefixScan()
```

构造 `PrefixScan`：按参数初始化实例。

#### `PrefixScan::SimdAvailable`（方法）

```cpp
static bool SimdAvailable() noexcept
```

SSE2 扫描是否可用。

#### `PrefixScan::InclusiveScan`（方法）

```cpp
static void InclusiveScan(const Float32* input, SizeType count, Float32* output) noexcept
```

inclusive 前缀和（标量）。

#### `PrefixScan::InclusiveScanSimd`（方法）

```cpp
static void InclusiveScanSimd(const Float32* input, SizeType count, Float32* output) noexcept
```

inclusive 前缀和（SSE2，尾部回退标量）。

#### `PrefixScan::ExclusiveScan`（方法）

```cpp
static void ExclusiveScan(const Float32* input, SizeType count, Float32* output) noexcept
```

exclusive 前缀和（标量）。

#### `PrefixScan::ExclusiveScanSimd`（方法）

```cpp
static void ExclusiveScanSimd(const Float32* input, SizeType count, Float32* output) noexcept
```

exclusive 前缀和（SSE2，尾部回退标量）。

#### `PrefixScan::SummedAreaTable`（方法）

```cpp
static bool SummedAreaTable(const Float32* input, SizeType width, SizeType height, Float64* output) noexcept
```

二维积分图（Float64，首行/首列为 0）。

- 返回：参数非法返回 false。
#### `PrefixScan::WindowSum`（方法）

```cpp
static bool WindowSum(const Float64* table, SizeType width, SizeType height, SizeType left, SizeType top, SizeType right, SizeType bottom, Float64& sum) noexcept
```

积分图窗口求和（参数为左闭右闭像素坐标）。

## ASL/Numerics/ReverseAutodiff.h

#### `ReverseAutodiff`（类型）

```cpp
class ReverseAutodiff final {
```

反向自动微分磁带。

#### `ReverseAutodiff::MaximumNodes`（字段）

```cpp
static constexpr SizeType MaximumNodes = 256
```

最大节点数。

#### `ReverseAutodiff::ReverseAutodiff`（方法）

```cpp
ReverseAutodiff()
```

构造 `ReverseAutodiff`：按参数初始化实例。

#### `ReverseAutodiff::CreateVariable`（方法）

```cpp
SizeType CreateVariable(Float64 value) noexcept
```

创建输入变量。

#### `ReverseAutodiff::Add`（方法）

```cpp
SizeType Add(SizeType left, SizeType right) noexcept
```

相加。

#### `ReverseAutodiff::Subtract`（方法）

```cpp
SizeType Subtract(SizeType left, SizeType right) noexcept
```

相减。

#### `ReverseAutodiff::Multiply`（方法）

```cpp
SizeType Multiply(SizeType left, SizeType right) noexcept
```

相乘。

#### `ReverseAutodiff::Divide`（方法）

```cpp
SizeType Divide(SizeType left, SizeType right) noexcept
```

相除。

#### `ReverseAutodiff::Exponential`（方法）

```cpp
SizeType Exponential(SizeType input) noexcept
```

指数。

#### `ReverseAutodiff::Logarithm`（方法）

```cpp
SizeType Logarithm(SizeType input) noexcept
```

自然对数。

#### `ReverseAutodiff::Sine`（方法）

```cpp
SizeType Sine(SizeType input) noexcept
```

正弦。

#### `ReverseAutodiff::Cosine`（方法）

```cpp
SizeType Cosine(SizeType input) noexcept
```

余弦。

#### `ReverseAutodiff::Backward`（方法）

```cpp
bool Backward(SizeType output) noexcept
```

从 output 反向传播。

#### `ReverseAutodiff::Value`（方法）

```cpp
Float64 Value(SizeType index) const noexcept
```

节点前向值。

#### `ReverseAutodiff::Adjoint`（方法）

```cpp
Float64 Adjoint(SizeType index) const noexcept
```

节点伴随值。

#### `ReverseAutodiff::ValidNode`（方法）

```cpp
bool ValidNode(SizeType index) const noexcept
```

是否有效下标。

#### `ReverseAutodiff::Clear`（方法）

```cpp
void Clear() noexcept
```

清空磁带。

#### `ReverseAutodiff::Count`（方法）

```cpp
SizeType Count() const noexcept
```

节点数。

## ASL/Numerics/SignalKernels.h

#### `DctKernels`（类型）

```cpp
class DctKernels final {
```

DCT 内核。

#### `DctKernels::MaximumLength`（字段）

```cpp
static constexpr SizeType MaximumLength = 512
```

支持的最大长度。

#### `DctKernels::DctKernels`（方法）

```cpp
DctKernels()
```

构造 `DctKernels`：按参数初始化实例。

#### `DctKernels::Forward`（方法）

```cpp
static bool Forward(const Float32* input, SizeType count, Float32* output) noexcept
```

DCT-II（正交归一化）。

#### `DctKernels::Inverse`（方法）

```cpp
static bool Inverse(const Float32* input, SizeType count, Float32* output) noexcept
```

DCT-III（Forward 的逆）。

#### `FftKernels`（类型）

```cpp
class FftKernels final {
```

FFT 内核（radix-2，原地）。

#### `FftKernels::FftKernels`（方法）

```cpp
FftKernels()
```

构造 `FftKernels`：按参数初始化实例。

#### `FftKernels::IsPowerOfTwo`（方法）

```cpp
static constexpr bool IsPowerOfTwo(SizeType value) noexcept
```

是否 2 的幂（0 视为否）。

#### `FftKernels::NextPowerOfTwo`（方法）

```cpp
static constexpr SizeType NextPowerOfTwo(SizeType value) noexcept
```

向上取到 2 的幂（已满足则原值返回）。

#### `FftKernels::Forward`（方法）

```cpp
static bool Forward(Float32* real, Float32* imag, SizeType count) noexcept
```

正变换（原地）。

#### `FftKernels::Inverse`（方法）

```cpp
static bool Inverse(Float32* real, Float32* imag, SizeType count) noexcept
```

逆变换（原地，含 1/N 归一化）。

#### `FftKernels::Magnitude`（方法）

```cpp
static bool Magnitude(const Float32* real, const Float32* imag, Float32* output, SizeType count) noexcept
```

幅度谱。

#### `SpectrumKernels`（类型）

```cpp
class SpectrumKernels final {
```

频谱统计内核。

#### `SpectrumKernels::SpectrumKernels`（方法）

```cpp
SpectrumKernels()
```

构造 `SpectrumKernels`：按参数初始化实例。

#### `SpectrumKernels::PowerSpectrum`（方法）

```cpp
static void PowerSpectrum(const Float32* real, const Float32* imag, Float32* power, SizeType bins) noexcept
```

功率谱。

#### `SpectrumKernels::DominantBin`（方法）

```cpp
static SizeType DominantBin(const Float32* power, SizeType bins) noexcept
```

主峰 bin（第一个最大值；全零返回 0）。

#### `SpectrumKernels::BandEnergy`（方法）

```cpp
static Float64 BandEnergy(const Float32* power, SizeType bins, SizeType low, SizeType high) noexcept
```

[low, high) 频带能量（自动夹取）。

#### `SpectrumKernels::SpectralCentroid`（方法）

```cpp
static Float64 SpectralCentroid(const Float32* power, SizeType bins) noexcept
```

谱质心（总功率为 0 时返回 0）。

#### `SpectrumKernels::RolloffBin`（方法）

```cpp
static SizeType RolloffBin(const Float32* power, SizeType bins, Float32 fraction) noexcept
```

滚降 bin：累计功率首次达到 fraction×总功率。

#### `WindowKind`（类型）

```cpp
enum class WindowKind : UInt8 {
```

窗类型。

#### `Rectangular`（枚举值）

```cpp
Rectangular = 0
```

矩形窗（不加窗）。

#### `Hann`（枚举值）

```cpp
Hann = 1
```

Hann 窗。

#### `Hamming`（枚举值）

```cpp
Hamming = 2
```

Hamming 窗。

#### `Blackman`（枚举值）

```cpp
Blackman = 3
```

Blackman 窗。

#### `BlackmanHarris`（枚举值）

```cpp
BlackmanHarris = 4
```

Blackman-Harris 窗。

#### `WindowKernels`（类型）

```cpp
class WindowKernels final {
```

窗函数内核。

#### `WindowKernels::WindowKernels`（方法）

```cpp
WindowKernels()
```

构造 `WindowKernels`：按参数初始化实例。

#### `WindowKernels::Coefficient`（方法）

```cpp
static Float32 Coefficient(WindowKind kind, SizeType index, SizeType count) noexcept
```

第 index 个窗系数（对称窗，分母 count-1）。

#### `WindowKernels::FactorAt`（方法）

```cpp
static Float32 FactorAt(WindowKind kind, Float32 cosine) noexcept
```

由 cos(θ·i) 求窗系数（Blackman 系另需 cos2/cos3，内部推）。

#### `WindowKernels::BuildTable`（方法）

```cpp
static void BuildTable(WindowKind kind, SizeType count, Float32* output) noexcept
```

生成窗系数表（供多帧复用）。

- 说明：流式处理里窗形状与帧长固定，每帧重算递推是重复劳动。先用本函数 生成一次表，之后每帧调 `ApplyTable` 只剩 N 次乘法。 实测 512 点 × 1 万帧（Blackman-Harris）：每帧递推 18.64 ms，表复用 0.45 ms（41.2×）——递推对 Blackman-Harris 每点要额外算 cos2/cos3。 取舍：调用方要持有 count 个 Float32 的表；库本身不缓存，保持无状态。
#### `WindowKernels::ApplyTable`（方法）

```cpp
static void ApplyTable(const Float32* table, Float32* data, SizeType count) noexcept
```

用预生成的窗表原地加窗（每点一次乘法）。

#### `WindowKernels::Apply`（方法）

```cpp
static void Apply(WindowKind kind, Float32* data, SizeType count) noexcept
```

原地加窗（角度递推，每行只算一次三角函数）。

- 说明：逐点调用 Coefficient 要做 1~3 次 cos，1M 样本实测 17 ms。这里用 角度加法公式递推 cos(kθ)/sin(kθ)：每行只算一次 cosθ/sinθ， 之后全是乘加；Blackman-Harris 需要的 cos2x/cos3x 由 c 直接推。
#### `WindowKernels::ApplyRows`（方法）

```cpp
static void ApplyRows(WindowKind kind, Float32* data, SizeType count, SizeType rows) noexcept
```

对 rows 行、每行 count 个样本分别加同一个窗。

#### `WindowKernels::CoherentGain`（方法）

```cpp
static Float32 CoherentGain(WindowKind kind, SizeType count) noexcept
```

相干增益（窗系数均值）。

#### `ResampleKernels`（类型）

```cpp
class ResampleKernels final {
```

重采样内核。

#### `ResampleKernels::ResampleKernels`（方法）

```cpp
ResampleKernels()
```

构造 `ResampleKernels`：按参数初始化实例。

#### `ResampleKernels::Linear`（方法）

```cpp
static void Linear(const Float32* input, SizeType inCount, Float32* output, SizeType outCount) noexcept
```

线性插值重采样。

#### `ResampleKernels::WindowedSinc`（方法）

```cpp
static void WindowedSinc(const Float32* input, SizeType inCount, Float32* output, SizeType outCount, UInt32 taps) noexcept
```

加窗 sinc 重采样（Hann 窗）。

#### `PitchKernels`（类型）

```cpp
class PitchKernels final {
```

音高检测内核。

#### `PitchKernels::PitchKernels`（方法）

```cpp
PitchKernels()
```

构造 `PitchKernels`：按参数初始化实例。

#### `PitchKernels::AutocorrelationPitch`（方法）

```cpp
static Float32 AutocorrelationPitch(const Float32* samples, SizeType count, Float32 sampleRate, Float32 minFrequency, Float32 maxFrequency) noexcept
```

归一化自相关音高（Hz）。

#### `PitchKernels::ZeroCrossingRate`（方法）

```cpp
static Float32 ZeroCrossingRate(const Float32* samples, SizeType count, Float32 sampleRate) noexcept
```

过零率（每秒过零次数）。

#### `SignalStatsKernels`（类型）

```cpp
class SignalStatsKernels final {
```

信号统计内核。

#### `SignalStatsKernels::SignalStatsKernels`（方法）

```cpp
SignalStatsKernels()
```

构造 `SignalStatsKernels`：按参数初始化实例。

#### `SignalStatsKernels::Rms`（方法）

```cpp
static Float32 Rms(const Float32* samples, SizeType count) noexcept
```

均方根。

#### `SignalStatsKernels::Peak`（方法）

```cpp
static Float32 Peak(const Float32* samples, SizeType count) noexcept
```

峰值（绝对值最大）。

#### `SignalStatsKernels::PeakToPeak`（方法）

```cpp
static Float32 PeakToPeak(const Float32* samples, SizeType count) noexcept
```

峰峰值。

#### `SignalStatsKernels::ZeroCrossingRate`（方法）

```cpp
static Float32 ZeroCrossingRate(const Float32* samples, SizeType count) noexcept
```

过零率（每样本）。

#### `SignalStatsKernels::Dbfs`（方法）

```cpp
static Float32 Dbfs(Float32 peak) noexcept
```

dBFS（峰值 0 时返回 -120）。

#### `SignalStatsKernels::Envelope`（方法）

```cpp
static void Envelope(const Float32* samples, SizeType count, Float32* output, SizeType window) noexcept
```

滑动最大绝对值包络。

## ASL/Numerics/SignalTransforms.h

#### `FftConvolution`（类型）

```cpp
class FftConvolution final {
```

FFT 卷积（重叠相加）。

#### `FftConvolution::FftConvolution`（方法）

```cpp
FftConvolution()
```

构造 `FftConvolution`：按参数初始化实例。

#### `FftConvolution::OutputLength`（方法）

```cpp
static constexpr SizeType OutputLength(SizeType signalLength, SizeType kernelLength) noexcept
```

线性卷积输出长度。

#### `FftConvolution::TransformLength`（方法）

```cpp
static constexpr SizeType TransformLength(SizeType kernelLength) noexcept
```

FFT 长度（>= 2 * kernelLength 的 2 的幂）。

#### `FftConvolution::RequiredScratch`（方法）

```cpp
static constexpr SizeType RequiredScratch(SizeType kernelLength) noexcept
```

所需 scratch 的 float 数。

#### `FftConvolution::Convolve`（方法）

```cpp
static bool Convolve(const Float32* signal, SizeType signalLength, const Float32* kernel, SizeType kernelLength, Float32* output, SizeType outputCapacity, Float32* scratch, SizeType scratchFloats) noexcept
```

重叠相加卷积；scratch 由调用方提供。

#### `RealFft`（类型）

```cpp
class RealFft final {
```

实数 FFT 内核。

#### `RealFft::RealFft`（方法）

```cpp
RealFft()
```

构造 `RealFft`：按参数初始化实例。

#### `RealFft::BinCount`（方法）

```cpp
static constexpr SizeType BinCount(SizeType count) noexcept
```

频点数（N/2 + 1）。

#### `RealFft::MaximumLength`（字段）

```cpp
static constexpr SizeType MaximumLength = 1024
```

支持的最大长度。

#### `RealFft::Forward`（方法）

```cpp
static bool Forward(const Float32* input, SizeType count, Float32* outReal, Float32* outImag) noexcept
```

正变换：N 点实信号 → N/2+1 频点。

#### `RealFft::Inverse`（方法）

```cpp
static bool Inverse(const Float32* inReal, const Float32* inImag, SizeType bins, Float32* output, SizeType count) noexcept
```

逆变换：N/2+1 频点 → N 点实信号（需 bins = N/2+1）。

#### `MelFilterBank`（类型）

```cpp
class MelFilterBank final {
```

梅尔滤波器组。

#### `MelFilterBank::MaximumFilters`（字段）

```cpp
static constexpr SizeType MaximumFilters = 64
```

最多滤波器数。

#### `MelFilterBank::MaximumBins`（字段）

```cpp
static constexpr SizeType MaximumBins = 512
```

最多频点数。

#### `MelFilterBank::MelFilterBank`（方法）

```cpp
MelFilterBank()
```

构造 `MelFilterBank`：按参数初始化实例。

#### `MelFilterBank::HzToMel`（方法）

```cpp
static Float32 HzToMel(Float32 hertz) noexcept
```

赫兹 → 梅尔。

#### `MelFilterBank::MelToHz`（方法）

```cpp
static Float32 MelToHz(Float32 mel) noexcept
```

梅尔 → 赫兹。

#### `MelFilterBank::Build`（方法）

```cpp
static bool Build(Float32 sampleRate, SizeType bins, SizeType filterCount, Float32 lowHz, Float32 highHz, Float32* weights) noexcept
```

构建三角滤波器组权重（行主序 filterCount × bins）。

#### `MelFilterBank::Apply`（方法）

```cpp
static void Apply(const Float32* weights, SizeType filterCount, SizeType bins, const Float32* power, Float32* energies) noexcept
```

把功率谱投影成各带能量。

#### `MfccConfig`（类型）

```cpp
struct MfccConfig final {
```

MFCC 配置。

#### `MfccConfig::SampleRate`（字段）

```cpp
Float32 SampleRate = 16000.0f
```

采样率。

#### `MfccConfig::FrameLength`（字段）

```cpp
SizeType FrameLength = 512
```

帧长（2 的幂，最大 1024）。

#### `MfccConfig::HopLength`（字段）

```cpp
SizeType HopLength = 160
```

帧移。

#### `MfccConfig::FilterCount`（字段）

```cpp
SizeType FilterCount = 26
```

梅尔滤波器数。

#### `MfccConfig::CepstralCount`（字段）

```cpp
SizeType CepstralCount = 13
```

倒谱系数个数。

#### `MfccConfig::LowHz`（字段）

```cpp
Float32 LowHz = 0.0f
```

最低频率。

#### `MfccConfig::HighHz`（字段）

```cpp
Float32 HighHz = 8000.0f
```

最高频率。

#### `MfccKernels`（类型）

```cpp
class MfccKernels final {
```

MFCC 内核。

#### `MfccKernels::MfccKernels`（方法）

```cpp
MfccKernels()
```

构造 `MfccKernels`：按参数初始化实例。

#### `MfccKernels::FrameCount`（方法）

```cpp
static SizeType FrameCount(SizeType count, const MfccConfig& config) noexcept
```

可产生的帧数。

#### `MfccKernels::RequiredScratch`（方法）

```cpp
static SizeType RequiredScratch(const MfccConfig& config) noexcept
```

所需 scratch 的 float 数。

#### `MfccKernels::Compute`（方法）

```cpp
static bool Compute(const Float32* samples, SizeType count, const MfccConfig& config, Float32* features, Float32* scratch, SizeType scratchFloats) noexcept
```

计算 MFCC（frames × cepstra，行主序）。

#### `MfccKernels::Deltas`（方法）

```cpp
static void Deltas(const Float32* features, SizeType frames, SizeType dims, UInt32 width, Float32* output) noexcept
```

一阶差分（回归公式），输出与输入同形。

#### `SoaTransforms`（类型）

```cpp
class SoaTransforms final {
```

布局变换内核。

#### `SoaTransforms::SoaTransforms`（方法）

```cpp
SoaTransforms()
```

构造 `SoaTransforms`：按参数初始化实例。

#### `SoaTransforms::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2 转置。

#### `SoaTransforms::AosToSoa3`（方法）

```cpp
static void AosToSoa3(const Float32* aos, Float32* soa, SizeType count) noexcept
```

AoS(xyz) → SoA(xxx... yyy... zzz...)。

#### `SoaTransforms::SoaToAos3`（方法）

```cpp
static void SoaToAos3(const Float32* soa, Float32* aos, SizeType count) noexcept
```

SoA(xyz) → AoS。

#### `SoaTransforms::AosToSoa4`（方法）

```cpp
static void AosToSoa4(const Float32* aos, Float32* soa, SizeType count) noexcept
```

AoS(xyzw) → SoA(xxxx yyyy zzzz wwww)。

#### `SoaTransforms::SoaToAos4`（方法）

```cpp
static void SoaToAos4(const Float32* soa, Float32* aos, SizeType count) noexcept
```

SoA(xyzw) → AoS。

#### `SoaTransforms::Transpose4x4`（方法）

```cpp
static void Transpose4x4(const Float32* src, Float32* dst) noexcept
```

4x4 行主序矩阵转置（SSE2 可用时用 _MM_TRANSPOSE4_PS）。

## ASL/Numerics/SimdLite.h

#### `SimdLiteAddF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline void SimdLiteAddF32Avx2(const Float32* a, const Float32* b, Float32* output, SizeType count) noexcept
```

AVX2 逐元素 float32 加法内核（8 路）。

#### `SimdLiteMulF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline void SimdLiteMulF32Avx2(const Float32* a, const Float32* b, Float32* output, SizeType count) noexcept
```

AVX2 逐元素 float32 乘法内核（8 路）。

#### `SimdLiteScaleF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline void SimdLiteScaleF32Avx2(const Float32* input, Float32 factor, Float32* output, SizeType count) noexcept
```

AVX2 float32 缩放内核（8 路）。

#### `SimdLiteAxpyF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline void SimdLiteAxpyF32Avx2(const Float32* x, Float32 alpha, Float32* y, SizeType count) noexcept
```

AVX2 AXPY：y = y + alpha * x（8 路）。

#### `SimdLiteDotF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline Float32 SimdLiteDotF32Avx2(const Float32* a, const Float32* b, SizeType count) noexcept
```

AVX2 float32 点积内核（8 路）。

#### `SimdLiteSumF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline Float32 SimdLiteSumF32Avx2(const Float32* values, SizeType count) noexcept
```

AVX2 float32 求和内核（8 路）。

#### `SimdLiteMinF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline Float32 SimdLiteMinF32Avx2(const Float32* values, SizeType count, Float32 fallback) noexcept
```

AVX2 float32 最小值内核（8 路）。

#### `SimdLiteMaxF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline Float32 SimdLiteMaxF32Avx2(const Float32* values, SizeType count, Float32 fallback) noexcept
```

AVX2 float32 最大值内核（8 路）。

#### `SimdLiteSqrtF32Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline void SimdLiteSqrtF32Avx2(const Float32* input, Float32* output, SizeType count) noexcept
```

AVX2 float32 逐元素开方内核（8 路）。

#### `SimdLiteAddF64Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline void SimdLiteAddF64Avx2(const Float64* a, const Float64* b, Float64* output, SizeType count) noexcept
```

AVX2 float64 逐元素加法内核（4 路）。

#### `SimdLiteDotF64Avx2`（方法）

```cpp
ASL_AVX2_TARGET inline Float64 SimdLiteDotF64Avx2(const Float64* a, const Float64* b, SizeType count) noexcept
```

AVX2 float64 点积内核（4 路）。

#### `SimdKernels`（类型）

```cpp
class SimdKernels final {
```

轻量 SIMD 内核（SSE2 + 标量回退）。

#### `SimdKernels::SimdKernels`（方法）

```cpp
SimdKernels()
```

构造 `SimdKernels`：按参数初始化实例。

#### `SimdKernels::HasSse2`（方法）

```cpp
static constexpr bool HasSse2() noexcept
```

当前编译单元是否启用 SSE2 内核。

#### `SimdKernels::AddF32`（方法）

```cpp
static void AddF32(const Float32* a, const Float32* b, Float32* output, SizeType count) noexcept
```

逐元素加法：output = a + b。

#### `SimdKernels::MulF32`（方法）

```cpp
static void MulF32(const Float32* a, const Float32* b, Float32* output, SizeType count) noexcept
```

逐元素乘法：output = a * b。

#### `SimdKernels::ScaleF32`（方法）

```cpp
static void ScaleF32(const Float32* input, Float32 factor, Float32* output, SizeType count) noexcept
```

逐元素缩放：output = input * factor。

#### `SimdKernels::AxpyF32`（方法）

```cpp
static void AxpyF32(const Float32* x, Float32 alpha, Float32* y, SizeType count) noexcept
```

AXPY：y = y + alpha * x。

#### `SimdKernels::DotF32`（方法）

```cpp
static Float32 DotF32(const Float32* a, const Float32* b, SizeType count) noexcept
```

float32 点积。

#### `SimdKernels::SumF32`（方法）

```cpp
static Float32 SumF32(const Float32* values, SizeType count) noexcept
```

float32 求和。

#### `SimdKernels::MinF32`（方法）

```cpp
static Float32 MinF32(const Float32* values, SizeType count, Float32 fallback) noexcept
```

float32 最小值；空输入返回 fallback。

#### `SimdKernels::MaxF32`（方法）

```cpp
static Float32 MaxF32(const Float32* values, SizeType count, Float32 fallback) noexcept
```

float32 最大值；空输入返回 fallback。

#### `SimdKernels::SqrtF32`（方法）

```cpp
static void SqrtF32(const Float32* input, Float32* output, SizeType count) noexcept
```

float32 逐元素开方：output = sqrt(input)。

#### `SimdKernels::AddF64`（方法）

```cpp
static void AddF64(const Float64* a, const Float64* b, Float64* output, SizeType count) noexcept
```

逐元素加法：output = a + b（float64）。

#### `SimdKernels::DotF64`（方法）

```cpp
static Float64 DotF64(const Float64* a, const Float64* b, SizeType count) noexcept
```

float64 点积。

## ASL/Numerics/Statistics.h

#### `AppendNumber`（方法）

```cpp
inline void AppendNumber(String& text, double value)
```

把 double 按最短往返形式追加到文本（不依赖 locale）。

- 参数 `text`：目标文本。
- 参数 `value`：待追加的数值。
#### `AscendingLess`（方法）

```cpp
inline bool AscendingLess(double left, double right) noexcept
```

升序比较器：NaN 视为最大，保证严格弱序。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：left 应排在 right 之前时为 true。
#### `SortedCopy`（方法）

```cpp
inline Collections::List<double> SortedCopy(const double* values, SizeType count)
```

返回升序排序后的副本，不修改入参。

- 参数 `values`：输入序列。
- 返回：长度相同的已排序新列表。
#### `SortedCopy`（方法）

```cpp
inline Collections::List<double> SortedCopy(const Collections::List<double>& values)
```

返回升序排序后的副本（List 重载）。

- 参数 `values`：输入序列。
- 返回：长度相同的已排序新列表。
#### `ClampProbability`（方法）

```cpp
inline double ClampProbability(double p) noexcept
```

把 p 钳制到 [0, 1]；NaN 视为 0。

- 参数 `p`：原始分位点。
- 返回：落在闭区间 [0, 1] 内的分位点。
#### `DescriptiveStatistics`（类型）

```cpp
struct DescriptiveStatistics {
```

一组样本的描述统计量（样本方差口径，空输入全部记 0）。

- 说明：适合一次性汇总；需要在线累加或分块合并时请用 `ASL::Mathematics::Statistics::RunningStatistics`。
#### `DescriptiveStatistics::Count`（字段）

```cpp
SizeType Count
```

样本个数。

#### `DescriptiveStatistics::Mean`（字段）

```cpp
double Mean = 0.0
```

算术平均值；Count 为 0 时记 0。

#### `DescriptiveStatistics::Variance`（字段）

```cpp
double Variance = 0.0
```

样本方差（除以 n−1）；Count 小于 2 时记 0。

#### `DescriptiveStatistics::StandardDeviation`（字段）

```cpp
double StandardDeviation = 0.0
```

样本标准差（Variance 的平方根）。

#### `DescriptiveStatistics::Minimum`（字段）

```cpp
double Minimum = 0.0
```

最小值；空输入记 0。

#### `DescriptiveStatistics::Maximum`（字段）

```cpp
double Maximum = 0.0
```

最大值；空输入记 0。

#### `DescriptiveStatistics::Median`（字段）

```cpp
double Median = 0.0
```

中位数；偶数个样本取中间两个的平均值。

#### `DescriptiveStatistics::Skewness`（字段）

```cpp
double Skewness = 0.0
```

总体三阶矩偏度 g1 = m3 / m2^(3/2)；m2 为 0 时记 0。

#### `DescriptiveStatistics::Kurtosis`（字段）

```cpp
double Kurtosis = 0.0
```

超额峰度 g2 = m4 / m2² − 3（正态分布为 0）；m2 为 0 时记 0。

#### `DescriptiveStatistics::Compute`（方法）

```cpp
static DescriptiveStatistics Compute(const double* values, SizeType count)
```

从裸数组计算全部统计量。

- 参数 `values`：样本数组；允许为 nullptr（此时按空输入处理）。
- 参数 `count`：样本个数。
- 返回：填充好的统计量；空输入各字段均为 0。
- 说明：两遍法：先求均值，再累加二阶至四阶中心矩。复杂度 O(n)，排序求中位数 另需 O(n log n) 时间与 O(n) 临时空间。
#### `DescriptiveStatistics::Compute`（方法）

```cpp
static DescriptiveStatistics Compute(const Collections::List<double>& values)
```

从 List 计算全部统计量。

- 参数 `values`：样本列表。
- 返回：填充好的统计量；空列表各字段均为 0。
#### `DescriptiveStatistics::ToText`（方法）

```cpp
String ToText() const
```

输出单行可读文本，便于日志与调试。

- 返回：形如 `Count=5 Mean=3 Variance=2.5 StandardDeviation=1.58114 ...` 的单行文本；浮点用最短往返表示，不依赖 locale。
#### `Quantiles`（类型）

```cpp
class Quantiles final {
```

分位数工具（线性插值，R type 7 / numpy 默认口径）。

#### `Quantiles::FiveNumber`（类型）

```cpp
struct FiveNumber {
```

五数概括：最小值、下四分位、中位数、上四分位、最大值。

#### `Quantiles::FiveNumber::Minimum`（字段）

```cpp
double Minimum = 0.0
```

最小值。

#### `Quantiles::FiveNumber::Q1`（字段）

```cpp
double Q1 = 0.0
```

下四分位（p = 0.25）。

#### `Quantiles::FiveNumber::Median`（字段）

```cpp
double Median = 0.0
```

中位数（p = 0.50）。

#### `Quantiles::FiveNumber::Q3`（字段）

```cpp
double Q3 = 0.0
```

上四分位（p = 0.75）。

#### `Quantiles::FiveNumber::Maximum`（字段）

```cpp
double Maximum = 0.0
```

最大值。

#### `Quantiles::Value`（方法）

```cpp
static double Value(const double* sortedValues, SizeType count, double p)
```

从已升序排序的数组计算单个分位数。

- 参数 `sortedValues`：升序数组；调用者保证有序。
- 参数 `count`：元素个数。
- 参数 `p`：分位点，先钳制到 [0, 1]；NaN 视为 0。
- 返回：插值结果；空输入或 nullptr 返回 0。
- 说明：位置 h = (n−1)·p，取相邻两个次序统计量线性插值。n = 1 时恒返回 唯一元素；p = 0 返回最小值，p = 1 返回最大值。
#### `Quantiles::Values`（方法）

```cpp
static Collections::List<double> Values(const Collections::List<double>& values, const Collections::List<double>& ps)
```

对一组数据计算多个分位数。

- 参数 `values`：原始数据（无需排序）。
- 参数 `ps`：分位点列表；不要求有序，逐项独立计算。
- 返回：与 ps 等长的分位数值列表；values 为空时返回全 0。
- 说明：内部只排序一次（O(n log n)），随后每个分位点为 O(1)。
#### `Quantiles::Summary`（方法）

```cpp
static FiveNumber Summary(const Collections::List<double>& values)
```

计算五数概括。

- 参数 `values`：原始数据（无需排序）。
- 返回：最小值、Q1、中位数、Q3、最大值；空输入各字段为 0。
- 说明：四分位与中位数统一走 `Value` 的线性插值定义，因此偶数 样本不会出现两种不同的"中位数"口径。IQR 可直接用 Q3 − Q1 得到。
#### `Histogram`（类型）

```cpp
class Histogram final {
```

等宽直方图（左闭右开，最后一个箱子的右端闭合）。

- 说明：典型用法：`const Histogram histogram = Histogram::Build(data, n, 20);`。 构建后对象不可变，只提供只读查询与 ASCII 渲染。
#### `Histogram::Histogram`（方法）

```cpp
Histogram()
```

构造空直方图（0 个箱，渲染时只有表头）。

#### `Histogram::Build`（方法）

```cpp
static Histogram Build(const double* values, SizeType count, SizeType bins)
```

按等宽分箱统计频数。

- 参数 `values`：样本数组；nullptr 按空输入处理。
- 参数 `count`：样本个数。
- 参数 `bins`：箱数；小于 1 时按 1 处理。
- 返回：构建好的直方图。
- 说明：箱宽 = (最大值 − 最小值) / bins；最大值归入最后一箱，避免浮点除法 恰好得到 bins 时越界。所有值相同时箱宽记 0，全部计数并入首箱。 空输入的箱宽与下界均为 0。
#### `Histogram::BinCount`（方法）

```cpp
SizeType BinCount() const noexcept
```

箱数。

- 返回：构建时指定的箱数（至少 1）；默认构造的空直方图为 0。
#### `Histogram::BinWidth`（方法）

```cpp
double BinWidth() const noexcept
```

箱宽。

- 返回：等宽分箱的宽度；空输入或全部值相同时为 0。
#### `Histogram::LowerBound`（方法）

```cpp
double LowerBound() const noexcept
```

第一箱的下界。

- 返回：样本最小值；空直方图为 0。
#### `Histogram::Counts`（方法）

```cpp
const Collections::List<UInt64>& Counts() const noexcept
```

各箱频数。

- 返回：长度为 BinCount() 的只读计数列表。
#### `Histogram::ModeBin`（方法）

```cpp
SizeType ModeBin() const noexcept
```

众数箱下标。

- 返回：频数最大的箱下标；并列时取最小下标，空直方图为 0。
#### `Histogram::ToAscii`（方法）

```cpp
String ToAscii(SizeType maxWidth = 40) const
```

渲染为 ASCII 条形图。

- 参数 `maxWidth`：最长条形的字符数；0 表示只显示数字。
- 返回：首行为 `Histogram bins=... width=... lower=...`，其后每箱一行， 形如 `[0, 2) ###### 6`。非空箱至少画一个 `#`，因此小频数 也可见；空箱不画条形。
#### `Correlation`（类型）

```cpp
class Correlation final {
```

相关与协方差工具（样本口径，长度不足或方差为 0 时返回 0）。

#### `Correlation::Covariance`（方法）

```cpp
static double Covariance(const double* x, const double* y, SizeType count)
```

样本协方差（除以 n−1）。

- 参数 `x`：第一组观测。
- 参数 `y`：第二组观测。
- 参数 `count`：两组共同的观测个数。
- 返回：协方差；count 小于 2 或指针为空时返回 0。
- 说明：两遍法：先求各自均值，再累加偏差乘积，避免大均值相消。
#### `Correlation::Pearson`（方法）

```cpp
static double Pearson(const double* x, const double* y, SizeType count)
```

皮尔逊相关系数。

- 参数 `x`：第一组观测。
- 参数 `y`：第二组观测。
- 参数 `count`：两组共同的观测个数。
- 返回：相关系数，落在 [−1, 1]；count 小于 2、指针为空、任一组方差为 0 或结果为 NaN 时返回 0。
- 说明：用协方差与两轴标准差的乘积计算，最后钳制到 [−1, 1] 以抵消舍入。 两组序列的长度由 count 统一指定，调用者须保证两个指针都至少有 count 个可读元素（本接口无法单独检测长度不等）。
#### `Correlation::Spearman`（方法）

```cpp
static double Spearman(const double* x, const double* y, SizeType count)
```

斯皮尔曼秩相关系数（并列取平均秩）。

- 参数 `x`：第一组观测。
- 参数 `y`：第二组观测。
- 参数 `count`：两组共同的观测个数。
- 返回：秩相关系数，落在 [−1, 1]；count 小于 2、指针为空、含非有限值 或秩方差为 0 时返回 0。
- 说明：先分别把 x、y 转成 1 基的平均秩（并列样本共享同一秩），再对秩求 皮尔逊相关。复杂度 O(n log n)，需要 O(n) 临时空间；不修改入参。
#### `LinearModel`（类型）

```cpp
struct LinearModel {
```

一元线性回归结果 y = Slope·x + Intercept。

#### `LinearModel::Slope`（字段）

```cpp
double Slope = 0.0
```

斜率。

#### `LinearModel::Intercept`（字段）

```cpp
double Intercept = 0.0
```

截距。

#### `LinearModel::RSquared`（字段）

```cpp
double RSquared = 0.0
```

决定系数 R²，越接近 1 拟合越好。

#### `LinearModel::Predict`（方法）

```cpp
double Predict(double x) const noexcept
```

在给定 x 处求预测值。

- 参数 `x`：自变量。
- 返回：Slope·x + Intercept。
#### `LinearRegression`（类型）

```cpp
class LinearRegression final {
```

最小二乘线性回归（一元与多元，正规方程求解）。

#### `LinearRegression::MultiModel`（类型）

```cpp
struct MultiModel {
```

多元回归结果：系数按 [b0, b1, ..., bk] 排列，b0 为截距。

#### `LinearRegression::MultiModel::Coefficients`（字段）

```cpp
Collections::List<double> Coefficients
```

回归系数；下标 0 为截距，其后依次对应各特征。

#### `LinearRegression::MultiModel::RSquared`（字段）

```cpp
double RSquared = 0.0
```

决定系数 R²。

#### `LinearRegression::Fit`（方法）

```cpp
static LinearModel Fit(const double* x, const double* y, SizeType count)
```

拟合一元线性回归 y = Slope·x + Intercept。

- 参数 `x`：自变量数组。
- 参数 `y`：因变量数组。
- 参数 `count`：观测个数。
- 返回：拟合结果；count 小于 2、指针为空或 x 的方差为 0 时返回全 0 模型。
- 说明：斜率 = Σ(dx·dy) / Σdx²，截距 = ȳ − slope·x̄；R² 用 1 − SSres/SStot 计算（比 cov²/(varX·varY) 更稳）。SStot 为 0 （y 为常量）时按完全拟合记 R² = 1。
#### `LinearRegression::FitMultiple`（方法）

```cpp
static bool FitMultiple(const Collections::List<Collections::List<double>>& features, const Collections::List<double>& targets, MultiModel& out)
```

拟合多元线性回归 y = b0 + b1·x1 + ... + bk·xk。

- 参数 `features`：特征矩阵，按行排列：每行一条观测，列数相同。
- 参数 `targets`：目标值，元素个数须等于 features 的行数。
- 参数 `out`：成功时写入结果；失败时保持原值不变。
- 返回：矩阵非奇异且参数合法时为 true，否则为 false。
- 说明：内部自动在特征矩阵左侧补一列 1（对应截距），用正规方程 AᵀA·β = Aᵀy 加部分主元高斯消元求解。判定奇异的阈值为主元绝对值 不超过矩阵最大元素的 1e-12 倍。以下情况直接返回 false：行数为 0、 行数与 targets 不等、某行特征数不一致、特征数为 0、观测数少于 参数个数（n 小于 k+1）。复杂度 O(n·k² + k³)。