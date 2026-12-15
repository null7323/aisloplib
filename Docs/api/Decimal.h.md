# ASL API 参考 · Decimal.h

> 本页由 `tools/ApiDocGen.py` 从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 21 |
| 方法 / 函数 | 231 |
| 字段 | 55 |
| 枚举值 | 4 |
| 符号总数 | 311 |
| 已文档化 | 311 |

## 头文件

- `ASL/Decimal.h`

## ASL/Decimal.h

#### `BigUInt`（类型）

```cpp
struct BigUInt {
```

类型 `BigUInt`：职责与用法见下列公开成员。

#### `BigUInt::LimbCount`（字段）

```cpp
static constexpr int LimbCount = 32; // 1024 bit
```

字段 `LimbCount`：保存所属类型的状态。

#### `BigUInt::BitCount`（字段）

```cpp
static constexpr int BitCount = LimbCount * 32
```

总位宽，固定为 1024。

#### `BigUInt::DigitCapacity`（字段）

```cpp
static constexpr int DigitCapacity = 320; // 10^308 < 2^1024
```

字段 `DigitCapacity`：保存所属类型的状态。

#### `BigUInt::limbs`（字段）

```cpp
UInt32 limbs[LimbCount]
```

字段 `limbs`：保存所属类型的状态。

#### `BigUInt::BigUInt`（方法）

```cpp
constexpr BigUInt() noexcept : limbs
```

零初始化构造，所有 limb 置 0。

#### `BigUInt::FromUInt64`（方法）

```cpp
static inline BigUInt FromUInt64(UInt64 value) noexcept
```

由一个 64 位整数构造大整数。

- 参数 `value`：要转换的非负整数，分别填入低两个 limb。
- 返回：对应的 `BigUInt`。
#### `BigUInt::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

判断所有 limb 是否都为 0。

- 返回：数值为零返回 true。
#### `BigUInt::IsOdd`（方法）

```cpp
bool IsOdd() const noexcept
```

判断最低位是否为 1，供银行家舍入判断奇偶。

- 返回：奇数返回 true。
#### `BigUInt::LowUInt64`（方法）

```cpp
UInt64 LowUInt64() const noexcept
```

取低 64 位。

- 返回：由低两个 limb 拼成的 64 位值。
#### `BigUInt::Compare`（方法）

```cpp
static int Compare(const BigUInt& left, const BigUInt& right) noexcept
```

从最高 limb 向低位逐位比较两个大整数。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：left 较小返回 -1，相等返回 0，较大返回 1。
#### `BigUInt::Add`（方法）

```cpp
static inline BigUInt Add(const BigUInt& left, const BigUInt& right) noexcept
```

逐 limb 带进位相加。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：两数之和；超出 1024 位的高位进位被丢弃。
#### `BigUInt::Subtract`（方法）

```cpp
static inline BigUInt Subtract(const BigUInt& left, const BigUInt& right) noexcept
```

要求 left >= right

- 参数 `left`：被减数，须不小于 right。
- 参数 `right`：减数。
- 返回：差值 left - right；调用方须保证结果为非负。
#### `BigUInt::MultiplySmall`（方法）

```cpp
void MultiplySmall(UInt32 factor) noexcept
```

原地乘以一个 32 位因子。

- 参数 `factor`：乘数。
- 说明：结果原地写回；超出 1024 位的进位被丢弃。
#### `BigUInt::AddSmall`（方法）

```cpp
void AddSmall(UInt32 value) noexcept
```

原地加上一个小整数，遇进位继续向高位传播。

- 参数 `value`：加数。
#### `BigUInt::DivideSmall`（方法）

```cpp
UInt32 DivideSmall(UInt32 divisor) noexcept
```

原地除以小整数，返回余数

- 参数 `divisor`：除数，必须非零。
- 返回：除法余数，范围 [0, divisor)。
#### `BigUInt::MultiplyPow10`（方法）

```cpp
void MultiplyPow10(int count) noexcept
```

原地乘以 10 的 count 次方，逐次调用 `MultiplySmall(10)`。

- 参数 `count`：10 的指数，须非负；为 0 时不改变数值。
#### `BigUInt::TryMultiplyPow10`（方法）

```cpp
bool TryMultiplyPow10(int count) noexcept
```

乘 10^count，一旦超出 384 位就返回 false

- 参数 `count`：10 的指数，须非负。
- 返回：乘法成功返回 true；中途位宽接近上限则放弃并返回 false。
#### `BigUInt::BitLength`（方法）

```cpp
int BitLength() const noexcept
```

计算数值的二进制有效位长度。

- 返回：最高置位的下标加 1；零返回 0。
#### `BigUInt::TestBit`（方法）

```cpp
bool TestBit(int index) const noexcept
```

读取指定下标处的一位。

- 参数 `index`：位下标，从 0 起；越界返回 false。
- 返回：该位为 1 返回 true。
#### `BigUInt::SetBit`（方法）

```cpp
void SetBit(int index) noexcept
```

把指定位置为 1。

- 参数 `index`：位下标，从 0 起；越界时忽略。
#### `BigUInt::ClearBit`（方法）

```cpp
void ClearBit(int index) noexcept
```

把指定位置为 0。

- 参数 `index`：位下标，从 0 起；越界时忽略。
#### `BigUInt::ShiftLeft`（方法）

```cpp
BigUInt ShiftLeft(int bits) const noexcept
```

逻辑左移，跨 limb 搬运位。

- 参数 `bits`：移动位数；非正返回原值，不小于位宽返回零。
- 返回：左移后的新数值。
#### `BigUInt::ShiftRight`（方法）

```cpp
BigUInt ShiftRight(int bits) const noexcept
```

逻辑右移，跨 limb 搬运位。

- 参数 `bits`：移动位数；非正返回原值，不小于位宽返回零。
- 返回：右移后的新数值。
#### `BigUInt::Extract`（方法）

```cpp
UInt64 Extract(int position, int count) const noexcept
```

读取 [position, position + count) 共 count 位；count 必须 <= 64

- 参数 `position`：起始位下标。
- 参数 `count`：读取位数，超过 64 时按 64 处理。
- 返回：提取出的位，低位对齐到返回值的第 0 位。
#### `BigUInt::ExtractField`（方法）

```cpp
BigUInt ExtractField(int position, int count) const noexcept
```

读取任意宽度的位域（返回低位对齐的大整数）

- 参数 `position`：起始位下标。
- 参数 `count`：位域宽度。
- 返回：由这 count 位构成的大整数，低位对齐。
#### `BigUInt::Or`（方法）

```cpp
static BigUInt Or(const BigUInt& left, const BigUInt& right) noexcept
```

逐 limb 按位或，用于 BID 编码拼接字段。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：按位或的结果。
#### `BigUInt::Multiply`（方法）

```cpp
static BigUInt Multiply(const BigUInt& left, const BigUInt& right) noexcept
```

384 位截断乘法：调用方保证乘积放得下

- 参数 `left`：左乘数。
- 参数 `right`：右乘数。
- 返回：乘积；超出 1024 位的高位被截断。
#### `BigUInt::DivMod`（方法）

```cpp
static void DivMod(const BigUInt& numerator, const BigUInt& denominator, BigUInt& quotient, BigUInt& remainder)
```

逐位长除法，同时得到商与余数

#### `BigUInt::ToDigits`（方法）

```cpp
int ToDigits(char* output, int capacity) const noexcept
```

转成十进制数字串（高位在前）；零返回单个 '0'

- 参数 `output`：接收数字的目标缓冲，不写入结尾的 null。
- 参数 `capacity`：缓冲容量，写入位数不超过该值。
- 返回：实际写出的数字个数，范围 [1, capacity]。
#### `BigUInt::FromDigits`（方法）

```cpp
static BigUInt FromDigits(const char* digits, int count) noexcept
```

由十进制数字串构造大整数。

- 参数 `digits`：数字字符数组，每元素应在 '0'..'9'。
- 参数 `count`：要读取的字符数。
- 返回：对应数值；出错行为由调用方保证输入合法。
#### `DigitCount`（方法）

```cpp
inline int DigitCount(const BigUInt& value) noexcept
```

计算大整数的十进制位数。

- 参数 `value`：待测量的大整数。
- 返回：十进制数字个数；零为 1。
#### `Pow10`（方法）

```cpp
inline BigUInt Pow10(int exponent) noexcept
```

计算 10 的 exponent 次方。

- 参数 `exponent`：非负指数。
- 返回：值为 10^exponent 的大整数。
#### `DropRightDigits`（方法）

```cpp
inline void DropRightDigits(char* digits, int& count, int& exponent, int drop, bool& tail, bool negative, MidpointRounding mode) noexcept
```

从右端丢弃 drop 位十进制数字（等价于除以 10^drop 后舍入到整数）， 就地更新 digits / count / exponent。tail 表示数字串之后还有非零尾数。

#### `RoundedNumber`（类型）

```cpp
struct RoundedNumber {
```

类型 `RoundedNumber`：职责与用法见下列公开成员。

#### `RoundedNumber::negative`（字段）

```cpp
bool negative = false
```

结果是否为负。

#### `RoundedNumber::overflow`（字段）

```cpp
bool overflow = false
```

是否因超出可表示范围而上溢。

#### `RoundedNumber::coefficient`（字段）

```cpp
BigUInt coefficient
```

舍入后的尾数。

#### `RoundedNumber::exponent`（字段）

```cpp
int exponent
```

舍入后的十进制指数。

#### `RoundExact`（方法）

```cpp
inline RoundedNumber RoundExact( bool negative, BigUInt coefficient, int exponent, bool tail, int preferredExponent, int precision, int etiny, int maxQuantum, MidpointRounding mode = MidpointRounding::ToEven) noexcept
```

把精确值 (-1)^negative * coefficient * 10^exponent 舍入成 P 位有效数字、量子指数落在 [etiny, maxQuantum] 的规范形式。

#### `NumberKind`（类型）

```cpp
enum class NumberKind : UInt8 {
```

类型 `NumberKind`：职责与用法见下列公开成员。

#### `Invalid`（枚举值）

```cpp
Invalid
```

枚举值 `Invalid`。

#### `Finite`（枚举值）

```cpp
Finite
```

枚举值 `Finite`。

#### `NaN`（枚举值）

```cpp
NaN
```

枚举值 `NaN`。

#### `Infinity`（枚举值）

```cpp
Infinity
```

枚举值 `Infinity`。

#### `ParsedNumber`（类型）

```cpp
struct ParsedNumber {
```

类型 `ParsedNumber`：职责与用法见下列公开成员。

#### `ParsedNumber::kind`（字段）

```cpp
NumberKind kind = NumberKind::Invalid
```

解析结果的类别（非法/有限/NaN/无穷）。

#### `ParsedNumber::negative`（字段）

```cpp
bool negative = false
```

符号是否为负。

#### `ParsedNumber::coefficient`（字段）

```cpp
BigUInt coefficient
```

解析出的尾数（不含符号与指数）。

#### `ParsedNumber::exponent`（字段）

```cpp
int exponent
```

十进制指数。

#### `ParsedNumber::tail`（字段）

```cpp
bool tail = false; // 超长有效数字被截断，且被截掉的部分非零
```

字段 `tail`：保存所属类型的状态。

#### `IsAsciiDigit`（方法）

```cpp
inline bool IsAsciiDigit(char value) noexcept
```

判断字符是否为 ASCII 数字。

- 参数 `value`：待判断字符。
- 返回：在 '0'..'9' 返回 true。
#### `IsAsciiSpace`（方法）

```cpp
inline bool IsAsciiSpace(char value) noexcept
```

判断是否为 ASCII 空白（空格、制表、换行、回车）。

- 参数 `value`：待判断字符。
- 返回：是空白返回 true。
#### `ToUpperAscii`（方法）

```cpp
inline char ToUpperAscii(char value) noexcept
```

把 ASCII 小写字母转成大写，其余字符不变。

- 参数 `value`：待转换字符。
- 返回：大写形式或非字母原值。
#### `SkipSpaces`（方法）

```cpp
inline const char* SkipSpaces(const char* text) noexcept
```

跳过字符串开头的空白。

- 参数 `text`：以 null 结尾的字符串，可为 null。
- 返回：指向第一个非空白字符的指针；输入为 null 时返回 null。
#### `MatchWord`（方法）

```cpp
inline bool MatchWord(const char*& text, const char* word) noexcept
```

忽略大小写匹配一个单词，成功时前移 text 指针。

- 参数 `text`：当前扫描位置，匹配成功后被推进到单词之后。
- 参数 `word`：要匹配的 ASCII 单词（大写）。
- 返回：匹配成功返回 true。
#### `ParseNumber`（方法）

```cpp
inline ParsedNumber ParseNumber(const char* text) noexcept
```

把十进制字符串解析为尾数与指数，支持符号、小数、指数及 NaN/Infinity。

- 参数 `text`：以 null 结尾的输入，可为 null。
- 返回：解析结果；格式非法时 `kind` 为 `Invalid`。
#### `DecimalMaxMagnitude`（方法）

```cpp
inline const BigUInt& DecimalMaxMagnitude() noexcept
```

返回 96 位无符号尾数的最大值 2^96 - 1。

- 返回：全 3 个 limb 均为 0xFFFFFFFF 的大整数常量引用。
#### `DecimalReduce`（方法）

```cpp
inline bool DecimalReduce(BigUInt& magnitude, int& scale, bool& tail) noexcept
```

把任意精度的尾数按银行家舍入压回 96 位、scale 不超过 28 的规范形式。

- 参数 `magnitude`：输入为精确尾数，输出为规整后的 96 位尾数。
- 参数 `scale`：输入为 10 的负指数，输出为规整后 0..28 的 scale。
- 参数 `tail`：输入表示数字串之后还有非零尾数，输出被清零。
- 返回：能表示则返回 true；数值过大或过小无法容纳返回 false。
#### `FormatShortest`（方法）

```cpp
inline void FormatShortest(Float64 value, char* buffer, SizeType capacity) noexcept
```

最短往返十进制字面量：0.1 -> "0.1"，而不是 "0.10000000000000001"。 与 .NET 的 double -> decimal 转换语义一致（先取能往返的最短表示）。

- 参数 `value`：要格式化的双精度值。
- 参数 `buffer`：接收结果字符串的目标缓冲。
- 参数 `capacity`：缓冲容量。
#### `FormatShortest`（方法）

```cpp
inline void FormatShortest(Float32 value, char* buffer, SizeType capacity) noexcept
```

单精度版最短往返格式化，最多尝试 9 位有效数字。

- 参数 `value`：要格式化的单精度值。
- 参数 `buffer`：接收结果字符串的目标缓冲。
- 参数 `capacity`：缓冲容量。
#### `DecimalDividePow10`（方法）

```cpp
inline void DecimalDividePow10(BigUInt& magnitude, int count, bool negative, MidpointRounding mode, bool& tail) noexcept
```

除以 10^count 并按 mode 舍入（用于 Decimal::Round / Floor / Ceiling）

#### `Decimal`（类型）

```cpp
class Decimal final {
```

类型 `Decimal`：职责与用法见下列公开成员。

#### `Decimal::Decimal`（方法）

```cpp
constexpr Decimal() noexcept
```

构造值为 0、scale 为 0 的 Decimal。

#### `Decimal::Decimal`（方法）

```cpp
Decimal(T value) noexcept
```

由任意整型构造 Decimal，scale 为 0。

- 参数 `value`：整型值，符号被保留；超出 96 位的高位被截断。
#### `Decimal::Decimal`（方法）

```cpp
explicit Decimal(Float64 value)
```

由双精度构造，取能往返的最短十进制表示。

- 参数 `value`：有限浮点数；NaN 或无穷抛 `OverflowException`。
#### `Decimal::Decimal`（方法）

```cpp
explicit Decimal(Float32 value)
```

由单精度构造，语义同双精度重载。

- 参数 `value`：有限浮点数；NaN 或无穷抛 `OverflowException`。
#### `Decimal::FromParts`（方法）

```cpp
static Decimal FromParts(Int32 low, Int32 middle, Int32 high, bool isNegative, Byte scale)
```

与 .NET 的 new decimal(int lo, int mid, int hi, bool isNegative, byte scale) 对齐

#### `Decimal::FromBits`（方法）

```cpp
static Decimal FromBits(const Int32* bits)
```

由 .NET 兼容的四段 32 位位串还原 Decimal。

- 参数 `bits`：指向 4 个 Int32 的数组：三段尾数加标志字（高 16 位 scale，最高位符号）。
- 返回：还原的 Decimal；bits 为 null 抛异常。
#### `Decimal::GetBits`（方法）

```cpp
void GetBits(Int32* destination) const noexcept
```

把 Decimal 拆成 .NET 兼容的四段 32 位位串。

- 参数 `destination`：接收 4 个 Int32 的数组；为 null 时静默返回。
#### `Decimal::Scale`（方法）

```cpp
Byte Scale() const noexcept
```

获取小数位数（缩放因子）。

- 返回：0..28 的 scale。
#### `Decimal::IsNegative`（方法）

```cpp
bool IsNegative() const noexcept
```

判断符号是否为负；零永远返回 false。

- 返回：负数为 true。
#### `Decimal::IsZero`（方法）

```cpp
bool IsZero() const noexcept
```

判断三段尾数是否全为零。

- 返回：值为零返回 true。
#### `Decimal::Sign`（方法）

```cpp
Int32 Sign() const noexcept
```

获取数值符号。

- 返回：零返回 0，负数 -1，正数 1。
#### `Decimal::IsInteger`（方法）

```cpp
bool IsInteger() const noexcept
```

判断数值是否为整数（小数部分全为零）。

- 返回：截断后与原值相等返回 true。
#### `Decimal::Zero`（字段）

```cpp
static const Decimal Zero
```

零值。

#### `Decimal::One`（字段）

```cpp
static const Decimal One
```

值 1。

#### `Decimal::MinusOne`（字段）

```cpp
static const Decimal MinusOne
```

值 -1。

#### `Decimal::MaxValue`（字段）

```cpp
static const Decimal MaxValue
```

可表示的最大正值。

#### `Decimal::MinValue`（字段）

```cpp
static const Decimal MinValue
```

可表示的最小负值。

#### `Decimal::Parse`（方法）

```cpp
static Decimal Parse(const char* text)
```

解析十进制字符串；失败抛 `FormatException`。

- 参数 `text`：以 null 结尾的字符串，支持符号、小数与指数。
- 返回：解析出的 Decimal。
#### `Decimal::Parse`（方法）

```cpp
static Decimal Parse(const String& text)
```

`Parse(const char*)` 的 String 重载。

- 参数 `text`：要解析的字符串。
- 返回：解析出的 Decimal。
#### `Decimal::TryParse`（方法）

```cpp
static bool TryParse(const char* text, Decimal& result) noexcept
```

尝试解析字符串，失败不抛异常。

- 参数 `text`：以 null 结尾的输入，可为 null。
- 参数 `result`：成功时写入解析结果，失败时被置为零。
- 返回：解析成功返回 true。
#### `Decimal::TryParse`（方法）

```cpp
static bool TryParse(const String& text, Decimal& result) noexcept
```

`TryParse(const char*, Decimal&)` 的 String 重载。

- 参数 `text`：要解析的字符串。
- 参数 `result`：成功时写入结果。
- 返回：解析成功返回 true。
#### `Decimal::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Decimal& result) noexcept
```

解析十进制文本（视图版，零拷贝）。

- 参数 `text`：数值视图。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Decimal::TryParse`（方法）

```cpp
static bool TryParse(const char* data, SizeType length, Decimal& result) noexcept
```

解析十进制文本（指针 + 长度核心）。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `Decimal::Parse`（方法）

```cpp
static Decimal Parse(StringView text)
```

解析十进制文本（视图版，失败抛 FormatException）。

- 参数 `text`：数值视图。
- 返回：解析结果。
#### `Decimal::ToString`（方法）

```cpp
String ToString() const
```

按当前 scale 生成普通十进制字符串，不使用科学计数法。

- 返回：形如 "-12.34" 的字符串；零为 "0"。
#### `Decimal::ToDouble`（方法）

```cpp
Float64 ToDouble() const
```

转换为双精度，可能损失精度。

- 返回：最接近的 Float64 值。
#### `Decimal::ToSingle`（方法）

```cpp
Float32 ToSingle() const
```

转换为单精度，可能损失精度。

- 返回：最接近的 Float32 值。
#### `Decimal::ToInt64`（方法）

```cpp
Int64 ToInt64() const
```

截断小数部分后转换为 64 位整数。

- 返回：整数值；超出 Int64 范围抛 `OverflowException`。
#### `Decimal::ToInt32`（方法）

```cpp
Int32 ToInt32() const
```

截断小数部分后转换为 32 位整数。

- 返回：整数值；超出 Int32 范围抛 `OverflowException`。
#### `Decimal::ToUInt64`（方法）

```cpp
UInt64 ToUInt64() const
```

截断小数部分后转换为无符号 64 位整数。

- 返回：整数值；负值或溢出抛 `OverflowException`。
#### `Decimal::ToUInt32`（方法）

```cpp
UInt32 ToUInt32() const
```

截断小数部分后转换为无符号 32 位整数。

- 返回：整数值；超出 UInt32 范围抛 `OverflowException`。
#### `Decimal::Add`（方法）

```cpp
static Decimal Add(Decimal left, Decimal right)
```

按较大 scale 对齐后精确相加，结果必要时按银行家舍入规整。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：和；溢出抛 `OverflowException`。
#### `Decimal::Subtract`（方法）

```cpp
static Decimal Subtract(Decimal left, Decimal right)
```

精确相减，等价于加上 right 的相反数。

- 参数 `left`：被减数。
- 参数 `right`：减数。
- 返回：差值；溢出抛 `OverflowException`。
#### `Decimal::Multiply`（方法）

```cpp
static Decimal Multiply(Decimal left, Decimal right)
```

精确相乘，scale 为两操作数 scale 之和，最后舍入一次。

- 参数 `left`：左乘数。
- 参数 `right`：右乘数。
- 返回：乘积；溢出抛 `OverflowException`。
#### `Decimal::Normalize`（方法）

```cpp
static Decimal Normalize(Decimal value) noexcept
```

与 .NET 的除法一致：结果去掉尾数末尾无意义的零并同步降低 scale

- 参数 `value`：要规整的值。
- 返回：数值不变、尾数无尾随零的等价 Decimal。
#### `Decimal::Divide`（方法）

```cpp
static Decimal Divide(Decimal dividend, Decimal divisor)
```

长除法求商并按银行家舍入，结果去掉尾随零。

- 参数 `dividend`：被除数。
- 参数 `divisor`：除数，为零抛 `DivideByZeroException`。
- 返回：商；溢出抛 `OverflowException`。
#### `Decimal::Remainder`（方法）

```cpp
static Decimal Remainder(Decimal dividend, Decimal divisor)
```

取余：被除数减去除数乘以截断后的商。

- 参数 `dividend`：被除数。
- 参数 `divisor`：除数，为零抛 `DivideByZeroException`。
- 返回：余数，符号与被除数一致。
#### `Decimal::Negate`（方法）

```cpp
static Decimal Negate(Decimal value) noexcept
```

返回符号取反的副本，零的相反数仍为零。

- 参数 `value`：原始值。
- 返回：相反数。
#### `Decimal::Abs`（方法）

```cpp
static Decimal Abs(Decimal value) noexcept
```

返回绝对值，清除符号位。

- 参数 `value`：原始值。
- 返回：非负的绝对值。
#### `Decimal::Floor`（方法）

```cpp
static Decimal Floor(Decimal value)
```

向下取整：返回不大于该值的最大整数。

- 参数 `value`：原始值。
- 返回：scale 为 0 的整数值。
#### `Decimal::Ceiling`（方法）

```cpp
static Decimal Ceiling(Decimal value)
```

向上取整：返回不小于该值的最小整数。

- 参数 `value`：原始值。
- 返回：scale 为 0 的整数值。
#### `Decimal::Truncate`（方法）

```cpp
static Decimal Truncate(Decimal value) noexcept
```

向零取整：直接丢弃小数部分，不做舍入。

- 参数 `value`：原始值。
- 返回：scale 为 0 的整数值。
#### `Decimal::Round`（方法）

```cpp
static Decimal Round(Decimal value, int decimals, MidpointRounding mode = MidpointRounding::ToEven)
```

函数 `Round`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `decimals`：输入参数 `decimals`。
- 参数 `mode`：输入参数 `mode`。
- 返回：操作结果。
#### `Decimal::Round`（方法）

```cpp
static Decimal Round(Decimal value)
```

按银行家舍入取整到最近的整数。

- 参数 `value`：原始值。
- 返回：舍入后的整数。
#### `Decimal::Compare`（方法）

```cpp
static int Compare(Decimal left, Decimal right) noexcept
```

数值比较，对齐 scale 后比较尾数，与 scale 差异无关。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：left 较小返回 -1，相等 0，较大 1。
#### `Decimal::Equals`（方法）

```cpp
bool Equals(Decimal other) const noexcept
```

按数值判断相等，忽略 scale 差异（1.0 等于 1.00）。

- 参数 `other`：要比较的 Decimal。
- 返回：数值相等返回 true。
#### `Decimal::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

计算与数值相等的哈希，规范掉尾随零使同值同哈希。

- 返回：与 `Equals` 一致的哈希值；零为 0。
#### `Decimal::Max`（方法）

```cpp
static Decimal Max(Decimal left, Decimal right) noexcept
```

返回两者中的较大值。

- 参数 `left`：候选值之一。
- 参数 `right`：候选值之二。
- 返回：数值较大的操作数；相等返回 left。
#### `Decimal::Min`（方法）

```cpp
static Decimal Min(Decimal left, Decimal right) noexcept
```

返回两者中的较小值。

- 参数 `left`：候选值之一。
- 参数 `right`：候选值之二。
- 返回：数值较小的操作数；相等返回 left。
#### `Decimal::Clamp`（方法）

```cpp
static Decimal Clamp(Decimal value, Decimal minimum, Decimal maximum)
```

把值限制在闭区间 [minimum, maximum] 内。

- 参数 `value`：待限制的值。
- 参数 `minimum`：下界。
- 参数 `maximum`：上界，小于下界时抛 `ArgumentException`。
- 返回：区间内的值。
#### `Decimal::CopySign`（方法）

```cpp
static Decimal CopySign(Decimal value, Decimal sign) noexcept
```

取 value 的绝对值并赋予 sign 的符号。

- 参数 `value`：提供大小的值。
- 参数 `sign`：提供符号的值；零被视为正号。
- 返回：带目标符号的数值。
#### `Decimal::Float64`（方法）

```cpp
explicit operator Float64() const
```

显式转换为双精度，可能损失精度。

- 返回：最接近的 Float64 值。
#### `Decimal::Float32`（方法）

```cpp
explicit operator Float32() const
```

显式转换为单精度，可能损失精度。

- 返回：最接近的 Float32 值。
#### `Decimal::Int32`（方法）

```cpp
explicit operator Int32() const
```

显式转换为 32 位整数，截断小数并可能溢出。

- 返回：Int32 值。
#### `Decimal::Int64`（方法）

```cpp
explicit operator Int64() const
```

显式转换为 64 位整数，截断小数并可能溢出。

- 返回：Int64 值。
#### `Decimal`（方法）

```cpp
inline const Decimal Decimal::Zero = Decimal(0, 0, 0, 0, false)
```

函数 `Decimal`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `0`。
- 参数 `arg2`：输入参数 `0`。
- 参数 `arg3`：输入参数 `0`。
- 参数 `arg4`：输入参数 `0`。
- 参数 `false`：输入参数 `false`。
- 返回：操作结果。
#### `Decimal`（方法）

```cpp
inline const Decimal Decimal::One = Decimal(1, 0, 0, 0, false)
```

函数 `Decimal`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `1`。
- 参数 `arg2`：输入参数 `0`。
- 参数 `arg3`：输入参数 `0`。
- 参数 `arg4`：输入参数 `0`。
- 参数 `false`：输入参数 `false`。
- 返回：操作结果。
#### `Decimal`（方法）

```cpp
inline const Decimal Decimal::MinusOne = Decimal(1, 0, 0, 0, true)
```

函数 `Decimal`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `1`。
- 参数 `arg2`：输入参数 `0`。
- 参数 `arg3`：输入参数 `0`。
- 参数 `arg4`：输入参数 `0`。
- 参数 `true`：输入参数 `true`。
- 返回：操作结果。
#### `Decimal`（方法）

```cpp
inline const Decimal Decimal::MaxValue = Decimal(0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0, false)
```

函数 `Decimal`：按参数完成对应操作。

- 参数 `xFFFFFFFFu`：输入参数 `xFFFFFFFFu`。
- 参数 `arg4`：输入参数 `0`。
- 参数 `false`：输入参数 `false`。
- 返回：操作结果。
#### `Decimal`（方法）

```cpp
inline const Decimal Decimal::MinValue = Decimal(0xFFFFFFFFu, 0xFFFFFFFFu, 0xFFFFFFFFu, 0, true)
```

函数 `Decimal`：按参数完成对应操作。

- 参数 `xFFFFFFFFu`：输入参数 `xFFFFFFFFu`。
- 参数 `arg4`：输入参数 `0`。
- 参数 `true`：输入参数 `true`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator+(Decimal left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator-(Decimal left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator*(Decimal left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator/(Decimal left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator%(Decimal left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator-(Decimal value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator+(Decimal value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal& operator+=(Decimal& left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal& operator-=(Decimal& left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal& operator*=(Decimal& left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal& operator/=(Decimal& left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal& operator%=(Decimal& left, Decimal right)
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal& operator++(Decimal& value)
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal& operator--(Decimal& value)
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator++(Decimal& value, int)
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline Decimal operator--(Decimal& value, int)
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `int`：输入参数 `int`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline bool operator==(Decimal left, Decimal right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline bool operator!=(Decimal left, Decimal right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline bool operator<(Decimal left, Decimal right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline bool operator>(Decimal left, Decimal right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline bool operator<=(Decimal left, Decimal right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline bool operator>=(Decimal left, Decimal right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Abs`（方法）

```cpp
inline Decimal Abs(Decimal value) noexcept
```

返回绝对值，等价于 `Decimal::Abs`。

- 参数 `value`：原始值。
- 返回：非负的绝对值。
#### `Negate`（方法）

```cpp
inline Decimal Negate(Decimal value) noexcept
```

返回相反数，等价于 `Decimal::Negate`。

- 参数 `value`：原始值。
- 返回：符号取反后的值。
#### `Sign`（方法）

```cpp
inline Int32 Sign(Decimal value) noexcept
```

返回数值符号。

- 参数 `value`：待判断的值。
- 返回：负 -1、零 0、正 1。
#### `ToString`（方法）

```cpp
inline String ToString(Decimal value)
```

把 Decimal 格式化为十进制字符串。

- 参数 `value`：要格式化的值。
- 返回：普通十进制表示。
#### `ToIntegerMagnitude`（方法）

```cpp
inline bool ToIntegerMagnitude(int exponent, BigUInt& magnitude) noexcept
```

把 `(尾数, 十进制指数)` 截断成整数部分（向零取整）。

- 参数 `exponent`：十进制指数（正数放大、负数缩小）。
- 参数 `magnitude`：输入为尾数，输出为整数部分的绝对值。
- 返回：放大过程超出内部位宽时返回 false。
- 说明：供 `Decimal32/64/128` 的 `ToInt64` / `ToUInt64` 共用， 取代「先 ToString 再 strtoll」那条要分配整串的路径。
#### `Bits128`（类型）

```cpp
struct Bits128 {
```

类型 `Bits128`：职责与用法见下列公开成员。

#### `Bits128::Low`（字段）

```cpp
UInt64 Low
```

128 位值的低 64 位。

#### `Bits128::High`（字段）

```cpp
UInt64 High
```

128 位值的高 64 位。

#### `Bits128::Bits128`（方法）

```cpp
constexpr Bits128() noexcept
```

构造全零的 128 位值。

#### `Bits128::Bits128`（方法）

```cpp
constexpr Bits128(UInt64 low, UInt64 high) noexcept : Low(low), High(high)
```

由高低两半构造 128 位值。

- 参数 `low`：低 64 位。
- 参数 `high`：高 64 位。
#### `Bits128::operator`（方法）

```cpp
friend constexpr bool operator==(Bits128 left, Bits128 right) noexcept
```

比较两个 128 位值是否完全相等（低/高 64 位均相同）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：相等返回 true。
#### `Bits128::operator`（方法）

```cpp
friend constexpr bool operator!=(Bits128 left, Bits128 right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `IeeeTraits`（类型）

```cpp
struct IeeeTraits {
```

Width / Precision / Bias / 指数延续位 W / 尾数延续位 T

#### `IeeeTraits::Storage`（别名）

```cpp
using Storage = typename IeeeStorage<Width>::Type
```

别名 `Storage`：等价于声明中的目标类型。

#### `IeeeTraits::TotalBits`（字段）

```cpp
static constexpr int TotalBits = Width
```

存储总位宽（32/64/128）。

#### `IeeeTraits::Digits`（字段）

```cpp
static constexpr int Digits = Precision
```

十进制有效位数 P。

#### `IeeeTraits::BiasValue`（字段）

```cpp
static constexpr int BiasValue = Bias
```

指数偏置。

#### `IeeeTraits::ExpContinuation`（字段）

```cpp
static constexpr int ExpContinuation = W
```

指数字段的延续位数 W。

#### `IeeeTraits::Trail`（字段）

```cpp
static constexpr int Trail = T
```

尾数域的延续位数 T。

#### `IeeeTraits::ExponentBits`（字段）

```cpp
static constexpr int ExponentBits = W + 2
```

指数总位数（W + 2）。

#### `IeeeTraits::SmallCoefficientBits`（字段）

```cpp
static constexpr int SmallCoefficientBits = T + 3
```

小尾数形式的尾数位数（T + 3）。

#### `IeeeTraits::LargeCoefficientBits`（字段）

```cpp
static constexpr int LargeCoefficientBits = T + 1
```

大尾数形式的尾数位数（T + 1）。

#### `IeeeTraits::Etiny`（字段）

```cpp
static constexpr int Etiny = -Bias
```

最小量子指数，等于 -Bias。

#### `IeeeTraits::MaxQuantum`（字段）

```cpp
static constexpr int MaxQuantum = MaxBiasedExponent - Bias
```

最大量子指数。

#### `IeeeTraits::Emax`（字段）

```cpp
static constexpr int Emax = MaxQuantum + Digits - 1
```

最大指数。

#### `IeeeTraits::AlignCap`（字段）

```cpp
static constexpr int AlignCap = 150
```

加减对齐时允许的最大指数差，超出用粘性位封顶。

#### `IeeeCodec`（类型）

```cpp
struct IeeeCodec {
```

类型 `IeeeCodec`：职责与用法见下列公开成员。

#### `IeeeCodec::Storage`（别名）

```cpp
using Storage = typename Traits::Storage
```

别名 `Storage`：等价于声明中的目标类型。

#### `IeeeCodec::Unpack`（方法）

```cpp
static BigUInt Unpack(Storage value) noexcept
```

把平台存储类型展开成内部大整数位模式。

- 参数 `value`：存储值（UInt32/UInt64/Bits128）。
- 返回：低位对齐的位模式。
#### `IeeeCodec::Pack`（方法）

```cpp
static Storage Pack(const BigUInt& value) noexcept
```

把内部大整数位模式压缩成平台存储类型。

- 参数 `value`：低位对齐的位模式，只取低 Width 位。
- 返回：对应的存储值。
#### `MaxCoefficientFor`（方法）

```cpp
inline BigUInt MaxCoefficientFor(int precision) noexcept
```

计算指定精度下最大合法尾数，即 10^precision - 1。

- 参数 `precision`：十进制有效位数。
- 返回：允许的最大尾数。
#### `Unpacked`（类型）

```cpp
struct Unpacked {
```

类型 `Unpacked`：职责与用法见下列公开成员。

#### `Unpacked::negative`（字段）

```cpp
bool negative = false
```

符号是否为负。

#### `Unpacked::nan`（字段）

```cpp
bool nan = false
```

是否为 NaN。

#### `Unpacked::infinity`（字段）

```cpp
bool infinity = false
```

是否为无穷。

#### `Unpacked::signaling`（字段）

```cpp
bool signaling = false
```

是否为 signaling NaN。

#### `Unpacked::coefficient`（字段）

```cpp
BigUInt coefficient
```

尾数（非规范值被当作 0）。

#### `Unpacked::exponent`（字段）

```cpp
int exponent
```

十进制指数。

#### `BidCodec`（类型）

```cpp
struct BidCodec {
```

BID 组合域： G0G1 != 11 → 指数高 2 位在组合域，尾数用 T+3 位（含隐含 0） G0G1 == 11 且非 1111x → 大尾数形式，指数高 2 位右移 2 位，隐含前缀 "100" 11110 / 11111 → Infinity / NaN

#### `BidCodec::Decode`（方法）

```cpp
static Unpacked Decode(const BigUInt& bits) noexcept
```

按 BID 编码规则解码位模式为符号、类别、尾数与指数。

- 参数 `bits`：待解码的位模式。
- 返回：解出的字段；非规范尾数被当作 0。
#### `BidCodec::EncodeFinite`（方法）

```cpp
static BigUInt EncodeFinite(bool negative, const BigUInt& coefficient, int exponent) noexcept
```

函数 `EncodeFinite`：按参数完成对应操作。

- 参数 `negative`：输入参数 `negative`。
- 参数 `coefficient`：输入参数 `coefficient`。
- 参数 `exponent`：输入参数 `exponent`。
- 返回：操作结果。
#### `BidCodec::EncodeSpecial`（方法）

```cpp
static BigUInt EncodeSpecial(UInt64 combination, bool negative, bool signaling) noexcept
```

函数 `EncodeSpecial`：按参数完成对应操作。

- 参数 `combination`：输入参数 `combination`。
- 参数 `negative`：输入参数 `negative`。
- 参数 `signaling`：输入参数 `signaling`。
- 返回：操作结果。
#### `SignedBig`（类型）

```cpp
struct SignedBig {
```

类型 `SignedBig`：职责与用法见下列公开成员。

#### `SignedBig::negative`（字段）

```cpp
bool negative = false
```

符号是否为负。

#### `SignedBig::magnitude`（字段）

```cpp
BigUInt magnitude
```

尾数绝对值。

#### `SignedBig::exponent`（字段）

```cpp
int exponent
```

十进制指数。

#### `SignedBig::tail`（字段）

```cpp
bool tail = false
```

表示更低位还有非零数字的粘滞标志。

#### `ExactSum`（方法）

```cpp
inline SignedBig ExactSum(const SignedBig& left, const SignedBig& right, int cap) noexcept
```

精确求和（不进行舍入）。指数差超过 cap 时把较小量压成最低位的粘性 1， 既避免了上万位的中间整数，又能正确复现「极小量不足以改变舍入」。

#### `BasicDecimalIeee`（类型）

```cpp
class BasicDecimalIeee {
```

类型 `BasicDecimalIeee`：职责与用法见下列公开成员。

#### `BasicDecimalIeee::Storage`（别名）

```cpp
using Storage = typename Traits::Storage
```

别名 `Storage`：等价于声明中的目标类型。

#### `BasicDecimalIeee::BasicDecimalIeee`（方法）

```cpp
constexpr BasicDecimalIeee() noexcept
```

构造值为 +0 的数值。

#### `BasicDecimalIeee::BasicDecimalIeee`（方法）

```cpp
BasicDecimalIeee(T value) noexcept
```

由任意整型构造，按精度规整为有限值。

- 参数 `value`：整型值，符号被保留。
#### `BasicDecimalIeee::BasicDecimalIeee`（方法）

```cpp
explicit BasicDecimalIeee(Float64 value) noexcept
```

由双精度构造，NaN/无穷被保留为对应特殊值。

- 参数 `value`：有限或特殊的双精度值。
#### `BasicDecimalIeee::BasicDecimalIeee`（方法）

```cpp
explicit BasicDecimalIeee(Float32 value) noexcept
```

由单精度构造，语义同双精度重载。

- 参数 `value`：有限或特殊的单精度值。
#### `BasicDecimalIeee::BasicDecimalIeee`（方法）

```cpp
explicit BasicDecimalIeee(const Decimal& value) noexcept
```

由 96 位 Decimal 转换，经字符串往返做精度规整。

- 参数 `value`：源 Decimal 值。
#### `BasicDecimalIeee::FromBits`（方法）

```cpp
static constexpr BasicDecimalIeee FromBits(Storage bits) noexcept
```

由原始位模式构造，不做校验。

- 参数 `bits`：某种宽度（32/64/128）的 IEEE 位模式。
- 返回：按该位模式解释的数值。
#### `BasicDecimalIeee::GetBits`（方法）

```cpp
constexpr Storage GetBits() const noexcept
```

取底层原始位模式。

- 返回：与 `FromBits` 互逆的存储值。
#### `BasicDecimalIeee::Zero`（字段）

```cpp
static const BasicDecimalIeee Zero
```

正零。

#### `BasicDecimalIeee::NegativeZero`（字段）

```cpp
static const BasicDecimalIeee NegativeZero
```

负零（符号位为 1 的零）。

#### `BasicDecimalIeee::One`（字段）

```cpp
static const BasicDecimalIeee One
```

值 1。

#### `BasicDecimalIeee::NegativeOne`（字段）

```cpp
static const BasicDecimalIeee NegativeOne
```

值 -1。

#### `BasicDecimalIeee::NaN`（字段）

```cpp
static const BasicDecimalIeee NaN
```

安静 NaN。

#### `BasicDecimalIeee::PositiveInfinity`（字段）

```cpp
static const BasicDecimalIeee PositiveInfinity
```

正无穷。

#### `BasicDecimalIeee::NegativeInfinity`（字段）

```cpp
static const BasicDecimalIeee NegativeInfinity
```

负无穷。

#### `BasicDecimalIeee::MaxValue`（字段）

```cpp
static const BasicDecimalIeee MaxValue
```

可表示的最大有限值。

#### `BasicDecimalIeee::MinValue`（字段）

```cpp
static const BasicDecimalIeee MinValue
```

可表示的最小有限值（最负）。

#### `BasicDecimalIeee::Epsilon`（字段）

```cpp
static const BasicDecimalIeee Epsilon
```

最小正次正规数，即 10^Etiny。

#### `BasicDecimalIeee::Pi`（字段）

```cpp
static const BasicDecimalIeee Pi
```

圆周率 π，按本类型精度截断。

#### `BasicDecimalIeee::E`（字段）

```cpp
static const BasicDecimalIeee E
```

自然常数 e，按本类型精度截断。

#### `BasicDecimalIeee::Tau`（字段）

```cpp
static const BasicDecimalIeee Tau
```

圆周率的两倍 τ，按本类型精度截断。

#### `BasicDecimalIeee::IsNaN`（方法）

```cpp
static bool IsNaN(BasicDecimalIeee value) noexcept
```

判断是否为 NaN（含 signaling）。

- 参数 `value`：待判断的值。
- 返回：是 NaN 返回 true。
#### `BasicDecimalIeee::IsInfinity`（方法）

```cpp
static bool IsInfinity(BasicDecimalIeee value) noexcept
```

判断是否为无穷（正或负）。

- 参数 `value`：待判断的值。
- 返回：是无穷返回 true。
#### `BasicDecimalIeee::IsFinite`（方法）

```cpp
static bool IsFinite(BasicDecimalIeee value) noexcept
```

判断是否为有限数（非 NaN 非无穷）。

- 参数 `value`：待判断的值。
- 返回：有限数返回 true。
#### `BasicDecimalIeee::IsNegative`（方法）

```cpp
static bool IsNegative(BasicDecimalIeee value) noexcept
```

判断符号位是否为负，对零或 NaN 也看符号位。

- 参数 `value`：待判断的值。
- 返回：符号位为 1 返回 true。
#### `BasicDecimalIeee::IsPositiveInfinity`（方法）

```cpp
static bool IsPositiveInfinity(BasicDecimalIeee value) noexcept
```

判断是否为正无穷。

- 参数 `value`：待判断的值。
- 返回：正无穷返回 true。
#### `BasicDecimalIeee::IsNegativeInfinity`（方法）

```cpp
static bool IsNegativeInfinity(BasicDecimalIeee value) noexcept
```

判断是否为负无穷。

- 参数 `value`：待判断的值。
- 返回：负无穷返回 true。
#### `BasicDecimalIeee::IsZero`（方法）

```cpp
static bool IsZero(BasicDecimalIeee value) noexcept
```

判断是否为零（含负零），NaN 与无穷不算。

- 参数 `value`：待判断的值。
- 返回：尾数为零的有限值返回 true。
#### `BasicDecimalIeee::IsSignaling`（方法）

```cpp
static bool IsSignaling(BasicDecimalIeee value) noexcept
```

判断是否为 signaling NaN。

- 参数 `value`：待判断的值。
- 返回：是 signaling NaN 返回 true。
#### `BasicDecimalIeee::IsSubnormal`（方法）

```cpp
static bool IsSubnormal(BasicDecimalIeee value) noexcept
```

判断是否为次正规数：使用最小量子指数且最高有效位不足。

- 参数 `value`：待判断的值。
- 返回：次正规返回 true；零、NaN、无穷均返回 false。
#### `BasicDecimalIeee::IsNormal`（方法）

```cpp
static bool IsNormal(BasicDecimalIeee value) noexcept
```

判断是否为正规有限数（非零、非次正规）。

- 参数 `value`：待判断的值。
- 返回：正规数返回 true。
#### `BasicDecimalIeee::IsInteger`（方法）

```cpp
static bool IsInteger(BasicDecimalIeee value) noexcept
```

判断数值是否为整数（尾数可被 10^-exponent 整除）。

- 参数 `value`：待判断的值。
- 返回：小数部分为零返回 true；NaN/无穷返回 false。
#### `BasicDecimalIeee::Sign`（方法）

```cpp
static Int32 Sign(BasicDecimalIeee value) noexcept
```

返回数值符号。

- 参数 `value`：待判断的值。
- 返回：负 -1，零或 NaN 为 0，正 1；无穷按其符号。
#### `BasicDecimalIeee::ILogB`（方法）

```cpp
static Int32 ILogB(BasicDecimalIeee value) noexcept
```

返回以 10 为底的无偏指数（数值最高位对应的 10 的幂）。

- 参数 `value`：待查询的值。
- 返回：指数；零或 NaN 返回 Int32 最小值，无穷返回最大值。
#### `BasicDecimalIeee::GetExponent`（方法）

```cpp
static Int32 GetExponent(BasicDecimalIeee value) noexcept
```

取十进制量子指数（未偏置）。

- 参数 `value`：待查询的值。
- 返回：指数；特殊值按其位模式解释。
#### `BasicDecimalIeee::GetCoefficient`（方法）

```cpp
static BigUInt GetCoefficient(const BasicDecimalIeee& value) noexcept
```

取尾数（不含符号与指数）。

- 参数 `value`：待查询的值。
- 返回：尾数大整数。
#### `BasicDecimalIeee::Abs`（方法）

```cpp
static BasicDecimalIeee Abs(BasicDecimalIeee value) noexcept
```

清除符号位返回绝对值，对 NaN 同样清符号。

- 参数 `value`：原始值。
- 返回：非负的数值。
#### `BasicDecimalIeee::Negate`（方法）

```cpp
static BasicDecimalIeee Negate(BasicDecimalIeee value) noexcept
```

翻转符号位返回相反数，对零产生负零。

- 参数 `value`：原始值。
- 返回：符号取反的数值。
#### `BasicDecimalIeee::CopySign`（方法）

```cpp
static BasicDecimalIeee CopySign(BasicDecimalIeee value, BasicDecimalIeee sign) noexcept
```

函数 `CopySign`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `sign`：输入参数 `sign`。
- 返回：操作结果。
#### `BasicDecimalIeee::Compare`（方法）

```cpp
static int Compare(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

按 IEEE 规则比较两值，先按量级再按对齐后的尾数。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：小 -1、相等 0、大 1；任一为 NaN 返回 -2 表示无序。
#### `BasicDecimalIeee::Equals`（方法）

```cpp
bool Equals(BasicDecimalIeee other) const noexcept
```

按数值判断相等，忽略同值 cohort（尾随零）差异。

- 参数 `other`：要比较的值。
- 返回：数值相等返回 true；NaN 永不相等。
#### `BasicDecimalIeee::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

计算数值哈希，同值 cohort 得到相同哈希。

- 返回：哈希值；NaN、无穷、零各有固定处理。
#### `BasicDecimalIeee::TryParse`（方法）

```cpp
static bool TryParse(const char* text, BasicDecimalIeee& result) noexcept
```

解析十进制文本，支持 NaN/Infinity，按精度规整且不抛异常。

- 参数 `text`：以 null 结尾的输入，可为 null。
- 参数 `result`：成功时写入结果，失败时置为零。
- 返回：解析成功返回 true。
#### `BasicDecimalIeee::TryParse`（方法）

```cpp
static bool TryParse(const String& text, BasicDecimalIeee& result) noexcept
```

`TryParse(const char*, ...)` 的 String 重载。

- 参数 `text`：要解析的字符串。
- 参数 `result`：成功时写入结果。
- 返回：解析成功返回 true。
#### `BasicDecimalIeee::Parse`（方法）

```cpp
static BasicDecimalIeee Parse(const char* text)
```

解析文本，失败抛 `FormatException`。

- 参数 `text`：以 null 结尾的输入。
- 返回：解析出的数值。
#### `BasicDecimalIeee::Parse`（方法）

```cpp
static BasicDecimalIeee Parse(const String& text)
```

`Parse(const char*)` 的 String 重载。

- 参数 `text`：要解析的字符串。
- 返回：解析出的数值。
#### `BasicDecimalIeee::ToString`（方法）

```cpp
String ToString() const
```

生成十进制字符串，极端量级用科学计数法。

- 返回：如 "NaN"、"Infinity"、"1.23E+30" 或普通小数。
#### `BasicDecimalIeee::ToDouble`（方法）

```cpp
Float64 ToDouble() const
```

转换为双精度，保留 NaN/无穷语义。

- 返回：最接近的 Float64 值。
#### `BasicDecimalIeee::ToSingle`（方法）

```cpp
Float32 ToSingle() const
```

转换为单精度，可能损失精度。

- 返回：最接近的 Float32 值。
#### `BasicDecimalIeee::ToDecimal`（方法）

```cpp
Decimal ToDecimal() const
```

转换为 96 位 Decimal，经字符串往返。

- 返回：对应的 Decimal；超出范围时抛 `FormatException`。
#### `BasicDecimalIeee::ToInt64`（方法）

```cpp
Int64 ToInt64() const
```

向零截断转换为 64 位整数，溢出按饱和处理。

- 返回：整数值；NaN/无穷/零返回 0。
#### `BasicDecimalIeee::ToInt32`（方法）

```cpp
Int32 ToInt32() const
```

向零截断转换为 32 位整数。

- 返回：Int32 值，由 `ToInt64` 截断而来。
#### `BasicDecimalIeee::ToUInt64`（方法）

```cpp
UInt64 ToUInt64() const
```

向零截断转换为无符号 64 位整数，溢出按饱和处理。

- 返回：整数值；负数、NaN、无穷、零返回 0。
#### `BasicDecimalIeee::Float64`（方法）

```cpp
explicit operator Float64() const
```

显式转换为双精度。

- 返回：最接近的 Float64 值。
#### `BasicDecimalIeee::Float32`（方法）

```cpp
explicit operator Float32() const
```

显式转换为单精度。

- 返回：最接近的 Float32 值。
#### `BasicDecimalIeee::Decimal`（方法）

```cpp
explicit operator Decimal() const
```

显式转换为 96 位 Decimal。

- 返回：对应的 Decimal。
#### `BasicDecimalIeee::Int64`（方法）

```cpp
explicit operator Int64() const
```

显式转换为 64 位整数。

- 返回：ToInt64 的结果。
#### `BasicDecimalIeee::Add`（方法）

```cpp
static BasicDecimalIeee Add(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `Add`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::Subtract`（方法）

```cpp
static BasicDecimalIeee Subtract(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `Subtract`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::Multiply`（方法）

```cpp
static BasicDecimalIeee Multiply(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `Multiply`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::Divide`（方法）

```cpp
static BasicDecimalIeee Divide(BasicDecimalIeee dividend, BasicDecimalIeee divisor) noexcept
```

函数 `Divide`：按参数完成对应操作。

- 参数 `dividend`：输入参数 `dividend`。
- 参数 `divisor`：输入参数 `divisor`。
- 返回：操作结果。
#### `BasicDecimalIeee::Remainder`（方法）

```cpp
static BasicDecimalIeee Remainder(BasicDecimalIeee dividend, BasicDecimalIeee divisor) noexcept
```

函数 `Remainder`：按参数完成对应操作。

- 参数 `dividend`：输入参数 `dividend`。
- 参数 `divisor`：输入参数 `divisor`。
- 返回：操作结果。
#### `BasicDecimalIeee::FusedMultiplyAdd`（方法）

```cpp
static BasicDecimalIeee FusedMultiplyAdd(BasicDecimalIeee left, BasicDecimalIeee right, BasicDecimalIeee addend) noexcept
```

融合乘加：乘积不先舍入，与加数精确求和后只舍入一次

#### `BasicDecimalIeee::Round`（方法）

```cpp
static BasicDecimalIeee Round(BasicDecimalIeee value, int digits, MidpointRounding mode) noexcept
```

函数 `Round`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `digits`：输入参数 `digits`。
- 参数 `mode`：输入参数 `mode`。
- 返回：操作结果。
#### `BasicDecimalIeee::Round`（方法）

```cpp
static BasicDecimalIeee Round(BasicDecimalIeee value, int digits) noexcept
```

按银行家舍入保留指定的小数位数。

- 参数 `value`：原始值。
- 参数 `digits`：保留的小数位数，可为负表示对整数位舍入。
- 返回：舍入后的值；NaN/无穷/零原样返回。
#### `BasicDecimalIeee::Round`（方法）

```cpp
static BasicDecimalIeee Round(BasicDecimalIeee value) noexcept
```

按银行家舍入取整到最近的整数。

- 参数 `value`：原始值。
- 返回：整数值。
#### `BasicDecimalIeee::Round`（方法）

```cpp
static BasicDecimalIeee Round(BasicDecimalIeee value, MidpointRounding mode) noexcept
```

函数 `Round`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `mode`：输入参数 `mode`。
- 返回：操作结果。
#### `BasicDecimalIeee::Floor`（方法）

```cpp
static BasicDecimalIeee Floor(BasicDecimalIeee value) noexcept
```

向下取整到不大于该值的整数。

- 参数 `value`：原始值。
- 返回：整数值。
#### `BasicDecimalIeee::Ceiling`（方法）

```cpp
static BasicDecimalIeee Ceiling(BasicDecimalIeee value) noexcept
```

向上取整到不小于该值的整数。

- 参数 `value`：原始值。
- 返回：整数值。
#### `BasicDecimalIeee::Truncate`（方法）

```cpp
static BasicDecimalIeee Truncate(BasicDecimalIeee value) noexcept
```

向零截断丢弃小数部分。

- 参数 `value`：原始值。
- 返回：整数值。
#### `BasicDecimalIeee::ScaleB`（方法）

```cpp
static BasicDecimalIeee ScaleB(BasicDecimalIeee value, int exponent) noexcept
```

计算 value 乘以 10^exponent，即平移量子指数。

- 参数 `value`：原始值。
- 参数 `exponent`：要加的指数，被夹到 [-20000, 20000]。
- 返回：缩放后的值；NaN/无穷/零原样返回。
#### `BasicDecimalIeee::Max`（方法）

```cpp
static BasicDecimalIeee Max(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `Max`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::Min`（方法）

```cpp
static BasicDecimalIeee Min(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `Min`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::Clamp`（方法）

```cpp
static BasicDecimalIeee Clamp(BasicDecimalIeee value, BasicDecimalIeee minimum, BasicDecimalIeee maximum) noexcept
```

函数 `Clamp`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `minimum`：输入参数 `minimum`。
- 参数 `maximum`：输入参数 `maximum`。
- 返回：操作结果。
#### `BasicDecimalIeee::MaxMagnitude`（方法）

```cpp
static BasicDecimalIeee MaxMagnitude(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `MaxMagnitude`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::MinMagnitude`（方法）

```cpp
static BasicDecimalIeee MinMagnitude(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `MinMagnitude`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee operator+(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee operator-(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee operator*(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee operator/(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee operator%(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee operator-(BasicDecimalIeee value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee operator+(BasicDecimalIeee value) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee& operator+=(BasicDecimalIeee& left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee& operator-=(BasicDecimalIeee& left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee& operator*=(BasicDecimalIeee& left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend BasicDecimalIeee& operator/=(BasicDecimalIeee& left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend bool operator==(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend bool operator!=(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend bool operator<(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend bool operator>(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend bool operator<=(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `BasicDecimalIeee::operator`（方法）

```cpp
friend bool operator>=(BasicDecimalIeee left, BasicDecimalIeee right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `MakeZero`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NegativeZero = BasicDecimalIeee<Traits>::MakeZero(true, 0)
```

函数 `MakeZero`：按参数完成对应操作。

- 参数 `true`：输入参数 `true`。
- 参数 `arg2`：输入参数 `0`。
- 返回：操作结果。
#### `MakeFinite`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::One = BasicDecimalIeee<Traits>::MakeFinite(false, BigUInt::FromUInt64(1), 0)
```

函数 `MakeFinite`：按参数完成对应操作。

- 参数 `false`：输入参数 `false`。
- 参数 `arg2`：输入参数 `BigUInt::FromUInt64(1)`。
- 参数 `arg3`：输入参数 `0`。
- 返回：操作结果。
#### `MakeFinite`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NegativeOne = BasicDecimalIeee<Traits>::MakeFinite(true, BigUInt::FromUInt64(1), 0)
```

函数 `MakeFinite`：按参数完成对应操作。

- 参数 `true`：输入参数 `true`。
- 参数 `arg2`：输入参数 `BigUInt::FromUInt64(1)`。
- 参数 `arg3`：输入参数 `0`。
- 返回：操作结果。
#### `MakeNaN`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NaN = BasicDecimalIeee<Traits>::MakeNaN()
```

函数 `MakeNaN`：按参数完成对应操作。

- 返回：操作结果。
#### `MakeInfinity`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::PositiveInfinity = BasicDecimalIeee<Traits>::MakeInfinity(false)
```

函数 `MakeInfinity`：按参数完成对应操作。

- 参数 `false`：输入参数 `false`。
- 返回：操作结果。
#### `MakeInfinity`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::NegativeInfinity = BasicDecimalIeee<Traits>::MakeInfinity(true)
```

函数 `MakeInfinity`：按参数完成对应操作。

- 参数 `true`：输入参数 `true`。
- 返回：操作结果。
#### `MakeFinite`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::MaxValue = BasicDecimalIeee<Traits>::MakeFinite(false, MaxCoefficientFor(Traits::Digits), Traits::MaxQuantum)
```

函数 `MakeFinite`：按参数完成对应操作。

- 参数 `false`：输入参数 `false`。
- 参数 `arg2`：输入参数 `MaxCoefficientFor(Traits::Digits)`。
- 参数 `MaxQuantum`：输入参数 `MaxQuantum`。
- 返回：操作结果。
#### `MakeFinite`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::MinValue = BasicDecimalIeee<Traits>::MakeFinite(true, MaxCoefficientFor(Traits::Digits), Traits::MaxQuantum)
```

函数 `MakeFinite`：按参数完成对应操作。

- 参数 `true`：输入参数 `true`。
- 参数 `arg2`：输入参数 `MaxCoefficientFor(Traits::Digits)`。
- 参数 `MaxQuantum`：输入参数 `MaxQuantum`。
- 返回：操作结果。
#### `MakeFinite`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::Epsilon = BasicDecimalIeee<Traits>::MakeFinite(false, BigUInt::FromUInt64(1), Traits::Etiny)
```

函数 `MakeFinite`：按参数完成对应操作。

- 参数 `false`：输入参数 `false`。
- 参数 `arg2`：输入参数 `BigUInt::FromUInt64(1)`。
- 参数 `Etiny`：输入参数 `Etiny`。
- 返回：操作结果。
#### `Parse`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::Pi = BasicDecimalIeee<Traits>::Parse("3.141592653589793238462643383279503")
```

函数 `Parse`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `"3.141592653589793238462643383279503"`。
- 返回：操作结果。
#### `Parse`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::E = BasicDecimalIeee<Traits>::Parse("2.718281828459045235360287471352662")
```

函数 `Parse`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `"2.718281828459045235360287471352662"`。
- 返回：操作结果。
#### `Parse`（方法）

```cpp
inline const BasicDecimalIeee<Traits> BasicDecimalIeee<Traits>::Tau = BasicDecimalIeee<Traits>::Parse("6.283185307179586476925286766559006")
```

函数 `Parse`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `"6.283185307179586476925286766559006"`。
- 返回：操作结果。
#### `Decimal32Traits`（别名）

```cpp
using Decimal32Traits = IeeeTraits<32, 7, 101, 6, 20>
```

别名 `Decimal32Traits`：等价于声明中的目标类型。

#### `Decimal64Traits`（别名）

```cpp
using Decimal64Traits = IeeeTraits<64, 16, 398, 8, 50>
```

别名 `Decimal64Traits`：等价于声明中的目标类型。

#### `Decimal128Traits`（别名）

```cpp
using Decimal128Traits = IeeeTraits<128, 34, 6176, 12, 110>
```

别名 `Decimal128Traits`：等价于声明中的目标类型。

#### `Decimal32`（别名）

```cpp
using Decimal32 = DecimalDetail::BasicDecimalIeee<DecimalDetail::Decimal32Traits>
```

别名 `Decimal32`：等价于声明中的目标类型。

#### `Decimal64`（别名）

```cpp
using Decimal64 = DecimalDetail::BasicDecimalIeee<DecimalDetail::Decimal64Traits>
```

别名 `Decimal64`：等价于声明中的目标类型。

#### `Decimal128`（别名）

```cpp
using Decimal128 = DecimalDetail::BasicDecimalIeee<DecimalDetail::Decimal128Traits>
```

别名 `Decimal128`：等价于声明中的目标类型。

#### `ToDecimal32`（方法）

```cpp
inline Decimal32 ToDecimal32(const Decimal& value) noexcept
```

把 96 位 Decimal 转换为 decimal32（IEEE 754，7 位有效数字）。

- 参数 `value`：源 Decimal 值。
- 返回：按 decimal32 精度规整后的值。
#### `ToDecimal64`（方法）

```cpp
inline Decimal64 ToDecimal64(const Decimal& value) noexcept
```

把 96 位 Decimal 转换为 decimal64（16 位有效数字）。

- 参数 `value`：源 Decimal 值。
- 返回：按 decimal64 精度规整后的值。
#### `ToDecimal128`（方法）

```cpp
inline Decimal128 ToDecimal128(const Decimal& value) noexcept
```

把 96 位 Decimal 转换为 decimal128（34 位有效数字）。

- 参数 `value`：源 Decimal 值。
- 返回：按 decimal128 精度规整后的值。
#### `ToString`（方法）

```cpp
inline String ToString(const DecimalDetail::BasicDecimalIeee<Traits>& value)
```

把 IEEE 十进制值格式化为字符串。

- 参数 `value`：要格式化的值。
- 返回：十进制或科学计数法表示。
#### `HashOf`（方法）

```cpp
inline SizeType HashOf(const DecimalDetail::BasicDecimalIeee<Traits>& value) noexcept
```

计算 IEEE 十进制值的数值哈希。

- 参数 `value`：待哈希的值。
- 返回：与相等语义一致的哈希值。
#### `HashOf`（方法）

```cpp
inline SizeType HashOf(Decimal value) noexcept
```

计算 Decimal 的数值哈希。

- 参数 `value`：待哈希的值。
- 返回：与相等语义一致的哈希值。