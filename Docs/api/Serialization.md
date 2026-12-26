# ASL API 参考 · Serialization

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 70 |
| 类型 / 别名 | 119 |
| 方法 / 函数 | 724 |
| 字段 | 56 |
| 枚举值 | 32 |
| 符号总数 | 931 |
| 已文档化 | 931 |

## 头文件

- `ASL/Serialization/Base16Text.h`
- `ASL/Serialization/Base2Text.h`
- `ASL/Serialization/Base36Text.h`
- `ASL/Serialization/Base45Codec.h`
- `ASL/Serialization/Base62.h`
- `ASL/Serialization/Base64DecodeTable.h`
- `ASL/Serialization/Base64Kernels.h`
- `ASL/Serialization/Base64LineWrap.h`
- `ASL/Serialization/Base8Text.h`
- `ASL/Serialization/BinaryPacking.h`
- `ASL/Serialization/BitFlagText.h`
- `ASL/Serialization/BitWriterLite.h`
- `ASL/Serialization/BoolTextParse.h`
- `ASL/Serialization/ChecksumKernels.h`
- `ASL/Serialization/CrcTableKernels.h`
- `ASL/Serialization/CsvFieldEscape.h`
- `ASL/Serialization/CsvLineSplit.h`
- `ASL/Serialization/CsvWriterLite.h`
- `ASL/Serialization/HexDecodeBytes.h`
- `ASL/Serialization/HexDumpLine.h`
- `ASL/Serialization/HexInt.h`
- `ASL/Serialization/HexStreamKernels.h`
- `ASL/Serialization/IntArrayCodec.h`
- `ASL/Serialization/Json.h`
- `ASL/Serialization/JsonConverter.h`
- `ASL/Serialization/JsonDocument.h`
- `ASL/Serialization/JsonEscapeKernels.h`
- `ASL/Serialization/JsonEscapeLite.h`
- `ASL/Serialization/JsonNumberSpan.h`
- `ASL/Serialization/JsonPatch.h`
- `ASL/Serialization/JsonPathLite.h`
- `ASL/Serialization/JsonPathTok.h`
- `ASL/Serialization/JsonPointerEscape.h`
- `ASL/Serialization/JsonScan.h`
- `ASL/Serialization/JsonSchema.h`
- `ASL/Serialization/JsonSerializer.h`
- `ASL/Serialization/JsonStringSpan.h`
- `ASL/Serialization/JsonTokenKernels.h`
- `ASL/Serialization/JsonUnescape.h`
- `ASL/Serialization/JsonUnescapeLite.h`
- `ASL/Serialization/LengthPrefixedString.h`
- `ASL/Serialization/MsgPackHeadDecode.h`
- `ASL/Serialization/Protobuf.h`
- `ASL/Serialization/QuotedPrintableCodec.h`
- `ASL/Serialization/QuotedStringList.h`
- `ASL/Serialization/Serialization.h`
- `ASL/Serialization/Sleb128RoundTrip.h`
- `ASL/Serialization/TlvEncode.h`
- `ASL/Serialization/TlvLengthCodec.h`
- `ASL/Serialization/UInt16BigEndian.h`
- `ASL/Serialization/UInt32BigEndian.h`
- `ASL/Serialization/Uleb128RoundTrip.h`
- `ASL/Serialization/Utf16LeCodec.h`
- `ASL/Serialization/Utf32Codec.h`
- `ASL/Serialization/Utf8CodePointWriter.h`
- `ASL/Serialization/Utf8EncodeTable.h`
- `ASL/Serialization/Utf8JsonReader.h`
- `ASL/Serialization/Utf8JsonWriter.h`
- `ASL/Serialization/Utf8SequenceLength.h`
- `ASL/Serialization/VarintDecode.h`
- `ASL/Serialization/VarintKernels.h`
- `ASL/Serialization/VarintSizeTable.h`
- `ASL/Serialization/VarintStreamCount.h`
- `ASL/Serialization/VarintStreamKernels.h`
- `ASL/Serialization/WirePerfKernels.h`
- `ASL/Serialization/XmlEscapeCodec.h`
- `ASL/Serialization/ZigZagCode.h`
- `ASL/Serialization/ZigZagCodec.h`
- `ASL/Serialization/Json/JsonCanonical.h`
- `ASL/Serialization/Json/JsonNode.h`

## ASL/Serialization/Base16Text.h

#### `Base16Text`（类型）

```cpp
class Base16Text final {
```

16 进制整数文本编解码。

#### `Base16Text::Base16Text`（方法）

```cpp
Base16Text()
```

静态类，禁止实例化。

#### `Base16Text::Encode`（方法）

```cpp
static SizeType Encode(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成 16 进制小写文本。

- 参数 `value`：输入整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字符数；容量不足返回 0。
#### `Base16Text::Decode`（方法）

```cpp
static bool Decode(StringView text, UInt64& value) noexcept
```

解析 16 进制文本；空串或非法字符返回 false。

- 参数 `text`：输入文本。
- 参数 `value`：输出整数。
- 返回：解析成功返回 true。
#### `Base16Text::Digits`（方法）

```cpp
static SizeType Digits(UInt64 value) noexcept
```

求 16 进制表示所需字符数（0 返回 1）。

- 参数 `value`：输入整数。
- 返回：字符数。
#### `Base16Text::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判定文本是否全为合法 16 进制数字。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
## ASL/Serialization/Base2Text.h

#### `Base2Text`（类型）

```cpp
class Base2Text final {
```

2 进制整数文本编解码。

#### `Base2Text::Base2Text`（方法）

```cpp
Base2Text()
```

静态类，禁止实例化。

#### `Base2Text::Encode`（方法）

```cpp
static SizeType Encode(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成 2 进制小写文本。

- 参数 `value`：输入整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字符数；容量不足返回 0。
#### `Base2Text::Decode`（方法）

```cpp
static bool Decode(StringView text, UInt64& value) noexcept
```

解析 2 进制文本；空串或非法字符返回 false。

- 参数 `text`：输入文本。
- 参数 `value`：输出整数。
- 返回：解析成功返回 true。
#### `Base2Text::Digits`（方法）

```cpp
static SizeType Digits(UInt64 value) noexcept
```

求 2 进制表示所需字符数（0 返回 1）。

- 参数 `value`：输入整数。
- 返回：字符数。
#### `Base2Text::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判定文本是否全为合法 2 进制数字。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
## ASL/Serialization/Base36Text.h

#### `Base36Text`（类型）

```cpp
class Base36Text final {
```

36 进制整数文本编解码。

#### `Base36Text::Base36Text`（方法）

```cpp
Base36Text()
```

静态类，禁止实例化。

#### `Base36Text::Encode`（方法）

```cpp
static SizeType Encode(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成 36 进制小写文本。

- 参数 `value`：输入整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字符数；容量不足返回 0。
#### `Base36Text::Decode`（方法）

```cpp
static bool Decode(StringView text, UInt64& value) noexcept
```

解析 36 进制文本；空串或非法字符返回 false。

- 参数 `text`：输入文本。
- 参数 `value`：输出整数。
- 返回：解析成功返回 true。
#### `Base36Text::Digits`（方法）

```cpp
static SizeType Digits(UInt64 value) noexcept
```

求 36 进制表示所需字符数（0 返回 1）。

- 参数 `value`：输入整数。
- 返回：字符数。
#### `Base36Text::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判定文本是否全为合法 36 进制数字。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
## ASL/Serialization/Base45Codec.h

#### `Base45Codec`（类型）

```cpp
class Base45Codec final {
```

Base45 编解码工具（RFC 9285）内核。

#### `Base45Codec::Base45Codec`（方法）

```cpp
Base45Codec()
```

静态类，禁止实例化。

#### `Base45Codec::EncodeChar`（方法）

```cpp
static int EncodeChar(SizeType index) noexcept
```

返回编码表第 index 个字符。

- 参数 `index`：下标 0..44。
- 返回：字符值，越界返回 -1。
#### `Base45Codec::DecodeChar`（方法）

```cpp
static int DecodeChar(char ch) noexcept
```

返回字符在 Base45 表中的下标。

- 参数 `ch`：输入字符。
- 返回：下标 0..44，非法返回 -1。
#### `Base45Codec::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* data, SizeType length, char* output)
```

按 2 字节一组编码为 Base45。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `output`：输出字符缓冲。
- 返回：输出字符数。
#### `Base45Codec::Decode`（方法）

```cpp
static SizeType Decode(const char* text, SizeType length, UInt8* output)
```

解码 Base45 文本。

- 参数 `text`：输入字符。
- 参数 `length`：字符数。
- 参数 `output`：输出字节缓冲。
- 返回：输出字节数，非法返回 0。
## ASL/Serialization/Base62.h

#### `Base62`（类型）

```cpp
class Base62 final {
```

Base62 大整数编解码器。

#### `Base62::Base62`（方法）

```cpp
Base62()
```

静态类，禁止实例化。

#### `Base62::Alphabet`（方法）

```cpp
static const char* Alphabet() noexcept
```

Base62 字母表。

- 返回：62 字符表指针。
#### `Base62::Encode`（方法）

```cpp
static String Encode(const UInt8* data, SizeType length)
```

把大端字节串编码为 Base62 文本。

- 参数 `data`：字节数组；空返回空串。
- 参数 `length`：字节数。
- 返回：规范 Base62 文本。
#### `Base62::Decode`（方法）

```cpp
static bool Decode(StringView text, Collections::List<UInt8>& output)
```

解码 Base62 文本为大端字节串。

- 参数 `text`：Base62 文本（大小写敏感）。
- 参数 `output`：输出字节列表；失败时清空。
- 返回：字符合法返回 true；空文本成功且输出为空。
#### `Base62::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判断文本是否为非空合法 Base62。

- 参数 `text`：输入文本。
- 返回：全部字符合法返回 true。
#### `Base62::ValueOf`（方法）

```cpp
static int ValueOf(char ch) noexcept
```

字符转 62 进制数值。

- 参数 `ch`：输入字符。
- 返回：0-61 或 -1。
## ASL/Serialization/Base64DecodeTable.h

#### `Base64DecodeTable`（类型）

```cpp
class Base64DecodeTable final {
```

Base64 字符判定与尺寸估算。

- 说明：标准字母表（A-Z a-z 0-9 + /）与 URL 安全变体（- _）共用一套判定， 解码前的合法性检查可以一次扫描完成，避免逐字符重复判断。
#### `Base64DecodeTable::Base64DecodeTable`（方法）

```cpp
Base64DecodeTable()
```

静态类，禁止实例化。

#### `Base64DecodeTable::Value`（方法）

```cpp
static Int32 Value(char ch, bool urlSafe = true) noexcept
```

字符对应的 6 位值。

- 参数 `ch`：字符。
- 参数 `urlSafe`：是否接受 URL 安全字母表。
- 返回：0-63；非法返回 -1。
#### `Base64DecodeTable::Validate`（方法）

```cpp
static bool Validate(StringView text, bool urlSafe = true) noexcept
```

校验整段文本是否可解码。

- 参数 `text`：文本。
- 参数 `urlSafe`：是否接受 URL 安全字母表。
- 返回：合法返回 true（允许末尾 0-2 个 '='）。
#### `Base64DecodeTable::DecodedSize`（方法）

```cpp
static SizeType DecodedSize(StringView text) noexcept
```

解码后的字节数。

- 参数 `text`：文本。
- 返回：字节数；长度非法返回 0。
#### `Base64DecodeTable::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(SizeType byteCount) noexcept
```

估算编码后长度（含填充）。

- 参数 `byteCount`：原始字节数。
- 返回：Base64 文本长度。
## ASL/Serialization/Base64Kernels.h

#### `Base64Kernels`（类型）

```cpp
class Base64Kernels final {
```

Base64 编解码内核工具。

#### `Base64Kernels::Base64Kernels`（方法）

```cpp
Base64Kernels()
```

静态类，禁止实例化。

#### `Base64Kernels::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(SizeType length, bool padded = true) noexcept
```

计算 Base64 编码输出长度（含或不含填充）。

- 参数 `length`：输入字节数。
- 参数 `padded`：是否包含 '=' 填充。
- 返回：输出字符数。
#### `Base64Kernels::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* data, SizeType length, char* output, SizeType capacity, bool padded = true) noexcept
```

Base64 编码字节缓冲区。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `output`：输出缓冲区（不写结尾零）。
- 参数 `capacity`：输出容量。
- 参数 `padded`：是否输出 '=' 填充。
- 返回：写入字符数；容量不足返回 0。
#### `Base64Kernels::Decode`（方法）

```cpp
static bool Decode(const char* text, SizeType length, UInt8* output, SizeType capacity, SizeType& written) noexcept
```

Base64 解码为字节缓冲区。

- 参数 `text`：Base64 文本。
- 参数 `length`：字符数。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：输出容量。
- 参数 `written`：输出字节数（失败清零）。
- 返回：合法且容量足够返回 true。
#### `Base64Kernels::FixedFromDouble`（方法）

```cpp
static Int32 FixedFromDouble(double value) noexcept
```

把浮点数转为 Q16.16 定点数（截断，损失小数精度）。

- 参数 `value`：浮点值。
- 返回：定点表示。
#### `Base64Kernels::FixedToDouble`（方法）

```cpp
static double FixedToDouble(Int32 value) noexcept
```

把 Q16.16 定点数转为浮点数。

- 参数 `value`：定点表示。
- 返回：浮点值。
#### `Base64Kernels::FixedMul`（方法）

```cpp
static Int32 FixedMul(Int32 left, Int32 right) noexcept
```

Q16.16 定点乘法（64 位中间量，末端四舍五入）。

- 参数 `left`：左侧定点数。
- 参数 `right`：右侧定点数。
- 返回：乘积定点数。
#### `Base64Kernels::FixedDiv`（方法）

```cpp
static Int32 FixedDiv(Int32 left, Int32 right) noexcept
```

Q16.16 定点除法；除数为 0 返回 0。

- 参数 `left`：被除数。
- 参数 `right`：除数。
- 返回：商的定点数。
#### `Base64Kernels::FixedSqrt`（方法）

```cpp
static Int32 FixedSqrt(Int32 value) noexcept
```

Q16.16 定点平方根近似（整数牛顿迭代，损失低位精度）。

- 参数 `value`：非负定点数。
- 返回：平方根定点数；负数返回 0。
## ASL/Serialization/Base64LineWrap.h

#### `Base64LineWrap`（类型）

```cpp
class Base64LineWrap final {
```

折行 Base64 编解码工具。

#### `Base64LineWrap::Base64LineWrap`（方法）

```cpp
Base64LineWrap()
```

静态类，禁止实例化。

#### `Base64LineWrap::Encode`（方法）

```cpp
static SizeType Encode(const UInt8* data, SizeType length, String& output, SizeType width = 76, bool crlf = true)
```

编码并按行宽插入换行符。

- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 参数 `output`：输出字符串（先清空）。
- 参数 `width`：每行字符数；0 表示不折行。
- 参数 `crlf`：true 使用 CRLF，false 使用 LF。
- 返回：输出字节数。
#### `Base64LineWrap::Decode`（方法）

```cpp
static bool Decode(StringView text, Collections::List<UInt8>& output)
```

解码折行 Base64（忽略空白与填充）。

- 参数 `text`：文本。
- 参数 `output`：输出字节列表（失败时清空）。
- 返回：成功返回 true。
## ASL/Serialization/Base8Text.h

#### `Base8Text`（类型）

```cpp
class Base8Text final {
```

8 进制整数文本编解码。

#### `Base8Text::Base8Text`（方法）

```cpp
Base8Text()
```

静态类，禁止实例化。

#### `Base8Text::Encode`（方法）

```cpp
static SizeType Encode(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成 8 进制小写文本。

- 参数 `value`：输入整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字符数；容量不足返回 0。
#### `Base8Text::Decode`（方法）

```cpp
static bool Decode(StringView text, UInt64& value) noexcept
```

解析 8 进制文本；空串或非法字符返回 false。

- 参数 `text`：输入文本。
- 参数 `value`：输出整数。
- 返回：解析成功返回 true。
#### `Base8Text::Digits`（方法）

```cpp
static SizeType Digits(UInt64 value) noexcept
```

求 8 进制表示所需字符数（0 返回 1）。

- 参数 `value`：输入整数。
- 返回：字符数。
#### `Base8Text::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判定文本是否全为合法 8 进制数字。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
## ASL/Serialization/BinaryPacking.h

#### `BinaryPacking`（类型）

```cpp
class BinaryPacking final {
```

位打包与 ZigZag 变长整数工具。

#### `BinaryPacking::BinaryPacking`（方法）

```cpp
BinaryPacking()
```

静态类，禁止实例化。

#### `BinaryPacking::ZigZagEncode`（方法）

```cpp
static UInt32 ZigZagEncode(Int32 value) noexcept
```

有符号整数 ZigZag 编码。

- 参数 `value`：输入整数。
- 返回：无符号编码值。
#### `BinaryPacking::ZigZagDecode`（方法）

```cpp
static Int32 ZigZagDecode(UInt32 value) noexcept
```

ZigZag 解码。

- 参数 `value`：编码值。
- 返回：原始有符号整数。
#### `BinaryPacking::WriteVarint`（方法）

```cpp
static SizeType WriteVarint(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

写 LEB128 变长整数。

- 参数 `value`：无符号值。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：容量。
- 返回：写入字节数，容量不足返回 0。
#### `BinaryPacking::ReadVarint`（方法）

```cpp
static SizeType ReadVarint(const UInt8* data, SizeType length, UInt64& value) noexcept
```

读 LEB128 变长整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出值。
- 返回：消耗字节数，非法返回 0。
#### `BinaryPacking::VarintSize`（方法）

```cpp
static SizeType VarintSize(UInt64 value) noexcept
```

LEB128 变长编码所需字节数。

- 参数 `value`：待编码无符号整数。
- 返回：字节数（1 到 10）。
#### `BinaryPacking::VarintEncode`（方法）

```cpp
static SizeType VarintEncode(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

把无符号整数写入 LEB128 变长字节流。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `BinaryPacking::VarintDecode`（方法）

```cpp
static SizeType VarintDecode(const UInt8* data, SizeType length, UInt64& value) noexcept
```

解码 LEB128 变长无符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
#### `BinaryPacking::SignedVarintEncode`（方法）

```cpp
static SizeType SignedVarintEncode(Int64 value, UInt8* output, SizeType capacity) noexcept
```

ZigZag + LEB128 编码有符号整数。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `BinaryPacking::SignedVarintDecode`（方法）

```cpp
static SizeType SignedVarintDecode(const UInt8* data, SizeType length, Int64& value) noexcept
```

解码 ZigZag + LEB128 有符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
## ASL/Serialization/BitFlagText.h

#### `BitFlagText`（类型）

```cpp
class BitFlagText final {
```

位标志名称集合的文本编解码。

#### `BitFlagText::BitFlagText`（方法）

```cpp
BitFlagText()
```

静态类，禁止实例化。

#### `BitFlagText::Encode`（方法）

```cpp
static SizeType Encode(UInt64 flags, const StringView* names, SizeType count, String& output)
```

把标志位编码为名称列表。

- 参数 `flags`：位集合。
- 参数 `names`：名称表，最多 64 项。
- 参数 `count`：名称数量。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数；无置位返回 0。
#### `BitFlagText::Decode`（方法）

```cpp
static bool Decode(StringView text, const StringView* names, SizeType count, UInt64& flags)
```

解析名称列表为标志位，未知名称返回 false。

- 参数 `text`：名称文本，逗号或竖线分隔，允许空白。
- 参数 `names`：名称表。
- 参数 `count`：名称数量。
- 参数 `flags`：输出位集合（先清零）。
- 返回：全部名称合法返回 true。
## ASL/Serialization/BitWriterLite.h

#### `BitWriterLite`（类型）

```cpp
class BitWriterLite final {
```

低位优先位写入器工具。

#### `BitWriterLite::BitWriterLite`（方法）

```cpp
BitWriterLite(UInt8* buffer, SizeType capacity) noexcept : buffer_(buffer), capacity_(capacity)
```

构造绑定到缓冲区的位写入器。

- 参数 `buffer`：输出字节缓冲区。
- 参数 `capacity`：缓冲区字节容量。
#### `BitWriterLite::PutBits`（方法）

```cpp
bool PutBits(UInt32 value, UInt8 bits) noexcept
```

写入低 bits 位（低位优先装入字节流）。

- 参数 `value`：取值来源。
- 参数 `bits`：写入位数（0-32）。
- 返回：成功返回 true；位宽越界或容量不足返回 false。
#### `BitWriterLite::PutByte`（方法）

```cpp
bool PutByte(UInt8 value) noexcept
```

写入一个完整字节。

- 参数 `value`：字节值。
- 返回：成功返回 true。
#### `BitWriterLite::BitCount`（方法）

```cpp
SizeType BitCount() const noexcept
```

返回已写入的位数。

- 返回：位数。
#### `BitWriterLite::ByteCount`（方法）

```cpp
SizeType ByteCount() const noexcept
```

返回已占用的完整及部分字节数。

- 返回：字节数。
#### `BitWriterLite::IsOverflow`（方法）

```cpp
bool IsOverflow() const noexcept
```

是否存在越界写入尝试。

- 返回：发生过溢出返回 true。
#### `BitWriterLite::Reset`（方法）

```cpp
void Reset() noexcept
```

重置写入位置与溢出标记（不清空缓冲区）。

- 返回：无返回值。
#### `BitWriterLite::WelfordUpdate`（方法）

```cpp
static void WelfordUpdate(double& mean, double& m2, SizeType& count, double sample) noexcept
```

Welford 单遍在线方差状态更新（数值稳定）。

- 参数 `mean`：当前均值（原地更新）。
- 参数 `m2`：平方差累加（原地更新）。
- 参数 `count`：样本数（原地更新）。
- 参数 `sample`：新样本。
- 返回：无返回值。
#### `BitWriterLite::WelfordVariance`（方法）

```cpp
static double WelfordVariance(double m2, SizeType count) noexcept
```

由 Welford 状态得到样本方差。

- 参数 `m2`：平方差累加。
- 参数 `count`：样本数。
- 返回：样本方差；样本不足两个返回 0。
#### `BitWriterLite::ApproxQuantile`（方法）

```cpp
static double ApproxQuantile(const double* data, SizeType length, double quantile) noexcept
```

最近秩分位数近似（要求输入已排序，不做插值）。

- 参数 `data`：已排序数组。
- 参数 `length`：元素个数。
- 参数 `quantile`：分位比例，0 到 1。
- 返回：近似分位数；空数组返回 0。
#### `BitWriterLite::StreamingEma`（方法）

```cpp
static double StreamingEma(double& ema, double sample, double alpha) noexcept
```

单遍指数移动平均更新（alpha 在 0 到 1 之间）。

- 参数 `ema`：当前 EMA（原地更新）。
- 参数 `sample`：新样本。
- 参数 `alpha`：平滑系数。
- 返回：更新后的 EMA。
#### `BitWriterLite::MinMaxScan`（方法）

```cpp
static void MinMaxScan(const double* data, SizeType length, double& low, double& high) noexcept
```

单遍扫描同时给出最小值和最大值。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `low`：输出最小值。
- 参数 `high`：输出最大值。
- 返回：无返回值；空数组输出 0。
## ASL/Serialization/BoolTextParse.h

#### `BoolTextParse`（类型）

```cpp
class BoolTextParse final {
```

布尔文本解析工具。

#### `BoolTextParse::BoolTextParse`（方法）

```cpp
BoolTextParse()
```

静态类，禁止实例化。

#### `BoolTextParse::Parse`（方法）

```cpp
static bool Parse(StringView text, bool& value)
```

解析常见布尔文本 true/false、1/0、yes/no、on/off，忽略大小写与首尾空白。

- 参数 `text`：输入文本。
- 参数 `value`：输出布尔值。
- 返回：识别成功返回 true。
## ASL/Serialization/ChecksumKernels.h

#### `ChecksumKernels`（类型）

```cpp
class ChecksumKernels final {
```

CRC32/Adler32/Fletcher 校验内核工具。

#### `ChecksumKernels::ChecksumKernels`（方法）

```cpp
ChecksumKernels()
```

静态类，禁止实例化。

#### `ChecksumKernels::Crc32`（方法）

```cpp
static UInt32 Crc32(const UInt8* data, SizeType length) noexcept
```

计算标准 CRC-32（IEEE 802.3，反射多项式 0xEDB88320）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：32 位校验值。
#### `ChecksumKernels::Adler32`（方法）

```cpp
static UInt32 Adler32(const UInt8* data, SizeType length, UInt32 seed = 1u) noexcept
```

计算 Adler-32 校验值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：初始值，默认 1。
- 返回：32 位校验值。
#### `ChecksumKernels::Fletcher16`（方法）

```cpp
static UInt16 Fletcher16(const UInt8* data, SizeType length) noexcept
```

计算 Fletcher-16 校验值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：16 位校验值。
#### `ChecksumKernels::Sum32`（方法）

```cpp
static UInt32 Sum32(const UInt8* data, SizeType length) noexcept
```

计算字节累加和（32 位回绕）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：累加和。
#### `ChecksumKernels::XorBytes`（方法）

```cpp
static UInt8 XorBytes(const UInt8* data, SizeType length) noexcept
```

计算字节异或值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：异或结果。
#### `ChecksumKernels::Xorshift64`（方法）

```cpp
static UInt64 Xorshift64(UInt64& state) noexcept
```

xorshift64* 伪随机步进（统计近似，非密码学安全）。

- 参数 `state`：原地更新的状态。
- 返回：64 位伪随机数。
#### `ChecksumKernels::Pcg32`（方法）

```cpp
static UInt32 Pcg32(UInt64& state) noexcept
```

PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `ChecksumKernels::Lcg32`（方法）

```cpp
static UInt32 Lcg32(UInt32& state) noexcept
```

快速 32 位线性同余伪随机步进（低位均匀性较弱）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `ChecksumKernels::ApproxUniform01`（方法）

```cpp
static double ApproxUniform01(UInt64& state) noexcept
```

把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。

- 参数 `state`：原地更新的状态。
- 返回：近似均匀随机浮点数。
#### `ChecksumKernels::ApproxRandBelow`（方法）

```cpp
static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
```

取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。

- 参数 `state`：原地更新的状态。
- 参数 `bound`：上界，须大于 0。
- 返回：近似均匀的下标。
## ASL/Serialization/CrcTableKernels.h

#### `CrcTableKernels`（类型）

```cpp
class CrcTableKernels final {
```

查表驱动 CRC 计算内核内核。

#### `CrcTableKernels::CrcTableKernels`（方法）

```cpp
CrcTableKernels()
```

静态类，禁止实例化。

#### `CrcTableKernels::MakeTable`（方法）

```cpp
static void MakeTable(UInt32* table, UInt32 polynomial) noexcept
```

生成 256 项标准 CRC 查表。

- 参数 `table`：输出 256 项表。
- 参数 `polynomial`：反射多项式。
- 返回：无返回值。
#### `CrcTableKernels::Compute`（方法）

```cpp
static UInt32 Compute(const UInt8* data, SizeType length, const UInt32* table) noexcept
```

计算 CRC32 校验值。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `table`：CRC 查表。
- 返回：校验值。
#### `CrcTableKernels::Update`（方法）

```cpp
static UInt32 Update(UInt32 crc, const UInt8* data, SizeType length, const UInt32* table) noexcept
```

以未取反的中间 CRC 状态继续累算。

- 参数 `crc`：中间状态。
- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `table`：CRC 查表。
- 返回：新中间状态。
#### `CrcTableKernels::AsciiWhitespaceCount`（方法）

```cpp
static SizeType AsciiWhitespaceCount(const char* data, SizeType length) noexcept
```

统计 ASCII 空白字符个数（空格与 0x09 到 0x0D）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：空白个数。
#### `CrcTableKernels::AsciiDigitCount`（方法）

```cpp
static SizeType AsciiDigitCount(const char* data, SizeType length) noexcept
```

统计 ASCII 十进制数字个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：数字个数。
#### `CrcTableKernels::AsciiLowerCount`（方法）

```cpp
static SizeType AsciiLowerCount(const char* data, SizeType length) noexcept
```

统计 ASCII 小写字母个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：小写字母个数。
#### `CrcTableKernels::IsAllAscii`（方法）

```cpp
static bool IsAllAscii(const char* data, SizeType length) noexcept
```

判定字节序列是否全部为 ASCII（非 0x80 以上字节）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：全部为 ASCII 返回 true。
#### `CrcTableKernels::AsciiWordCount`（方法）

```cpp
static SizeType AsciiWordCount(const char* data, SizeType length) noexcept
```

按 ASCII 字母数字分段统计词数（连续非字母数字视为分隔）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：词数。
## ASL/Serialization/CsvFieldEscape.h

#### `CsvFieldEscape`（类型）

```cpp
class CsvFieldEscape final {
```

CSV 字段转义工具。

#### `CsvFieldEscape::CsvFieldEscape`（方法）

```cpp
CsvFieldEscape()
```

静态类，禁止实例化。

#### `CsvFieldEscape::Escape`（方法）

```cpp
static SizeType Escape(StringView field, String& output)
```

必要时为 CSV 字段加双引号并把内部双引号翻倍。

- 参数 `field`：原始字段。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Serialization/CsvLineSplit.h

#### `CsvLineSplit`（类型）

```cpp
class CsvLineSplit final {
```

CSV 单行引号感知分割工具。

#### `CsvLineSplit::CsvLineSplit`（方法）

```cpp
CsvLineSplit()
```

静态类，禁止实例化。

#### `CsvLineSplit::Split`（方法）

```cpp
static bool Split(StringView line, char delimiter, String* fields, SizeType maxFields, SizeType& count)
```

按逗号或指定分隔符拆分单行 CSV，支持双引号转义。

- 参数 `line`：输入行文本。
- 参数 `delimiter`：分隔符。
- 参数 `fields`：输出字段数组。
- 参数 `maxFields`：字段数组容量。
- 参数 `count`：输出字段数量。
- 返回：字段未溢出且引号闭合时返回 true。
## ASL/Serialization/CsvWriterLite.h

#### `CsvWriterLite`（类型）

```cpp
class CsvWriterLite final {
```

CSV 字段与行写入器工具。

#### `CsvWriterLite::CsvWriterLite`（方法）

```cpp
CsvWriterLite()
```

静态类，禁止实例化。

#### `CsvWriterLite::NeedsQuotes`（方法）

```cpp
static bool NeedsQuotes(StringView field, char delimiter = ',') noexcept
```

判断字段是否需要双引号包裹。

- 参数 `field`：字段文本。
- 参数 `delimiter`：分隔符。
- 返回：需要加引号返回 true。
#### `CsvWriterLite::WriteField`（方法）

```cpp
static SizeType WriteField(StringView field, String& output, char delimiter = ',')
```

把单个字段转义并追加到输出。

- 参数 `field`：字段文本。
- 参数 `output`：输出字符串（追加）。
- 参数 `delimiter`：分隔符。
- 返回：追加字节数。
#### `CsvWriterLite::WriteRow`（方法）

```cpp
static SizeType WriteRow(const StringView* fields, SizeType count, String& output, char delimiter = ',')
```

把一行字段写入输出（追加，末尾带 CRLF）。

- 参数 `fields`：字段数组。
- 参数 `count`：字段数量。
- 参数 `output`：输出字符串（追加）。
- 参数 `delimiter`：分隔符。
- 返回：追加字节数。
#### `CsvWriterLite::JoinRow`（方法）

```cpp
static SizeType JoinRow(const StringView* fields, SizeType count, String& output, char delimiter = ',')
```

把一行字段拼接为字符串（先清空，不带换行）。

- 参数 `fields`：字段数组。
- 参数 `count`：字段数量。
- 参数 `output`：输出字符串（先清空）。
- 参数 `delimiter`：分隔符。
- 返回：输出字节数。
## ASL/Serialization/HexDecodeBytes.h

#### `HexDecodeBytes`（类型）

```cpp
class HexDecodeBytes final {
```

十六进制文本解码为字节工具。

#### `HexDecodeBytes::HexDecodeBytes`（方法）

```cpp
HexDecodeBytes()
```

静态类，禁止实例化。

#### `HexDecodeBytes::Decode`（方法）

```cpp
static bool Decode(StringView text, Collections::List<UInt8>& output)
```

把偶数长度的十六进制文本解码为字节列表。

- 参数 `text`：十六进制文本，大小写均可。
- 参数 `output`：输出字节列表（先清空；失败时清空）。
- 返回：长度与字符合法返回 true。
## ASL/Serialization/HexDumpLine.h

#### `HexDumpLine`（类型）

```cpp
class HexDumpLine final {
```

单行十六进制转储工具。

#### `HexDumpLine::HexDumpLine`（方法）

```cpp
HexDumpLine()
```

静态类，禁止实例化。

#### `HexDumpLine::Format`（方法）

```cpp
static SizeType Format(const UInt8* data, SizeType length, String& output)
```

将字节序列格式化为大写十六进制并以空格分隔。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Serialization/HexInt.h

#### `HexInt`（类型）

```cpp
class HexInt final {
```

十六进制整数文本工具。

#### `HexInt::HexInt`（方法）

```cpp
HexInt()
```

静态类，禁止实例化。

#### `HexInt::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt64& value) noexcept
```

解析可带 0x/0X 前缀的十六进制整数。

- 参数 `text`：输入文本（不允许空白）。
- 参数 `value`：输出值。
- 返回：至少一位数字且无溢出返回 true。
#### `HexInt::Format`（方法）

```cpp
static SizeType Format(UInt64 value, String& output, bool upper = false, bool prefix = true)
```

格式化整数为十六进制文本。

- 参数 `value`：整数值。
- 参数 `output`：输出字符串（先清空）。
- 参数 `upper`：是否大写字母。
- 参数 `prefix`：是否包含 0x 前缀。
- 返回：输出字节数。
## ASL/Serialization/HexStreamKernels.h

#### `HexStreamKernels`（类型）

```cpp
class HexStreamKernels final {
```

十六进制流式编解码内核内核。

#### `HexStreamKernels::HexStreamKernels`（方法）

```cpp
HexStreamKernels()
```

静态类，禁止实例化。

#### `HexStreamKernels::DecodeNibble`（方法）

```cpp
static bool DecodeNibble(char ch, UInt8& value) noexcept
```

解析单个十六进制字符。

- 参数 `ch`：输入字符。
- 参数 `value`：输出半字节值。
- 返回：合法返回 true。
#### `HexStreamKernels::EncodeLower`（方法）

```cpp
static SizeType EncodeLower(const UInt8* data, SizeType length, char* output) noexcept
```

编码为小写十六进制字符串。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `output`：输出字符缓冲，长度至少 2*length。
- 返回：输出字符数。
#### `HexStreamKernels::Decode`（方法）

```cpp
static SizeType Decode(const char* text, SizeType length, UInt8* output) noexcept
```

解码偶数长度十六进制字符串。

- 参数 `text`：输入字符。
- 参数 `length`：字符数。
- 参数 `output`：输出字节缓冲。
- 返回：输出字节数，非法返回 0。
## ASL/Serialization/IntArrayCodec.h

#### `IntArrayCodec`（类型）

```cpp
class IntArrayCodec final {
```

Int32 小端数组编解码工具。

#### `IntArrayCodec::IntArrayCodec`（方法）

```cpp
IntArrayCodec()
```

静态类，禁止实例化。

#### `IntArrayCodec::Encode`（方法）

```cpp
static SizeType Encode(const Int32* values, SizeType count, Collections::List<UInt8>& output)
```

编码为 4*count 字节小端序列。

- 参数 `values`：整数数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出字节列表（先清空）。
- 返回：输出字节数。
#### `IntArrayCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType length, Collections::List<Int32>& output)
```

解码小端字节序列为 Int32 列表。

- 参数 `data`：字节指针。
- 参数 `length`：字节数（须为 4 的倍数）。
- 参数 `output`：输出列表（失败时清空）。
- 返回：长度合法返回 true。
## ASL/Serialization/Json.h

#### `JsonType`（类型）

```cpp
enum class JsonType : UInt8 {
```

类型 `JsonType`：职责与用法见下列公开成员。

#### `Null`（枚举值）

```cpp
Null = 0
```

枚举值 `Null`。

#### `Boolean`（枚举值）

```cpp
Boolean = 1
```

枚举值 `Boolean`。

#### `Number`（枚举值）

```cpp
Number = 2
```

枚举值 `Number`。

#### `String`（枚举值）

```cpp
String = 3
```

枚举值 `String`。

#### `Array`（枚举值）

```cpp
Array = 4
```

枚举值 `Array`。

#### `Object`（枚举值）

```cpp
Object = 5
```

枚举值 `Object`。

#### `JsonValue`（类型）

```cpp
class JsonValue final {
```

类型 `JsonValue`：职责与用法见下列公开成员。

#### `JsonValue::Member`（别名）

```cpp
using Member = Pair<String, JsonValue>
```

别名 `Member`：等价于声明中的目标类型。

#### `JsonValue::ArrayStorage`（别名）

```cpp
using ArrayStorage = Collections::List<JsonValue>
```

别名 `ArrayStorage`：等价于声明中的目标类型。

#### `JsonValue::ObjectStorage`（别名）

```cpp
using ObjectStorage = Collections::List<Member>
```

别名 `ObjectStorage`：等价于声明中的目标类型。

#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue() noexcept : type(JsonType::Null) , booleanValue(false) , isIntegerValue(false) , isUnsignedValue(false) , integerBits(0) , numberValue(0.0) , arrayStorage(nullptr) , objectStorage(nullptr)
```

默认构造为 JSON null，所有容器指针为空。

#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(std::nullptr_t) noexcept : JsonValue()
```

由 `nullptr` 构造 JSON null，语义同默认构造。

- 参数 `nullptr_t`：仅用于选择此重载的标签参数，无实际取值。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(bool value) noexcept : JsonValue()
```

由布尔值构造 JSON boolean。

- 参数 `value`：写入的布尔值，对应文本 `true` / `false`。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(Int64 value) noexcept : JsonValue()
```

由 64 位有符号整数构造 JSON number，按整数位模式保存以避免 double 精度损失。

- 参数 `value`：任意 `Int64`；同时填充浮点视图供 `AsNumber` 使用。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(Int32 value) noexcept : JsonValue(static_cast<Int64>(value))
```

由 32 位有符号整数构造，委托给 `Int64` 重载。

- 参数 `value`：任意 `Int32`，按整数形式保存。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(UInt32 value) noexcept : JsonValue(static_cast<Int64>(value))
```

由 32 位无符号整数构造，委托给 `Int64` 重载（值恒非负，安全）。

- 参数 `value`：任意 `UInt32`，按有符号整数形式保存。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(UInt64 value) noexcept : JsonValue()
```

由 64 位无符号整数构造，保留完整 64 位精度，输出时不经过 double。

- 参数 `value`：任意 `UInt64`；超过 `2^63-1` 时按无符号形式输出。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(double value) noexcept : JsonValue()
```

由双精度浮点构造 JSON number，以浮点视图保存。

- 参数 `value`：任意 `double`；NaN 与无穷在写出时转为 `null`。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(float value) noexcept : JsonValue(static_cast<double>(value))
```

由单精度浮点构造，提升为 `double` 后委托给对应重载。

- 参数 `value`：任意 `float`。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(const char* value) : JsonValue()
```

由 C 字符串构造 JSON string。

- 参数 `value`：以 NUL 结尾的文本，不可为 null；按内容复制。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(const String& value) : JsonValue()
```

由 `String` 构造 JSON string。

- 参数 `value`：任意字符串，按值复制。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(String&& value) : JsonValue()
```

由 `String` 右值构造 JSON string（窃取缓冲区）。

- 参数 `value`：右值字符串；构造后其内容被移走。
- 说明：解析器每读到一个字符串都会就地构造 JsonValue，走 const& 版本会为每个 键和每个字符串值多付一次分配 + 拷贝。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(const JsonValue& other) : JsonValue()
```

深拷贝构造，数组与对象容器逐份复制而不共享。

- 参数 `other`：被拷贝的源值。
#### `JsonValue::JsonValue`（方法）

```cpp
JsonValue(JsonValue&& other) noexcept : type(other.type) , booleanValue(other.booleanValue) , isIntegerValue(other.isIntegerValue) , isUnsignedValue(other.isUnsignedValue) , integerBits(other.integerBits) , numberValue(other.numberValue) , stringValue(std::move(other.stringValue)) , arrayStorage(...
```

移动构造，窃取源值的容器并将源值置为 null。

- 参数 `other`：源值；构造后其类型为 Null、容器指针为空。
#### `JsonValue::operator`（方法）

```cpp
JsonValue& operator=(const JsonValue& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `JsonValue::operator`（方法）

```cpp
JsonValue& operator=(JsonValue&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `JsonValue::~JsonValue`（方法）

```cpp
~JsonValue()
```

析构时释放持有的数组与对象容器。

#### `JsonValue::MakeArray`（方法）

```cpp
static JsonValue MakeArray()
```

创建空的 JSON 数组。

- 返回：类型为 Array、元素列表为空的新值。
#### `JsonValue::MakeObject`（方法）

```cpp
static JsonValue MakeObject()
```

创建空的 JSON 对象。

- 返回：类型为 Object、成员列表为空的新值。
#### `JsonValue::Type`（方法）

```cpp
JsonType Type() const noexcept
```

返回当前值的 JSON 类型标签。

- 返回：对应的 `JsonType` 枚举值。
#### `JsonValue::TypeName`（方法）

```cpp
const char* TypeName() const noexcept
```

返回类型的英文名称，便于日志与诊断。

- 返回：静态字符串 null/boolean/number/string/array/object；未知类型返回 unknown。
#### `JsonValue::IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

判断当前值是否为 JSON null。

- 返回：类型为 Null 时 true。
#### `JsonValue::IsBoolean`（方法）

```cpp
bool IsBoolean() const noexcept
```

判断当前值是否为 JSON boolean。

- 返回：类型为 Boolean 时 true。
#### `JsonValue::IsNumber`（方法）

```cpp
bool IsNumber() const noexcept
```

判断当前值是否为 JSON number（整数或浮点）。

- 返回：类型为 Number 时 true。
#### `JsonValue::IsString`（方法）

```cpp
bool IsString() const noexcept
```

判断当前值是否为 JSON string。

- 返回：类型为 String 时 true。
#### `JsonValue::IsArray`（方法）

```cpp
bool IsArray() const noexcept
```

判断当前值是否为 JSON array。

- 返回：类型为 Array 时 true。
#### `JsonValue::IsObject`（方法）

```cpp
bool IsObject() const noexcept
```

判断当前值是否为 JSON object。

- 返回：类型为 Object 时 true。
#### `JsonValue::IsIntegerValue`（方法）

```cpp
bool IsIntegerValue() const noexcept
```

数值是否以整数位型保存（JSON 解析时区分 int / double）

- 返回：整数形式为 true；浮点形式（含小数或指数）为 false。
#### `JsonValue::IsUnsignedValue`（方法）

```cpp
bool IsUnsignedValue() const noexcept
```

整数是否以无符号形式保存（UInt64 全精度路径）

- 返回：无符号整数为 true，此时输出与取值都按 UInt64 口径。
#### `JsonValue::AsBoolean`（方法）

```cpp
bool AsBoolean(bool fallback = false) const noexcept
```

取布尔值，类型不符时返回调用方给定的默认值。

- 参数 `fallback`：类型不是 Boolean 时的返回值，默认 false。
- 返回：Boolean 类型的实际值，否则为 `fallback`。
#### `JsonValue::AsInteger`（方法）

```cpp
Int64 AsInteger(Int64 fallback = 0) const noexcept
```

取 64 位有符号整数，类型不符时返回默认值。

- 参数 `fallback`：类型不是 Number 时的返回值，默认 0。
- 返回：整数形式按位模式转 `Int64`，浮点形式向零截断；非 Number 返回 `fallback`。
#### `JsonValue::AsUnsignedInteger`（方法）

```cpp
UInt64 AsUnsignedInteger(UInt64 fallback = 0) const noexcept
```

取 64 位无符号整数，保留完整的 UInt64 精度路径。

- 参数 `fallback`：类型不是 Number 时的返回值，默认 0。
- 返回：整数形式返回原始位模式，浮点形式转 `UInt64`；非 Number 返回 `fallback`。
#### `JsonValue::AsNumber`（方法）

```cpp
double AsNumber(double fallback = 0.0) const noexcept
```

取双精度浮点视图，便于无差别地读取数值。

- 参数 `fallback`：类型不是 Number 时的返回值，默认 0.0。
- 返回：按 `isUnsignedValue` 分别走 UInt64 / Int64 路径；两种路径都只可能在超过 double 尾数精度（2 53 ）时失真，不会翻符号。
#### `JsonValue::AsString`（方法）

```cpp
String AsString(const String& fallback = String()) const
```

取字符串值，类型不符时返回默认值。

- 参数 `fallback`：类型不是 String 时的返回值，默认为空串。
- 返回：String 类型的文本内容，否则为 `fallback`。
#### `JsonValue::StringValue`（方法）

```cpp
const String& StringValue() const noexcept
```

直接返回内部字符串的引用，不做类型检查。

- 返回：内部 `String` 的常量引用；非 String 类型时为空串。
#### `JsonValue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回数组元素数或对象成员数。

- 返回：Array/Object 的条目数；其他类型或空容器返回 0。
#### `JsonValue::Add`（方法）

```cpp
JsonValue& Add(const JsonValue& value)
```

向数组末尾追加元素；当前非数组时先清空并转为数组。

- 参数 `value`：待追加的值，按拷贝写入。
- 返回：新追加元素的引用，可继续就地修改。
#### `JsonValue::Add`（方法）

```cpp
JsonValue& Add(JsonValue&& value)
```

向数组末尾追加元素（移动版）：窃取整棵子树，不深拷贝。

- 参数 `value`：右值；移动后变为 null。
- 返回：新追加元素的引用，可继续就地修改。
- 说明：解析器的写法是「在局部 JsonValue 里构造好再塞进容器」，走 const& 版本 会把已经构造完成的值整棵复制一遍（字符串重新分配、子数组逐元素复制， 嵌套时是平方级开销）。
#### `JsonValue::operator`（方法）

```cpp
JsonValue& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `JsonValue::operator`（方法）

```cpp
const JsonValue& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `JsonValue::Items`（方法）

```cpp
const ArrayStorage& Items() const
```

返回数组元素的只读视图。

- 返回：Array 的元素列表常量引用；非数组或空容器时返回静态空列表。
#### `JsonValue::Find`（方法）

```cpp
const JsonValue* Find(const char* key) const
```

按键线性查找对象成员。

- 参数 `key`：以 NUL 结尾的键名，可为 null（返回 nullptr）。
- 返回：命中时返回值的指针，否则返回 nullptr；非 Object 类型同样返回 nullptr。
- 说明：对象以有序数组存储，查找复杂度 O(成员数)，换来键的原始插入顺序。
#### `JsonValue::Contains`（方法）

```cpp
bool Contains(const char* key) const
```

判断对象是否含有指定键。

- 参数 `key`：以 NUL 结尾的键名，可为 null。
- 返回：找到该键时为 true；非 Object、null 键或键不存在时为 false。
#### `JsonValue::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

判断对象是否含有指定键（`String` 版，零拷贝）。

- 参数 `key`：键名，按内容比较。
- 返回：找到该键时为 true；非 Object 或键不存在时为 false。
#### `JsonValue::Get`（方法）

```cpp
JsonValue Get(const char* key) const
```

取成员；不存在时返回 null 值

- 参数 `key`：以 NUL 结尾的键名，可为 null。
- 返回：命中时返回值的拷贝，未找到或非 Object 时返回 JSON null。
#### `JsonValue::Set`（方法）

```cpp
void Set(const String& key, const JsonValue& value)
```

设置成员（已存在则覆盖，保持原有顺序）

- 参数 `key`：成员名；当前非 Object 时会先清空并转为对象。
- 参数 `value`：写入的值，按拷贝保存。
#### `JsonValue::Set`（方法）

```cpp
void Set(const String& key, JsonValue&& value)
```

设置成员（移动版）：已存在则覆盖，保持原有顺序。

- 参数 `key`：成员名。
- 参数 `value`：右值；移动后变为 null。
#### `JsonValue::Set`（方法）

```cpp
void Set(const char* key, JsonValue&& value)
```

设置成员（C 字符串键 + 右值），语义同 `Set(const String&, JsonValue&&)`。

- 参数 `key`：以 NUL 结尾的键名，不可为 null。
- 参数 `value`：右值；移动后变为 null。
- 说明：必须单独给出：否则 `obj.Set("k", JsonValue(...))` 在 `Set(const char*, const JsonValue&)` 与 `Set(const String&, JsonValue&&)` 之间二义（字面量转 String 与 右值绑定各占一项，代价相同）。
#### `JsonValue::Set`（方法）

```cpp
void Set(const char* key, const JsonValue& value)
```

以 C 字符串为键设置成员，语义同 `Set(const String&, ...)`。

- 参数 `key`：以 NUL 结尾的键名，不可为 null。
- 参数 `value`：写入的值，按拷贝保存。
#### `JsonValue::Remove`（方法）

```cpp
bool Remove(const char* key)
```

按键删除对象成员。

- 参数 `key`：以 NUL 结尾的待删键名，可为 null。
- 返回：删除成功为 true；非 Object、null 键或键不存在时为 false。
#### `JsonValue::Members`（方法）

```cpp
const ObjectStorage& Members() const
```

对象的成员列表（键按插入顺序）

- 返回：Object 的成员常量引用；非 Object 或空容器时返回静态空列表。
#### `JsonValue::ToText`（方法）

```cpp
String ToText(bool pretty = false, int indentWidth = 2) const
```

把当前值序列化为 JSON 文本。

- 参数 `pretty`：为 true 时按缩进美化输出，false 为紧凑形式。
- 参数 `indentWidth`：每级缩进的空格数，仅 `pretty` 为 true 时生效，默认 2。
- 返回：JSON 文本；NaN/Infinity 写为 null，浮点用 %.17g 保证可无损往返。
#### `JsonValue::TryParse`（方法）

```cpp
static bool TryParse(const char* text, JsonValue& output, String* errorMessage = nullptr, bool allowDuplicateProperties = true)
```

按 JSON 语法解析文本，失败不抛异常。

- 参数 `text`：以 NUL 结尾的 JSON 文本，可为 null（解析失败）。
- 参数 `output`：输出：成功时写入解析结果，失败时保持不变。
- 参数 `errorMessage`：可选：失败时写入含字符偏移量的错误描述。
- 参数 `allowDuplicateProperties`：为 true 允许重复键（后者覆盖前者），为 false 时重复键导致解析失败。
- 返回：解析成功为 true；语法错误、嵌套过深或严格模式下的重复键为 false。
- 说明：手写递归下降，深度上限 256 防止栈溢出；不读系统时区与区域设置。
#### `JsonValue::TryParse`（方法）

```cpp
static bool TryParse(const String& text, JsonValue& output, String* errorMessage = nullptr, bool allowDuplicateProperties = true)
```

按 JSON 语法解析 `String`，语义同 C 字符串重载。

- 参数 `text`：待解析文本；不要求 NUL 结尾，内部先拷入连续缓冲。
- 参数 `output`：输出：成功时写入解析结果，失败时保持不变。
- 参数 `errorMessage`：可选：失败时写入含偏移量的错误描述。
- 参数 `allowDuplicateProperties`：为 true 允许重复键，为 false 时重复键视为错误。
- 返回：解析成功为 true，否则为 false。
#### `JsonValue::EscapeWidthTable`（方法）

```cpp
static const UInt8* EscapeWidthTable() noexcept
```

返回 256 项转义长度表（不含首尾引号）。

- 返回：表指针：普通字节为 1，需转义字节为 2 或 6。
#### `JsonValue::EscapedLength`（方法）

```cpp
static SizeType EscapedLength(StringView text, bool quoted = true) noexcept
```

计算 JSON 字符串转义后所需字节数。

- 参数 `text`：原始文本。
- 参数 `quoted`：是否计入首尾双引号。
- 返回：精确字节数。
#### `JsonValue::AppendEscaped`（方法）

```cpp
static void AppendEscaped(StringView text, String& output, bool quoted = true)
```

把 JSON 转义结果追加到已有 String，一次预留精确容量。

- 参数 `text`：原始文本。
- 参数 `output`：目标字符串（写入已有前缀之后）。
- 参数 `quoted`：是否写入首尾双引号。
#### `JsonValue::Escape`（方法）

```cpp
static String Escape(StringView text, bool quoted = true)
```

转义为独立 JSON 字符串。

- 参数 `text`：原始文本。
- 参数 `quoted`：是否包含首尾双引号。
- 返回：转义后的字符串。
#### `JsonParser`（类型）

```cpp
class JsonParser {
```

类型 `JsonParser`：职责与用法见下列公开成员。

#### `JsonParser::JsonParser`（方法）

```cpp
explicit JsonParser(const char* text, bool allowDuplicates = true) noexcept : cursor(text) , begin(text) , depth(0) , allowDuplicateProperties(allowDuplicates)
```

用待解析文本构造解析器。

- 参数 `text`：以 NUL 结尾的 JSON 文本，可为 null（`Run` 时失败）。
- 参数 `allowDuplicates`：为 false 时对象中的重复键报错；默认 true 允许后者覆盖前者。
#### `JsonParser::Run`（方法）

```cpp
bool Run(JsonValue& output)
```

执行解析，要求整个文本恰为一个 JSON 值且不含尾随字符。

- 参数 `output`：输出：成功时写入解析结果，失败时不变。
- 返回：解析成功为 true；null 输入、语法错误或尾随字符为 false。
#### `JsonParser::Error`（方法）

```cpp
const String& Error() const noexcept
```

返回首个错误的描述（含字符偏移量）。

- 返回：错误描述的常量引用；无错误时为空串。
#### `TryParse`（方法）

```cpp
inline bool JsonValue::TryParse(const char* text, JsonValue& output, String* errorMessage, bool allowDuplicateProperties)
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `output`：输入参数 `output`。
- 参数 `errorMessage`：输入参数 `errorMessage`。
- 参数 `allowDuplicateProperties`：输入参数 `allowDuplicateProperties`。
- 返回：操作结果。
#### `TryParse`（方法）

```cpp
inline bool JsonValue::TryParse(const String& text, JsonValue& output, String* errorMessage, bool allowDuplicateProperties)
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `output`：输入参数 `output`。
- 参数 `errorMessage`：输入参数 `errorMessage`。
- 参数 `allowDuplicateProperties`：输入参数 `allowDuplicateProperties`。
- 返回：操作结果。
## ASL/Serialization/JsonConverter.h

#### `ToJson`（方法）

```cpp
JsonValue ToJson(const T& object)
```

执行 `ToJson` 定义的操作；具体语义见实现。

- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `FromJson`（方法）

```cpp
bool FromJson(const JsonValue& json, T& object)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter {
```

类型 `JsonConverter`：职责与用法见下列公开成员。

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = false
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter`（类型）

```cpp
struct JsonConverter<JsonValue> {
```

JsonValue 自身：直接透传

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const JsonValue& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, JsonValue& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter<Time::DateTime> {
```

日期时间：ISO 8601 文本

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const Time::DateTime& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, Time::DateTime& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter<Time::TimeSpan> {
```

时间间隔：".NET 风格" 文本（[-][d.]hh:mm:ss[.fffffff]）

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const Time::TimeSpan& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, Time::TimeSpan& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter<Runtime::Guid> {
```

GUID：标准 "D" 格式文本

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const Runtime::Guid& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, Runtime::Guid& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter<Collections::List<T>> {
```

顺序容器：JSON 数组

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const Collections::List<T>& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, Collections::List<T>& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter<Collections::LinkedList<T>> {
```

类型 `JsonConverter`：职责与用法见下列公开成员。

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const Collections::LinkedList<T>& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, Collections::LinkedList<T>& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter<Collections::Dictionary<String, T>> {
```

字符串键字典：JSON 对象

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const Collections::Dictionary<String, T>& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, Collections::Dictionary<String, T>& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonConverter`（类型）

```cpp
struct JsonConverter<Optional<T>> {
```

可空值：Null 或实际值

#### `JsonConverter::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `JsonConverter::ToJson`（方法）

```cpp
static JsonValue ToJson(const Optional<T>& value)
```

提供 `ToJson` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonConverter::FromJson`（方法）

```cpp
static bool FromJson(const JsonValue& json, Optional<T>& value)
```

从输入构造或解析出 `FromJson` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryParseTimeSpan`（方法）

```cpp
inline bool TryParseTimeSpan(const String& text, Time::TimeSpan& value)
```

解析 TimeSpan 文本：[-][d.]hh:mm:ss[.fffffff]

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FromJson`（方法）

```cpp
inline bool JsonConverter<Time::TimeSpan>::FromJson(const JsonValue& json, Time::TimeSpan& value)
```

函数 `FromJson`：按参数完成对应操作。

- 参数 `json`：输入参数 `json`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `FieldCodec`（类型）

```cpp
struct FieldCodec<Time::DateTime> {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = false
```

保存 `IsJson` 的状态；类型与取值范围见声明。

#### `FieldCodec::Encode`（方法）

```cpp
static String Encode(const Time::DateTime& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Time::DateTime& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec`（类型）

```cpp
struct FieldCodec<Time::TimeSpan> {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = false
```

保存 `IsJson` 的状态；类型与取值范围见声明。

#### `FieldCodec::Encode`（方法）

```cpp
static String Encode(const Time::TimeSpan& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Time::TimeSpan& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec`（类型）

```cpp
struct FieldCodec<Runtime::Guid> {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = false
```

保存 `IsJson` 的状态；类型与取值范围见声明。

#### `FieldCodec::Encode`（方法）

```cpp
static String Encode(const Runtime::Guid& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Runtime::Guid& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec`（类型）

```cpp
struct FieldCodec<Collections::List<T>> {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = true
```

保存 `IsJson` 的状态；类型与取值范围见声明。

#### `FieldCodec::Encode`（方法）

```cpp
static String Encode(const Collections::List<T>& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Collections::List<T>& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec`（类型）

```cpp
struct FieldCodec<Collections::LinkedList<T>> {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = true
```

保存 `IsJson` 的状态；类型与取值范围见声明。

#### `FieldCodec::Encode`（方法）

```cpp
static String Encode(const Collections::LinkedList<T>& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Collections::LinkedList<T>& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec`（类型）

```cpp
struct FieldCodec<Collections::Dictionary<String, T>> {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = true
```

保存 `IsJson` 的状态；类型与取值范围见声明。

#### `FieldCodec::Encode`（方法）

```cpp
static String Encode(const Collections::Dictionary<String, T>& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Collections::Dictionary<String, T>& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec`（类型）

```cpp
struct FieldCodec<Optional<T>> {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = true
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = true
```

保存 `IsJson` 的状态；类型与取值范围见声明。

#### `FieldCodec::Encode`（方法）

```cpp
static String Encode(const Optional<T>& value)
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldCodec::Decode`（方法）

```cpp
static bool Decode(const String& text, Optional<T>& value)
```

提供 `Decode` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Serialization/JsonDocument.h

#### `JsonValueKind`（类型）

```cpp
enum class JsonValueKind : UInt8 {
```

类型 `JsonValueKind`：职责与用法见下列公开成员。

#### `Undefined`（枚举值）

```cpp
Undefined = 0
```

枚举值 `Undefined`。

#### `Object`（枚举值）

```cpp
Object = 1
```

枚举值 `Object`。

#### `Array`（枚举值）

```cpp
Array = 2
```

枚举值 `Array`。

#### `String`（枚举值）

```cpp
String = 3
```

枚举值 `String`。

#### `Number`（枚举值）

```cpp
Number = 4
```

枚举值 `Number`。

#### `True`（枚举值）

```cpp
True = 5
```

枚举值 `True`。

#### `False`（枚举值）

```cpp
False = 6
```

枚举值 `False`。

#### `Null`（枚举值）

```cpp
Null = 7
```

枚举值 `Null`。

#### `JsonCommentHandling`（类型）

```cpp
enum class JsonCommentHandling : UInt8 {
```

类型 `JsonCommentHandling`：职责与用法见下列公开成员。

#### `Disallow`（枚举值）

```cpp
Disallow = 0
```

枚举值 `Disallow`。

#### `Skip`（枚举值）

```cpp
Skip = 1
```

枚举值 `Skip`。

#### `Allow`（枚举值）

```cpp
Allow = 2
```

枚举值 `Allow`。

#### `JsonDocumentOptions`（类型）

```cpp
class JsonDocumentOptions {
```

类型 `JsonDocumentOptions`：职责与用法见下列公开成员。

#### `JsonDocumentOptions::AllowTrailingCommas`（字段）

```cpp
bool AllowTrailingCommas
```

保存 `AllowTrailingCommas` 的状态；类型与取值范围见声明。

#### `JsonDocumentOptions::AllowDuplicateProperties`（字段）

```cpp
bool AllowDuplicateProperties
```

.NET 10：false 时重复属性直接抛错

#### `JsonDocumentOptions::CommentHandling`（字段）

```cpp
JsonCommentHandling CommentHandling
```

保存 `CommentHandling` 的状态；类型与取值范围见声明。

#### `JsonDocumentOptions::MaxDepth`（字段）

```cpp
Int32 MaxDepth
```

保存 `MaxDepth` 的状态；类型与取值范围见声明。

#### `JsonDocumentOptions::JsonDocumentOptions`（方法）

```cpp
JsonDocumentOptions() noexcept : AllowTrailingCommas(false) , AllowDuplicateProperties(true) , CommentHandling(JsonCommentHandling::Disallow) , MaxDepth(64)
```

提供 `JsonDocumentOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `value`（字段）

```cpp
const JsonValue* value
```

保存 `value` 的状态；类型与取值范围见声明。

#### `JsonDocument`（字段）

```cpp
friend class JsonDocument
```

字段 `JsonDocument`：保存所属类型的状态。

#### `JsonElement`（方法）

```cpp
explicit JsonElement(const JsonValue* source) noexcept : value(source)
```

提供 `JsonElement` 相关的功能；具体语义见实现。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonElement`（方法）

```cpp
JsonElement() noexcept : value(nullptr)
```

提供 `JsonElement` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ValueKind`（方法）

```cpp
JsonValueKind ValueKind() const noexcept
```

提供 `ValueKind` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsString`（方法）

```cpp
bool IsString() const noexcept
```

判断 `IsString` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsNumber`（方法）

```cpp
bool IsNumber() const noexcept
```

判断 `IsNumber` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsObject`（方法）

```cpp
bool IsObject() const noexcept
```

判断 `IsObject` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsArray`（方法）

```cpp
bool IsArray() const noexcept
```

判断 `IsArray` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GetBoolean`（方法）

```cpp
bool GetBoolean() const noexcept
```

获取 `GetBoolean` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `GetString`（方法）

```cpp
String GetString() const
```

获取 `GetString` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `GetInt64`（方法）

```cpp
Int64 GetInt64() const noexcept
```

获取 `GetInt64` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `GetInt32`（方法）

```cpp
Int32 GetInt32() const noexcept
```

获取 `GetInt32` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `GetUInt64`（方法）

```cpp
UInt64 GetUInt64() const noexcept
```

获取 `GetUInt64` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `GetDouble`（方法）

```cpp
double GetDouble() const noexcept
```

获取 `GetDouble` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `GetArrayLength`（方法）

```cpp
SizeType GetArrayLength() const noexcept
```

获取 `GetArrayLength` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `operator`（方法）

```cpp
JsonElement operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `EnumerateArray`（方法）

```cpp
Collections::List<JsonElement> EnumerateArray() const
```

提供 `EnumerateArray` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TryGetProperty`（方法）

```cpp
bool TryGetProperty(const String& name, JsonElement& result) const
```

尝试完成 `TryGetProperty` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `operator`（方法）

```cpp
JsonElement operator[](const String& name) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `TryGetProperty`（方法）

```cpp
bool TryGetProperty(const char* name, JsonElement& result) const
```

尝试完成 `TryGetProperty` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `EnumerateObject`（方法）

```cpp
Collections::List<JsonProperty> EnumerateObject() const
```

提供 `EnumerateObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GetRawText`（方法）

```cpp
String GetRawText() const
```

原始 JSON 文本（紧凑输出）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToValue`（方法）

```cpp
JsonValue ToValue() const
```

拷贝成独立的 JsonValue（脱离文档生命周期）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Raw`（方法）

```cpp
const JsonValue* Raw() const noexcept
```

提供 `Raw` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonProperty`（类型）

```cpp
struct JsonProperty {
```

对象的成员：名称 + 值视图

#### `JsonProperty::Name`（字段）

```cpp
String Name
```

保存 `Name` 的状态；类型与取值范围见声明。

#### `JsonProperty::Value`（字段）

```cpp
JsonElement Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `EnumerateObject`（方法）

```cpp
inline Collections::List<JsonProperty> JsonElement::EnumerateObject() const
```

函数 `EnumerateObject`：按参数完成对应操作。

- 返回：操作结果。
#### `JsonDocument`（类型）

```cpp
class JsonDocument final {
```

类型 `JsonDocument`：职责与用法见下列公开成员。

#### `JsonDocument::JsonDocument`（方法）

```cpp
JsonDocument() noexcept
```

提供 `JsonDocument` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonDocument::JsonDocument`（方法）

```cpp
JsonDocument(const JsonDocument&)
```

构造 `JsonDocument`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const JsonDocument&`。
#### `JsonDocument::operator`（方法）

```cpp
JsonDocument& operator=(const JsonDocument&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `JsonDocument::JsonDocument`（方法）

```cpp
JsonDocument(JsonDocument&&) noexcept
```

构造 `JsonDocument`：按参数初始化实例。

- 参数 `arg1`：输入参数 `JsonDocument&&`。
#### `JsonDocument::operator`（方法）

```cpp
JsonDocument& operator=(JsonDocument&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `JsonDocument::Parse`（方法）

```cpp
static JsonDocument Parse(const String& text, const JsonDocumentOptions& options = JsonDocumentOptions())
```

解析失败时抛出 JsonException（FormatException 的派生类）

#### `JsonDocument::TryParse`（方法）

```cpp
static bool TryParse(const String& text, JsonDocument& output, const JsonDocumentOptions& options = JsonDocumentOptions(), String* errorMessage = nullptr)
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `output`：输入参数 `output`。
- 参数 `options`：输入参数 `options`。
- 参数 `errorMessage`：输入参数 `errorMessage`。
- 返回：操作结果。
#### `JsonDocument::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断 `IsValid` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonDocument::RootElement`（方法）

```cpp
JsonElement RootElement() const
```

提供 `RootElement` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonDocument::Dispose`（方法）

```cpp
void Dispose() noexcept
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNamingPolicy`（类型）

```cpp
class JsonNamingPolicy {
```

类型 `JsonNamingPolicy`：职责与用法见下列公开成员。

#### `JsonNamingPolicy::~JsonNamingPolicy`（方法）

```cpp
virtual ~JsonNamingPolicy()
```

提供 `~JsonNamingPolicy` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNamingPolicy::ConvertName`（方法）

```cpp
virtual String ConvertName(const String& name) const
```

提供 `ConvertName` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNamingPolicy::CamelCase`（方法）

```cpp
static const JsonNamingPolicy& CamelCase()
```

提供 `CamelCase` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNamingPolicy::SnakeCaseLower`（方法）

```cpp
static const JsonNamingPolicy& SnakeCaseLower()
```

提供 `SnakeCaseLower` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNamingPolicy::SnakeCaseUpper`（方法）

```cpp
static const JsonNamingPolicy& SnakeCaseUpper()
```

提供 `SnakeCaseUpper` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNamingPolicy::KebabCaseLower`（方法）

```cpp
static const JsonNamingPolicy& KebabCaseLower()
```

提供 `KebabCaseLower` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNamingPolicy::KebabCaseUpper`（方法）

```cpp
static const JsonNamingPolicy& KebabCaseUpper()
```

提供 `KebabCaseUpper` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConvertCase`（方法）

```cpp
inline String ConvertCase(const String& name, char separator, bool upper)
```

把 PascalCase / camelCase 拆成词；分隔符由参数决定

- 参数 `name`：名称标识。
- 参数 `separator`：分隔符。
- 参数 `upper`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CamelCase`（方法）

```cpp
inline const JsonNamingPolicy& JsonNamingPolicy::CamelCase()
```

函数 `CamelCase`：按参数完成对应操作。

- 返回：操作结果。
#### `SnakeCaseLower`（方法）

```cpp
inline const JsonNamingPolicy& JsonNamingPolicy::SnakeCaseLower()
```

函数 `SnakeCaseLower`：按参数完成对应操作。

- 返回：操作结果。
#### `SnakeCaseUpper`（方法）

```cpp
inline const JsonNamingPolicy& JsonNamingPolicy::SnakeCaseUpper()
```

函数 `SnakeCaseUpper`：按参数完成对应操作。

- 返回：操作结果。
#### `KebabCaseLower`（方法）

```cpp
inline const JsonNamingPolicy& JsonNamingPolicy::KebabCaseLower()
```

函数 `KebabCaseLower`：按参数完成对应操作。

- 返回：操作结果。
#### `KebabCaseUpper`（方法）

```cpp
inline const JsonNamingPolicy& JsonNamingPolicy::KebabCaseUpper()
```

函数 `KebabCaseUpper`：按参数完成对应操作。

- 返回：操作结果。
#### `JsonSerializerOptions`（类型）

```cpp
class JsonSerializerOptions {
```

类型 `JsonSerializerOptions`：职责与用法见下列公开成员。

#### `JsonSerializerOptions::PropertyNamingPolicy`（字段）

```cpp
const JsonNamingPolicy* PropertyNamingPolicy
```

保存 `PropertyNamingPolicy` 的状态；类型与取值范围见声明。

#### `JsonSerializerOptions::WriteIndented`（字段）

```cpp
bool WriteIndented
```

保存 `WriteIndented` 的状态；类型与取值范围见声明。

#### `JsonSerializerOptions::AllowDuplicateProperties`（字段）

```cpp
bool AllowDuplicateProperties
```

保存 `AllowDuplicateProperties` 的状态；类型与取值范围见声明。

#### `JsonSerializerOptions::JsonSerializerOptions`（方法）

```cpp
JsonSerializerOptions() noexcept : PropertyNamingPolicy(nullptr) , WriteIndented(false) , AllowDuplicateProperties(true)
```

提供 `JsonSerializerOptions` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonSerializerOptions::Strict`（方法）

```cpp
static JsonSerializerOptions Strict() noexcept
```

.NET 10 的 Strict 预设：重复属性视为错误

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonSerializer`（类型）

```cpp
class JsonSerializer final {
```

类型 `JsonSerializer`：职责与用法见下列公开成员。

#### `JsonSerializer::Serialize`（方法）

```cpp
static String Serialize(const T& value, const JsonSerializerOptions& options = JsonSerializerOptions())
```

函数 `Serialize`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `JsonSerializer::TryDeserialize`（方法）

```cpp
static bool TryDeserialize(const String& text, T& value, const JsonSerializerOptions& options = JsonSerializerOptions(), String* errorMessage = nullptr)
```

函数 `TryDeserialize`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `value`：输入参数 `value`。
- 参数 `options`：输入参数 `options`。
- 参数 `errorMessage`：输入参数 `errorMessage`。
- 返回：操作结果。
#### `JsonSerializer::Deserialize`（方法）

```cpp
static T Deserialize(const String& text, const JsonSerializerOptions& options = JsonSerializerOptions())
```

便捷版本：失败返回默认构造的 T

## ASL/Serialization/JsonEscapeKernels.h

#### `JsonEscapeKernels`（类型）

```cpp
class JsonEscapeKernels final {
```

JSON 字符串转义内核工具。

#### `JsonEscapeKernels::JsonEscapeKernels`（方法）

```cpp
JsonEscapeKernels()
```

静态类，禁止实例化。

#### `JsonEscapeKernels::NeedsEscape`（方法）

```cpp
static bool NeedsEscape(StringView text) noexcept
```

判断文本是否需要 JSON 转义。

- 参数 `text`：输入文本。
- 返回：需要转义返回 true。
#### `JsonEscapeKernels::EscapedSize`（方法）

```cpp
static SizeType EscapedSize(StringView text) noexcept
```

计算 JSON 转义后的字节长度。

- 参数 `text`：输入文本。
- 返回：输出长度。
#### `JsonEscapeKernels::Escape`（方法）

```cpp
static SizeType Escape(StringView text, String& output)
```

把文本转义为 JSON 字符串内容（不含外层引号）。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `JsonEscapeKernels::Unescape`（方法）

```cpp
static bool Unescape(StringView text, String& output)
```

反转义 JSON 字符串内容（不含外层引号）。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：转义序列合法返回 true。
#### `JsonEscapeKernels::EscapeToBuffer`（方法）

```cpp
static SizeType EscapeToBuffer(StringView text, char* output, SizeType capacity)
```

转义到固定缓冲区（不写结尾零）。

- 参数 `text`：输入文本。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：输出容量。
- 返回：写入字节数；容量不足返回 0。
## ASL/Serialization/JsonEscapeLite.h

#### `JsonEscapeLite`（类型）

```cpp
class JsonEscapeLite final {
```

JSON 字符串转义。

#### `JsonEscapeLite::JsonEscapeLite`（方法）

```cpp
JsonEscapeLite()
```

静态类，禁止实例化。

#### `JsonEscapeLite::Apply`（方法）

```cpp
static String Apply(StringView text) noexcept
```

转义双引号、反斜杠与控制字符为标准 JSON 字符串文本（不含外侧引号）。

- 参数 `text`：输入文本。
- 返回：转义后的文本。
#### `JsonEscapeLite::EscapedLength`（方法）

```cpp
static SizeType EscapedLength(StringView text) noexcept
```

计算转义后长度（不构造结果）。

- 参数 `text`：输入文本。
- 返回：转义后字符数。
#### `JsonEscapeLite::NeedsEscape`（方法）

```cpp
static bool NeedsEscape(StringView text) noexcept
```

判定文本是否含需要转义的字符。

- 参数 `text`：输入文本。
- 返回：需要转义返回 true。
#### `JsonEscapeLite::Quote`（方法）

```cpp
static String Quote(StringView text) noexcept
```

转义并包裹外侧双引号。

- 参数 `text`：输入文本。
- 返回：完整 JSON 字符串字面量。
## ASL/Serialization/JsonNumberSpan.h

#### `JsonNumberSpan`（类型）

```cpp
class JsonNumberSpan final {
```

JSON 数字片段解析。

#### `JsonNumberSpan::JsonNumberSpan`（方法）

```cpp
JsonNumberSpan()
```

静态类，禁止实例化。

#### `JsonNumberSpan::Scan`（方法）

```cpp
static SizeType Scan(StringView text, SizeType start) noexcept
```

扫描 JSON 数字片段（含负号、小数与指数），返回字符数。

- 参数 `text`：输入文本。
- 参数 `start`：起始位置。
- 返回：消费字符数；非法返回 0。
#### `JsonNumberSpan::Content`（方法）

```cpp
static StringView Content(StringView text, SizeType start) noexcept
```

返回数字片段视图。

- 参数 `text`：输入文本。
- 参数 `start`：起始位置。
- 返回：数字视图；非法返回空视图。
#### `JsonNumberSpan::IsNumber`（方法）

```cpp
static bool IsNumber(StringView text) noexcept
```

判定整个视图是否为合法 JSON 数字。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
#### `JsonNumberSpan::CountNumbers`（方法）

```cpp
static SizeType CountNumbers(StringView text) noexcept
```

统计文本中数字片段个数（按空白或分隔符切分候选）。

- 参数 `text`：输入文本。
- 返回：数字个数。
## ASL/Serialization/JsonPatch.h

#### `JsonPatchOperation`（类型）

```cpp
struct JsonPatchOperation final {
```

一条 JSON Patch 操作（RFC 6902 的 operation object）。

#### `JsonPatchOperation::Op`（字段）

```cpp
String Op
```

操作名：add / remove / replace / move / copy / test。

#### `JsonPatchOperation::Path`（字段）

```cpp
String Path
```

目标位置（JSON Pointer），如 "/a/0/b"；空串表示整个文档。

#### `JsonPatchOperation::From`（字段）

```cpp
String From
```

来源位置，仅 move / copy 使用（空串表示整个文档）。

#### `JsonPatchOperation::Value`（字段）

```cpp
JsonValue Value
```

操作值，add / replace / test 使用；JSON null 也是合法值。

#### `PointerTokens`（别名）

```cpp
using PointerTokens = Collections::List<String>
```

指针分词结果，每段已做 ~0 / ~1 反转义。

#### `MaxSignedValue`（字段）

```cpp
inline constexpr UInt64 MaxSignedValue = 0x7FFFFFFFFFFFFFFFULL
```

64 位有符号整数上限，用于无符号 / 有符号混比。

#### `Tokenize`（方法）

```cpp
inline bool Tokenize(const String& pointer, PointerTokens& tokens, String& error)
```

把 RFC 6901 指针切分成已反转义的段。

- 参数 `pointer`：指针文本（"" 表示根）。
- 参数 `tokens`：分词输出，函数开头清空。
- 参数 `error`：失败原因输出。
- 返回：格式合法时 true。
#### `ParseIndex`（方法）

```cpp
inline bool ParseIndex(const String& token, SizeType& index) noexcept
```

解析数组下标段（RFC 6901：禁止前导零，且不允许溢出）。

- 参数 `token`：段文本。
- 参数 `index`：下标输出。
- 返回：是合法下标时 true。
#### `Resolve`（方法）

```cpp
inline const JsonValue* Resolve(const JsonValue& root, const PointerTokens& tokens)
```

按指针定位到子值。

- 参数 `root`：根值。
- 参数 `tokens`：指针分词。
- 返回：命中时返回指向文档内部的值，否则 nullptr。
- 说明：返回的指针在文档被修改后可能失效，调用方需自行控制生命周期。
#### `IntegersEqual`（方法）

```cpp
inline bool IntegersEqual(const JsonValue& left, const JsonValue& right) noexcept
```

两个整数是否数值相等（区分有符号 / 无符号，避免位模式误判）。

- 参数 `left`：值 A。
- 参数 `right`：值 B。
- 返回：相等时 true。
#### `IntegerEqualsDouble`（方法）

```cpp
inline bool IntegerEqualsDouble(const JsonValue& integerValue, double other) noexcept
```

整数与浮点数是否数值相等（按数值而非按 double 近似）。

- 参数 `integerValue`：整数一侧。
- 参数 `other`：浮点一侧。
- 返回：相等时 true。
#### `NumbersEqual`（方法）

```cpp
inline bool NumbersEqual(const JsonValue& left, const JsonValue& right) noexcept
```

两个数字是否数值相等。

- 参数 `left`：值 A。
- 参数 `right`：值 B。
- 返回：相等时 true。
#### `DeepEqual`（方法）

```cpp
inline bool DeepEqual(const JsonValue& left, const JsonValue& right)
```

语义深比较：对象键序无关、数组有序、数字按数值比较。

- 参数 `left`：值 A。
- 参数 `right`：值 B。
- 返回：深度相等时 true。
#### `InsertArrayElement`（方法）

```cpp
inline bool InsertArrayElement(JsonValue& array, SizeType index, const JsonValue& value, String& error)
```

在数组指定位置插入元素（重建数组：JsonValue 未暴露原位插入）。

- 参数 `array`：目标数组。
- 参数 `index`：插入位置，允许等于长度（追加）。
- 参数 `value`：待插入值。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `RemoveArrayElement`（方法）

```cpp
inline bool RemoveArrayElement(JsonValue& array, SizeType index, String& error)
```

删除数组指定下标（重建数组）。

- 参数 `array`：目标数组。
- 参数 `index`：待删除下标（调用方保证合法）。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `AddMember`（方法）

```cpp
inline bool AddMember(JsonValue& parent, const String& token, const JsonValue& value, String& error)
```

在父节点的最后一段上执行 add。

- 参数 `parent`：父值（对象或数组）。
- 参数 `token`：最后一段。
- 参数 `value`：待插入值。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `RemoveMember`（方法）

```cpp
inline bool RemoveMember(JsonValue& parent, const String& token, String& error)
```

在父节点的最后一段上执行 remove。

- 参数 `parent`：父值（对象或数组）。
- 参数 `token`：最后一段。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `ReplaceMember`（方法）

```cpp
inline bool ReplaceMember(JsonValue& parent, const String& token, const JsonValue& value, String& error)
```

在父节点的最后一段上执行 replace（目标必须存在）。

- 参数 `parent`：父值（对象或数组）。
- 参数 `token`：最后一段。
- 参数 `value`：新值。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `DescendToParent`（方法）

```cpp
inline bool DescendToParent(JsonValue& node, const PointerTokens& tokens, SizeType depth, SizeType stopDepth, LeafOperation& leaf, String& error)
```

下钻到目标位置的**父节点**，再交给 leaf 处理最后一段。

- 参数 `node`：当前节点。
- 参数 `tokens`：指针分词。
- 参数 `depth`：当前已消费的段数。
- 参数 `stopDepth`：父节点所在的深度（tokens.Count() - 1）。
- 参数 `leaf`：最后一段的处理动作。
- 参数 `error`：失败原因输出。
- 类型参数 `LeafOperation`：形如 bool(JsonValue&) 的可调用对象。
- 返回：成功时 true。
- 说明：JsonValue 只暴露了 const 的对象成员视图，没有可写的成员引用； 这里用"拷贝子值 → 递归 → 成功后写回"的方式下钻，代价是每层一次 深拷贝（路径长度通常很小），换来的是完全不依赖 const_cast。 失败时上层不会写回，因此半成品只留在临时副本里。
#### `AddAt`（方法）

```cpp
inline bool AddAt(JsonValue& document, const PointerTokens& tokens, const JsonValue& value, String& error)
```

在文档的指定位置执行 add。

- 参数 `document`：文档（就地修改）。
- 参数 `tokens`：目标指针分词。
- 参数 `value`：待插入值。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `RemoveAt`（方法）

```cpp
inline bool RemoveAt(JsonValue& document, const PointerTokens& tokens, String& error)
```

在文档的指定位置执行 remove。

- 参数 `document`：文档（就地修改）。
- 参数 `tokens`：目标指针分词。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `ReplaceAt`（方法）

```cpp
inline bool ReplaceAt(JsonValue& document, const PointerTokens& tokens, const JsonValue& value, String& error)
```

在文档的指定位置执行 replace。

- 参数 `document`：文档（就地修改）。
- 参数 `tokens`：目标指针分词。
- 参数 `value`：新值。
- 参数 `error`：失败原因输出。
- 返回：成功时 true。
#### `TokensEqual`（方法）

```cpp
inline bool TokensEqual(const PointerTokens& left, const PointerTokens& right)
```

两个分词序列是否完全相同。

- 参数 `left`：序列 A。
- 参数 `right`：序列 B。
- 返回：相同（含都为空）时 true。
#### `IsProperPrefix`（方法）

```cpp
inline bool IsProperPrefix(const PointerTokens& prefix, const PointerTokens& path)
```

prefix 是否为 path 的真前缀（按段比较，不受转义写法影响）。

- 参数 `prefix`：候选前缀。
- 参数 `path`：完整路径。
- 返回：是严格前缀时 true。
#### `JsonPatchApplier`（类型）

```cpp
class JsonPatchApplier final {
```

RFC 6902 JSON Patch：解析与原子应用。

#### `JsonPatchApplier::TryParse`（方法）

```cpp
static bool TryParse(const JsonValue& patchArray, Collections::List<JsonPatchOperation>& operations, String& error)
```

解析 patch 数组（必须是 JSON 数组），逐条校验并填充 operations。

- 参数 `patchArray`：已解析的 patch 文档。
- 参数 `operations`：操作输出；失败时清空。
- 参数 `error`：失败原因输出（成功时为空）。
- 返回：全部合法时 true。
#### `JsonPatchApplier::Apply`（方法）

```cpp
static bool Apply(JsonValue& document, const Collections::List<JsonPatchOperation>& operations, String& error)
```

应用补丁；任一操作失败时 document 保持调用前状态（全部或全不）。

- 参数 `document`：目标文档（就地修改）。
- 参数 `operations`：已解析的操作序列。
- 参数 `error`：失败原因输出（含失败下标，成功时为空）。
- 返回：全部成功时 true。
- 说明：实现上先把整篇文档深拷贝到 working，在 working 上逐条执行，全部 成功后才 document = working。代价是一次 O(document) 的深拷贝； 换来的好处是失败路径无需回滚逻辑，也不会留下半改状态。
#### `JsonPatchApplier::Apply`（方法）

```cpp
static bool Apply(const JsonValue& document, const JsonValue& patchArray, JsonValue& result, String& error)
```

便捷入口：解析 patch 数组并应用到 document，结果写入 result。

- 参数 `document`：原始文档（不修改）。
- 参数 `patchArray`：已解析的 patch 文档。
- 参数 `result`：结果输出；失败时与 document 相同。
- 参数 `error`：失败原因输出（成功时为空）。
- 返回：成功时 true。
## ASL/Serialization/JsonPathLite.h

#### `JsonPathLite`（类型）

```cpp
class JsonPathLite final {
```

JSONPath 子集求值器。

#### `JsonPathLite::JsonPathLite`（方法）

```cpp
JsonPathLite()
```

构造 `JsonPathLite`：按参数初始化实例。

#### `JsonPathLite::TryGetInteger`（方法）

```cpp
static bool TryGetInteger(StringView document, StringView path, Int64& output)
```

按路径取整数。

- 参数 `document`：JSON 文本。
- 参数 `path`：路径（如 $.a.b[0]）。
- 参数 `output`：输出整数。
- 返回：路径存在且为整数返回 true。
## ASL/Serialization/JsonPathTok.h

#### `JsonPathTok`（类型）

```cpp
class JsonPathTok final {
```

JSONPath 简化路径分段工具。

#### `JsonPathTok::JsonPathTok`（方法）

```cpp
JsonPathTok()
```

静态类，禁止实例化。

#### `JsonPathTok::Split`（方法）

```cpp
static SizeType Split(StringView path, StringView* output, SizeType capacity)
```

拆分以 $ 开头的简化 JSONPath 为段。

- 参数 `path`：输入路径。
- 参数 `output`：输出段数组。
- 参数 `capacity`：容量。
- 返回：段数，非法或容量不足返回 0。
#### `JsonPathTok::QuoteKey`（方法）

```cpp
static SizeType QuoteKey(StringView key, String& output)
```

把键名加单引号（简化首选点表示）。

- 参数 `key`：键名。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `JsonPathTok::IsSimpleKey`（方法）

```cpp
static bool IsSimpleKey(StringView key) noexcept
```

键是否只含字母数字下划线。

- 参数 `key`：键名。
- 返回：合法返回 true。
## ASL/Serialization/JsonPointerEscape.h

#### `JsonPointerEscape`（类型）

```cpp
class JsonPointerEscape final {
```

JSON Pointer 转义与分段工具内核。

#### `JsonPointerEscape::JsonPointerEscape`（方法）

```cpp
JsonPointerEscape()
```

静态类，禁止实例化。

#### `JsonPointerEscape::Escape`（方法）

```cpp
static SizeType Escape(StringView token, String& output)
```

按 RFC 6901 转义 ~ 与 /。

- 参数 `token`：输入令牌。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `JsonPointerEscape::Unescape`（方法）

```cpp
static SizeType Unescape(StringView token, String& output)
```

还原 JSON Pointer 转义序列。

- 参数 `token`：输入令牌。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数，非法转义返回 0。
#### `JsonPointerEscape::SplitTokens`（方法）

```cpp
static SizeType SplitTokens(StringView pointer, String* tokens, SizeType capacity)
```

拆分以 / 开头的 JSON Pointer 令牌。

- 参数 `pointer`：输入指针。
- 参数 `tokens`：输出令牌数组。
- 参数 `capacity`：输出容量。
- 返回：令牌数，格式非法返回 0。
## ASL/Serialization/JsonScan.h

#### `JsonScan`（类型）

```cpp
class JsonScan final {
```

JSON 只读扫描器。

#### `JsonScan::JsonScan`（方法）

```cpp
JsonScan()
```

静态类，禁止实例化。

#### `JsonScan::SkipWhitespace`（方法）

```cpp
static void SkipWhitespace(StringView text, SizeType& position) noexcept
```

跳过空白（空格、制表、回车、换行）。

- 参数 `text`：文本。
- 参数 `position`：游标。
#### `JsonScan::SkipValue`（方法）

```cpp
static bool SkipValue(StringView text, SizeType& position, Int32 maxDepth = 64) noexcept
```

跳过一个完整的 JSON 值。

- 参数 `text`：文本。
- 参数 `position`：游标（成功时停在值之后）。
- 参数 `maxDepth`：最大嵌套深度。
- 返回：成功返回 true；失败时游标不变。
#### `JsonScan::IsValidValue`（方法）

```cpp
static bool IsValidValue(StringView text) noexcept
```

校验整段文本是否恰好是一个 JSON 值。

- 参数 `text`：文本。
- 返回：合法返回 true。
#### `JsonScan::TryReadString`（方法）

```cpp
static bool TryReadString(StringView text, SizeType& position, String& value) noexcept
```

解码一个 JSON 字符串（调用时游标须指向引号）。

- 参数 `text`：文本。
- 参数 `position`：游标（成功时停在闭引号之后）。
- 参数 `value`：输出解码结果。
- 返回：成功返回 true；失败时游标与输出不变。
#### `JsonScan::CountArrayElements`（方法）

```cpp
static SizeType CountArrayElements(StringView text) noexcept
```

统计顶层数组的元素个数。

- 参数 `text`：数组文本。
- 返回：元素个数；非法输入返回 InvalidIndex。
## ASL/Serialization/JsonSchema.h

#### `SchemaError`（类型）

```cpp
struct SchemaError final {
```

一条校验错误。

#### `SchemaError::InstancePath`（字段）

```cpp
String InstancePath
```

实例中的位置（JSON Pointer，如 `/items/0/name`）。

#### `SchemaError::Keyword`（字段）

```cpp
String Keyword
```

触发错误的关键字（如 `type`、`required`）。

#### `SchemaError::Message`（字段）

```cpp
String Message
```

人类可读的说明。

#### `SchemaValidationResult`（类型）

```cpp
struct SchemaValidationResult final {
```

校验结果。

#### `SchemaValidationResult::Errors`（字段）

```cpp
Collections::List<SchemaError> Errors
```

错误列表；为空表示校验通过。

#### `SchemaValidationResult::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否通过。

- 返回：没有错误时 true。
#### `SchemaValidationResult::Count`（方法）

```cpp
SizeType Count() const noexcept
```

错误条数。

- 返回：Errors 的长度。
#### `JsonSchema`（类型）

```cpp
class JsonSchema final {
```

JSON Schema 校验器。

#### `JsonSchema::MaxErrors`（字段）

```cpp
static constexpr SizeType MaxErrors = 64
```

校验时的错误上限，超过后不再继续收集。

#### `JsonSchema::MaxRefDepth`（字段）

```cpp
static constexpr Int32 MaxRefDepth = 64
```

$ref 嵌套深度上限（防御自引用死循环）。

#### `JsonSchema::JsonSchema`（方法）

```cpp
JsonSchema() noexcept
```

构造空校验器（尚未编译）。

#### `JsonSchema::TryCompile`（方法）

```cpp
static bool TryCompile(const String& schemaText, JsonSchema& schema, String* errorMessage = nullptr)
```

解析 schema 文本。

- 参数 `schemaText`：schema 的 JSON 文本。
- 参数 `schema`：输出。
- 参数 `errorMessage`：可选输出：解析失败的原因。
- 返回：成功时 true。
#### `JsonSchema::IsReady`（方法）

```cpp
bool IsReady() const noexcept
```

是否已成功编译。

- 返回：编译过时 true。
#### `JsonSchema::Validate`（方法）

```cpp
SchemaValidationResult Validate(const String& instanceText) const
```

校验一个 JSON 文本。

- 参数 `instanceText`：待校验的 JSON 文本。
- 返回：校验结果；实例本身不是合法 JSON 时返回一条 json 错误。
#### `JsonSchema::ValidateElement`（方法）

```cpp
SchemaValidationResult ValidateElement(const JsonElement& instance) const
```

校验一个已解析的 JSON 元素。

- 参数 `instance`：实例值。
- 返回：校验结果。
#### `ValidateNode`（方法）

```cpp
inline void JsonSchema::ValidateNode(const JsonElement& instance, const JsonElement& schema, const String& path, Int32 depth, SchemaValidationResult& result) const
```

函数 `ValidateNode`：按参数完成对应操作。

- 参数 `instance`：输入参数 `instance`。
- 参数 `schema`：输入参数 `schema`。
- 参数 `path`：输入参数 `path`。
- 参数 `depth`：输入参数 `depth`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
## ASL/Serialization/JsonSerializer.h

#### `PackField`（方法）

```cpp
inline JsonValue PackField(const Reflection::FieldInfo& field, const void* pointer)
```

把一个字段的值装箱成 JsonValue

- 参数 `field`：其类型与用途由方法签名决定。
- 参数 `pointer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnpackField`（方法）

```cpp
inline bool UnpackField(const Reflection::FieldInfo& field, void* pointer, const JsonValue& value)
```

把 JsonValue 写回字段；类型不匹配时保持原值并返回 false

- 参数 `field`：其类型与用途由方法签名决定。
- 参数 `pointer`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `PackObject`（方法）

```cpp
inline JsonValue PackObject(const void* instance, const Reflection::TypeInfo& info)
```

结构体 -> JSON 对象（递归）

- 参数 `instance`：其类型与用途由方法签名决定。
- 参数 `info`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnpackObject`（方法）

```cpp
inline bool UnpackObject(const JsonValue& json, void* instance, const Reflection::TypeInfo& info)
```

JSON 对象 -> 结构体（递归），按字段名匹配

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `instance`：其类型与用途由方法签名决定。
- 参数 `info`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToJson`（方法）

```cpp
inline JsonValue ToJson(const T& object)
```

任意类型 -> JsonValue * 标量与 String 直接装箱 * 已登记的结构体按字段递归 * 其它类型（未登记）返回 null

- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FromJson`（方法）

```cpp
inline bool FromJson(const JsonValue& json, T& object)
```

JsonValue -> 任意类型；失败返回 false（对象保持原值）

- 参数 `json`：其类型与用途由方法签名决定。
- 参数 `object`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToJsonText`（方法）

```cpp
inline String ToJsonText(const T& object, bool pretty = false)
```

结构体 -> JSON 文本

- 参数 `object`：其类型与用途由方法签名决定。
- 参数 `pretty`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Serialization/JsonStringSpan.h

#### `JsonStringSpan`（类型）

```cpp
class JsonStringSpan final {
```

JSON 字符串片段解析。

#### `JsonStringSpan::JsonStringSpan`（方法）

```cpp
JsonStringSpan()
```

静态类，禁止实例化。

#### `JsonStringSpan::Scan`（方法）

```cpp
static SizeType Scan(StringView text, SizeType start, SizeType& length) noexcept
```

从 start 处的双引号开始扫描 JSON 字符串，输出内容长度（不含引号）。

- 参数 `text`：输入文本。
- 参数 `start`：起始引号位置。
- 参数 `length`：输出内容长度。
- 返回：消费的总字符数（含两侧引号）；失败返回 0。
#### `JsonStringSpan::Content`（方法）

```cpp
static StringView Content(StringView text, SizeType start) noexcept
```

返回字符串字面量的内容视图（不含引号）。

- 参数 `text`：输入文本。
- 参数 `start`：起始引号位置。
- 返回：内容视图；失败返回空视图。
#### `JsonStringSpan::CountLiterals`（方法）

```cpp
static SizeType CountLiterals(StringView text) noexcept
```

粗略统计完整双引号字面量个数（不校验上下文）。

- 参数 `text`：输入文本。
- 返回：字面量个数。
#### `JsonStringSpan::IsQuoted`（方法）

```cpp
static bool IsQuoted(StringView text) noexcept
```

判定整个视图是否为一个完整字符串字面量。

- 参数 `text`：输入文本。
- 返回：完整字面量返回 true。
## ASL/Serialization/JsonTokenKernels.h

#### `JsonTokenKernels`（类型）

```cpp
class JsonTokenKernels final {
```

JSON 词法快速跳过与计数内核内核。

#### `JsonTokenKernels::JsonTokenKernels`（方法）

```cpp
JsonTokenKernels()
```

静态类，禁止实例化。

#### `JsonTokenKernels::SkipString`（方法）

```cpp
static bool SkipString(StringView text, SizeType& pos) noexcept
```

跳过一个带引号 JSON 字符串。

- 参数 `text`：输入文本。
- 参数 `pos`：输入输出位置。
- 返回：格式合法返回 true。
#### `JsonTokenKernels::SkipValue`（方法）

```cpp
static bool SkipValue(StringView text, SizeType& pos, SizeType maxDepth = 64) noexcept
```

跳过一个完整 JSON 值（含嵌套数组/对象）。

- 参数 `text`：输入文本。
- 参数 `pos`：输入输出位置。
- 参数 `maxDepth`：最大嵌套深度。
- 返回：成功返回 true。
#### `JsonTokenKernels::CountTopValues`（方法）

```cpp
static SizeType CountTopValues(StringView text) noexcept
```

统计顶层 JSON 值数量（数组元素或对象成员值）。

- 参数 `text`：输入文本。
- 返回：值数量，语法错误返回 0。
## ASL/Serialization/JsonUnescape.h

#### `JsonUnescape`（类型）

```cpp
class JsonUnescape final {
```

JSON 字符串内容反转义工具。

#### `JsonUnescape::JsonUnescape`（方法）

```cpp
JsonUnescape()
```

静态类，禁止实例化。

#### `JsonUnescape::Decode`（方法）

```cpp
static bool Decode(StringView input, String& output)
```

反转义 JSON 字符串内容（不包含外层引号）。

- 参数 `input`：转义文本。
- 参数 `output`：输出字符串（先清空；失败时为空）。
- 返回：全部转义合法返回 true。
## ASL/Serialization/JsonUnescapeLite.h

#### `JsonUnescapeLite`（类型）

```cpp
class JsonUnescapeLite final {
```

JSON 字符串反转义。

#### `JsonUnescapeLite::JsonUnescapeLite`（方法）

```cpp
JsonUnescapeLite()
```

静态类，禁止实例化。

#### `JsonUnescapeLite::Apply`（方法）

```cpp
static String Apply(StringView text) noexcept
```

反转义常见 JSON 转义序列（不含外侧引号）。

- 参数 `text`：输入文本。
- 返回：反转义后的文本。
#### `JsonUnescapeLite::UnescapedLength`（方法）

```cpp
static SizeType UnescapedLength(StringView text) noexcept
```

计算反转义后字符数（假定序列合法）。

- 参数 `text`：输入文本。
- 返回：反转义后长度。
#### `JsonUnescapeLite::HasEscape`（方法）

```cpp
static bool HasEscape(StringView text) noexcept
```

判定文本是否含反斜杠转义。

- 参数 `text`：输入文本。
- 返回：包含转义返回 true。
#### `JsonUnescapeLite::Unquote`（方法）

```cpp
static String Unquote(StringView literal) noexcept
```

去掉首尾双引号后反转义。

- 参数 `literal`：完整 JSON 字符串字面量。
- 返回：解码后的文本。
## ASL/Serialization/LengthPrefixedString.h

#### `LengthPrefixedString`（类型）

```cpp
class LengthPrefixedString final {
```

16 位长度前缀字符串编解码工具。

#### `LengthPrefixedString::LengthPrefixedString`（方法）

```cpp
LengthPrefixedString()
```

静态类，禁止实例化。

#### `LengthPrefixedString::Write`（方法）

```cpp
static SizeType Write(StringView value, String& output)
```

写出 2 字节大端长度前缀 + 字符串内容的记录。

- 参数 `value`：字符串内容。
- 参数 `output`：输出缓冲区（追加）。
- 返回：写入字节数；内容超过 65535 字节返回 0。
#### `LengthPrefixedString::TryRead`（方法）

```cpp
static bool TryRead(StringView data, StringView& value)
```

读取一条长度前缀字符串记录。

- 参数 `data`：输入字节视图。
- 参数 `value`：输出字符串视图。
- 返回：记录完整返回 true。
## ASL/Serialization/MsgPackHeadDecode.h

#### `MsgPackHeadDecode`（类型）

```cpp
class MsgPackHeadDecode final {
```

MessagePack 头字节解码工具内核。

#### `MsgPackHeadDecode::MsgPackHeadDecode`（方法）

```cpp
MsgPackHeadDecode()
```

静态类，禁止实例化。

#### `MsgPackHeadDecode::FormatFamily`（方法）

```cpp
static UInt8 FormatFamily(UInt8 head) noexcept
```

提取 MessagePack 格式族高 3 位。

- 参数 `head`：首字节。
- 返回：格式族编号 0..7。
#### `MsgPackHeadDecode::DecodeHead`（方法）

```cpp
static bool DecodeHead(const UInt8* data, SizeType length, UInt8& family, UInt64& value, SizeType& consumed) noexcept
```

解码首字节及随附整数/长度。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `family`：输出格式族。
- 参数 `value`：输出负载值。
- 参数 `consumed`：输出消耗字节数。
- 返回：数据完整返回 true。
## ASL/Serialization/Protobuf.h

#### `WireType`（类型）

```cpp
enum class WireType : UInt8 {
```

线上类型（wire type）。

#### `Varint`（枚举值）

```cpp
Varint = 0
```

Varint（int32/int64/uint32/uint64/sint/bool/enum）。

#### `Fixed64`（枚举值）

```cpp
Fixed64 = 1
```

64 位定长（fixed64/sfixed64/double）。

#### `LengthDelimited`（枚举值）

```cpp
LengthDelimited = 2
```

长度界定（string/bytes/嵌套消息/packed repeated）。

#### `Fixed32`（枚举值）

```cpp
Fixed32 = 5
```

32 位定长（fixed32/sfixed32/float）。

#### `ProtoWriter`（类型）

```cpp
class ProtoWriter final {
```

类型 `ProtoWriter`：职责与用法见下列公开成员。

#### `ProtoWriter::ProtoWriter`（方法）

```cpp
ProtoWriter()
```

构造 `ProtoWriter`：按参数初始化实例。

#### `ProtoWriter::WriteVarint`（方法）

```cpp
static void WriteVarint(Collections::List<Byte>& output, UInt64 value)
```

写 base-128 varint（LEB128）。

- 参数 `output`：输出缓冲。
- 参数 `value`：待写值。
#### `ProtoWriter::WriteTag`（方法）

```cpp
static void WriteTag(Collections::List<Byte>& output, UInt32 fieldNumber, WireType wireType)
```

写字段 tag（`field number << 3 | wire type`）。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号（1 .. 2^29-1）。
- 参数 `wireType`：线上类型。
#### `ProtoWriter::ZigZag32`（方法）

```cpp
static UInt32 ZigZag32(Int32 value) noexcept
```

zigzag32 编码（sint32）。

- 参数 `value`：有符号值。
- 返回：无符号 zigzag 值。
#### `ProtoWriter::ZigZag64`（方法）

```cpp
static UInt64 ZigZag64(Int64 value) noexcept
```

zigzag64 编码（sint64）。

- 参数 `value`：有符号值。
- 返回：无符号 zigzag 值。
#### `ProtoWriter::WriteInt64Field`（方法）

```cpp
static void WriteInt64Field(Collections::List<Byte>& output, UInt32 fieldNumber, Int64 value)
```

写 varint 字段（int32 按规范符号扩展到 64 位）。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：int64 值（int32 传入时调用方自行扩展）。
#### `ProtoWriter::WriteVarintField`（方法）

```cpp
static void WriteVarintField(Collections::List<Byte>& output, UInt32 fieldNumber, UInt64 value)
```

写 uint64 varint 字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：无符号值。
#### `ProtoWriter::WriteSInt32Field`（方法）

```cpp
static void WriteSInt32Field(Collections::List<Byte>& output, UInt32 fieldNumber, Int32 value)
```

写 sint32（zigzag）字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：有符号值。
#### `ProtoWriter::WriteSInt64Field`（方法）

```cpp
static void WriteSInt64Field(Collections::List<Byte>& output, UInt32 fieldNumber, Int64 value)
```

写 sint64（zigzag）字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：有符号值。
#### `ProtoWriter::WriteBoolField`（方法）

```cpp
static void WriteBoolField(Collections::List<Byte>& output, UInt32 fieldNumber, bool value)
```

写 bool 字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：布尔值。
#### `ProtoWriter::WriteFixed32Field`（方法）

```cpp
static void WriteFixed32Field(Collections::List<Byte>& output, UInt32 fieldNumber, UInt32 value)
```

写 fixed32 字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：原始位型（float 可先 memcpy 进来）。
#### `ProtoWriter::WriteFixed64Field`（方法）

```cpp
static void WriteFixed64Field(Collections::List<Byte>& output, UInt32 fieldNumber, UInt64 value)
```

写 fixed64 字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：原始位型（double 可先 memcpy 进来）。
#### `ProtoWriter::WriteFloatField`（方法）

```cpp
static void WriteFloatField(Collections::List<Byte>& output, UInt32 fieldNumber, float value)
```

写 float 字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：浮点值。
#### `ProtoWriter::WriteDoubleField`（方法）

```cpp
static void WriteDoubleField(Collections::List<Byte>& output, UInt32 fieldNumber, double value)
```

写 double 字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `value`：浮点值。
#### `ProtoWriter::WriteLengthDelimitedHeader`（方法）

```cpp
static void WriteLengthDelimitedHeader(Collections::List<Byte>& output, UInt32 fieldNumber, SizeType payloadLength)
```

写长度界定字段头（tag + 长度 varint），载荷由调用方追加。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `payloadLength`：载荷字节数。
#### `ProtoWriter::WriteBytesField`（方法）

```cpp
static void WriteBytesField(Collections::List<Byte>& output, UInt32 fieldNumber, const Byte* data, SizeType length)
```

写 bytes 字段。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `data`：载荷起点。
- 参数 `length`：载荷字节数。
#### `ProtoWriter::WriteStringField`（方法）

```cpp
static void WriteStringField(Collections::List<Byte>& output, UInt32 fieldNumber, const StringView& text)
```

写 string 字段（UTF-8）。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `text`：字符串。
#### `ProtoWriter::WritePackedVarintField`（方法）

```cpp
static void WritePackedVarintField(Collections::List<Byte>& output, UInt32 fieldNumber, const Collections::List<UInt64>& values)
```

写 packed repeated varint 字段（proto3 标量默认）。

- 参数 `output`：输出缓冲。
- 参数 `fieldNumber`：字段号。
- 参数 `values`：标量序列。
#### `ProtoReader`（类型）

```cpp
class ProtoReader final {
```

类型 `ProtoReader`：职责与用法见下列公开成员。

#### `ProtoReader::ProtoReader`（方法）

```cpp
ProtoReader(const Byte* data, SizeType length) noexcept : data(data) , length(length) , position(0)
```

构造读取器（不拷贝数据）。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
#### `ProtoReader::IsEof`（方法）

```cpp
bool IsEof() const noexcept
```

是否已读完。

- 返回：剩余字节数为 0 时 true。
#### `ProtoReader::GetPosition`（方法）

```cpp
SizeType GetPosition() const noexcept
```

当前读取位置。

- 返回：字节偏移。
#### `ProtoReader::TryReadTag`（方法）

```cpp
bool TryReadTag(UInt32& fieldNumber, WireType& wireType)
```

读一个 tag（字段号 + 线上类型）。

- 参数 `fieldNumber`：输出字段号。
- 参数 `wireType`：输出线上类型。
- 返回：是否成功（越界或字段号越界都算失败）。
#### `ProtoReader::TryReadVarint`（方法）

```cpp
bool TryReadVarint(UInt64& value)
```

读 varint。

- 参数 `value`：输出值。
- 返回：是否成功。
#### `ProtoReader::TryReadFixed32`（方法）

```cpp
bool TryReadFixed32(UInt32& value)
```

读 4 字节小端。

- 参数 `value`：输出值。
- 返回：是否成功。
#### `ProtoReader::TryReadFixed64`（方法）

```cpp
bool TryReadFixed64(UInt64& value)
```

读 8 字节小端。

- 参数 `value`：输出值。
- 返回：是否成功。
#### `ProtoReader::TryReadBytes`（方法）

```cpp
bool TryReadBytes(const Byte*& payload, SizeType& payloadLength)
```

读长度界定载荷（返回视图，零拷贝）。

- 参数 `payload`：输出载荷视图。
- 返回：是否成功。
#### `ProtoReader::SkipField`（方法）

```cpp
bool SkipField(WireType wireType)
```

按线上类型跳过一个字段（解析未知字段用）。

- 参数 `wireType`：线上类型。
- 返回：是否成功。
#### `ProtoReader::UnzigZag32`（方法）

```cpp
static Int32 UnzigZag32(UInt32 value) noexcept
```

zigzag32 解码。

- 参数 `value`：无符号 zigzag 值。
- 返回：有符号值。
#### `ProtoReader::UnzigZag64`（方法）

```cpp
static Int64 UnzigZag64(UInt64 value) noexcept
```

zigzag64 解码。

- 参数 `value`：无符号 zigzag 值。
- 返回：有符号值。
#### `ProtoValue`（类型）

```cpp
struct ProtoValue {
```

字段值的通用变体。

#### `ProtoValue::Type`（字段）

```cpp
WireType Type = WireType::Varint
```

线上类型。

#### `ProtoValue::Integer`（字段）

```cpp
UInt64 Integer
```

varint 值（Fixed32/64 存原始位型）。

#### `ProtoValue::Bytes`（字段）

```cpp
Collections::List<Byte> Bytes
```

长度界定载荷（string / bytes / packed）。

#### `ProtoValue::Message`（字段）

```cpp
ProtoMessagePtr Message
```

嵌套消息（Type 为 LengthDelimited 且非空时有效）。

#### `ProtoValue::ProtoValue`（方法）

```cpp
ProtoValue()
```

提供 `ProtoValue` 相关的功能；具体语义见实现。

#### `ProtoField`（类型）

```cpp
struct ProtoField {
```

单个字段的全部出现（proto2 允许 repeated / 非连续出现）。

#### `ProtoField::FieldNumber`（字段）

```cpp
UInt32 FieldNumber
```

字段号。

#### `ProtoField::Values`（字段）

```cpp
Collections::List<ProtoValue> Values
```

按出现顺序排列的值。

#### `ProtoMessage`（类型）

```cpp
class ProtoMessage final {
```

类型 `ProtoMessage`：职责与用法见下列公开成员。

#### `ProtoMessage::MaxDepth`（字段）

```cpp
static constexpr SizeType MaxDepth = 64
```

最大嵌套深度（防构造流撑爆栈）。

#### `ProtoMessage::MaxValuesPerField`（字段）

```cpp
static constexpr SizeType MaxValuesPerField = 1000000
```

单字段重复出现的上限。

#### `ProtoMessage::ProtoMessage`（方法）

```cpp
ProtoMessage()
```

提供 `ProtoMessage` 相关的功能；具体语义见实现。

#### `ProtoMessage::FindOrAddField`（方法）

```cpp
ProtoField* FindOrAddField(UInt32 fieldNumber)
```

按字段号找字段（不存在则追加）。

- 参数 `fieldNumber`：字段号。
- 返回：字段条目指针。
#### `ProtoMessage::FindField`（方法）

```cpp
const ProtoField* FindField(UInt32 fieldNumber) const noexcept
```

按字段号找字段。

- 参数 `fieldNumber`：字段号。
- 返回：字段条目指针；不存在返回 nullptr。
#### `ProtoMessage::AddVarint`（方法）

```cpp
void AddVarint(UInt32 fieldNumber, UInt64 value)
```

追加 varint 值。

- 参数 `fieldNumber`：字段号。
- 参数 `value`：值。
#### `ProtoMessage::AddFixed32`（方法）

```cpp
void AddFixed32(UInt32 fieldNumber, UInt32 bits)
```

追加 32 位定长值。

- 参数 `fieldNumber`：字段号。
- 参数 `bits`：原始位型。
#### `ProtoMessage::AddFixed64`（方法）

```cpp
void AddFixed64(UInt32 fieldNumber, UInt64 bits)
```

追加 64 位定长值。

- 参数 `fieldNumber`：字段号。
- 参数 `bits`：原始位型。
#### `ProtoMessage::AddBytes`（方法）

```cpp
void AddBytes(UInt32 fieldNumber, const Byte* data, SizeType length)
```

追加 bytes 值。

- 参数 `fieldNumber`：字段号。
- 参数 `data`：载荷起点。
- 参数 `length`：载荷字节数。
#### `ProtoMessage::AddString`（方法）

```cpp
void AddString(UInt32 fieldNumber, const StringView& text)
```

追加 string 值。

- 参数 `fieldNumber`：字段号。
- 参数 `text`：UTF-8 文本。
#### `ProtoMessage::AddFloat`（方法）

```cpp
void AddFloat(UInt32 fieldNumber, float value)
```

追加 float 值。

- 参数 `fieldNumber`：字段号。
- 参数 `value`：浮点值。
#### `ProtoMessage::AddDouble`（方法）

```cpp
void AddDouble(UInt32 fieldNumber, double value)
```

追加 double 值。

- 参数 `fieldNumber`：字段号。
- 参数 `value`：浮点值。
#### `ProtoMessage::AddSInt32`（方法）

```cpp
void AddSInt32(UInt32 fieldNumber, Int32 value)
```

追加 sint32（zigzag）值。

- 参数 `fieldNumber`：字段号。
- 参数 `value`：有符号值。
#### `ProtoMessage::AddSInt64`（方法）

```cpp
void AddSInt64(UInt32 fieldNumber, Int64 value)
```

追加 sint64（zigzag）值。

- 参数 `fieldNumber`：字段号。
- 参数 `value`：有符号值。
#### `ProtoMessage::AddMessage`（方法）

```cpp
void AddMessage(UInt32 fieldNumber, ProtoMessagePtr&& message)
```

追加嵌套消息（接管所有权）。

- 参数 `fieldNumber`：字段号。
- 参数 `message`：嵌套消息句柄。
#### `ProtoMessage::FieldCount`（方法）

```cpp
SizeType FieldCount() const noexcept
```

字段条目数量。

- 返回：不同字段号的个数。
#### `ProtoMessage::GetFieldAt`（方法）

```cpp
const ProtoField* GetFieldAt(SizeType index) const noexcept
```

按下标取字段（保持首次出现顺序）。

- 参数 `index`：下标。
- 返回：字段条目指针。
#### `ProtoMessage::ValueCount`（方法）

```cpp
SizeType ValueCount(UInt32 fieldNumber) const noexcept
```

某字段的出现次数。

- 参数 `fieldNumber`：字段号。
- 返回：值个数。
#### `ProtoMessage::TryGetVarint`（方法）

```cpp
bool TryGetVarint(UInt32 fieldNumber, UInt64& value, SizeType occurrence = 0) const noexcept
```

取 varint 值的第 occurrence 次出现。

- 参数 `fieldNumber`：字段号。
- 参数 `value`：输出值。
- 参数 `occurrence`：出现序号（默认 0）。
- 返回：类型匹配且存在时 true。
#### `ProtoMessage::TryGetBytes`（方法）

```cpp
bool TryGetBytes(UInt32 fieldNumber, Collections::List<Byte>& output, SizeType occurrence = 0) const
```

取 bytes 值。

- 参数 `fieldNumber`：字段号。
- 参数 `output`：输出字节。
- 参数 `occurrence`：出现序号。
- 返回：是否成功。
#### `ProtoMessage::TryGetString`（方法）

```cpp
bool TryGetString(UInt32 fieldNumber, String& output, SizeType occurrence = 0) const
```

取 string 值。

- 参数 `fieldNumber`：字段号。
- 参数 `output`：输出文本。
- 参数 `occurrence`：出现序号。
- 返回：是否成功。
#### `ProtoMessage::TryGetMessage`（方法）

```cpp
const ProtoMessage* TryGetMessage(UInt32 fieldNumber, SizeType occurrence = 0) const noexcept
```

取嵌套消息。

- 参数 `fieldNumber`：字段号。
- 参数 `occurrence`：出现序号。
- 返回：消息指针；类型不符或不存在返回 nullptr。
#### `ProtoMessage::Encode`（方法）

```cpp
Collections::List<Byte> Encode() const
```

编码为线上格式字节。

- 返回：编码结果。
#### `ProtoMessage::EncodeTo`（方法）

```cpp
void EncodeTo(Collections::List<Byte>& output) const
```

编码到指定缓冲（嵌套消息复用同一缓冲，减少拷贝）。

- 参数 `output`：输出缓冲。
#### `ProtoMessage::TryDecode`（方法）

```cpp
static bool TryDecode(const Byte* data, SizeType length, ProtoMessage& output)
```

从线上格式解码。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 参数 `output`：输出消息；失败时不修改。
- 返回：格式非法 / 超深度时 false。
#### `ProtoMessage::TryDecode`（方法）

```cpp
static bool TryDecode(const Byte* data, SizeType length, ProtoMessagePtr& restored)
```

从线上格式解码到新消息。

- 参数 `data`：数据起点。
- 参数 `length`：数据字节数。
- 参数 `restored`：输出消息句柄；失败时不修改。
- 返回：是否成功。
#### `ProtoPacked`（类型）

```cpp
class ProtoPacked final {
```

类型 `ProtoPacked`：职责与用法见下列公开成员。

#### `ProtoPacked::ProtoPacked`（方法）

```cpp
ProtoPacked()
```

构造 `ProtoPacked`：按参数初始化实例。

#### `ProtoPacked::TryReadVarints`（方法）

```cpp
static bool TryReadVarints(const Byte* payload, SizeType length, Collections::List<UInt64>& values)
```

把 packed varint 载荷拆成标量序列。

- 参数 `payload`：载荷起点。
- 参数 `length`：载荷字节数。
- 参数 `values`：输出标量序列。
- 返回：是否成功。
#### `ProtoPacked::TryReadFixed32s`（方法）

```cpp
static bool TryReadFixed32s(const Byte* payload, SizeType length, Collections::List<UInt32>& values)
```

把 packed fixed32 载荷拆成标量序列。

- 参数 `payload`：载荷起点。
- 参数 `length`：载荷字节数。
- 参数 `values`：输出标量序列。
- 返回：长度为 4 的倍数时 true。
#### `ProtoPacked::TryReadFixed64s`（方法）

```cpp
static bool TryReadFixed64s(const Byte* payload, SizeType length, Collections::List<UInt64>& values)
```

把 packed fixed64 载荷拆成标量序列。

- 参数 `payload`：载荷起点。
- 参数 `length`：载荷字节数。
- 参数 `values`：输出标量序列。
- 返回：长度为 8 的倍数时 true。
## ASL/Serialization/QuotedPrintableCodec.h

#### `QuotedPrintableCodec`（类型）

```cpp
class QuotedPrintableCodec final {
```

Quoted-Printable 编解码工具。

#### `QuotedPrintableCodec::QuotedPrintableCodec`（方法）

```cpp
QuotedPrintableCodec()
```

静态类，禁止实例化。

#### `QuotedPrintableCodec::NeedsEncoding`（方法）

```cpp
static bool NeedsEncoding(StringView text) noexcept
```

判断文本是否包含需要转义的字节。

- 参数 `text`：输入文本。
- 返回：需要编码返回 true。
#### `QuotedPrintableCodec::Encode`（方法）

```cpp
static SizeType Encode(StringView input, String& output)
```

把文本编码为 Quoted-Printable（含软换行）。

- 参数 `input`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `QuotedPrintableCodec::Decode`（方法）

```cpp
static bool Decode(StringView input, String& output)
```

解码 Quoted-Printable 文本。

- 参数 `input`：编码文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：合法返回 true；失败清空。
#### `QuotedPrintableCodec::EncodedBound`（方法）

```cpp
static SizeType EncodedBound(SizeType length) noexcept
```

估算编码后最大字节数。

- 参数 `length`：输入字节数。
- 返回：上界字节数。
## ASL/Serialization/QuotedStringList.h

#### `QuotedStringList`（类型）

```cpp
class QuotedStringList final {
```

引号字符串列表编解码工具。

#### `QuotedStringList::QuotedStringList`（方法）

```cpp
QuotedStringList()
```

静态类，禁止实例化。

#### `QuotedStringList::Join`（方法）

```cpp
static SizeType Join(const StringView* items, SizeType count, String& output, char delimiter = ',')
```

拼接为逗号分隔的带引号列表。

- 参数 `items`：字符串数组。
- 参数 `count`：元素个数。
- 参数 `output`：输出字符串（先清空）。
- 参数 `delimiter`：分隔符。
- 返回：输出字节数。
#### `QuotedStringList::Split`（方法）

```cpp
static bool Split(StringView text, Collections::List<String>& output, char delimiter = ',')
```

解析带引号列表。

- 参数 `text`：输入文本。
- 参数 `output`：输出列表（先清空；失败为空）。
- 参数 `delimiter`：分隔符。
- 返回：格式合法返回 true。
## ASL/Serialization/Serialization.h

#### `BinaryRecord`（类型）

```cpp
class BinaryRecord final {
```

长度前缀二进制记录与字段解析工具。

#### `BinaryRecord::BinaryRecord`（方法）

```cpp
BinaryRecord()
```

静态类，禁止实例化。

#### `BinaryRecord::BuildFrame`（方法）

```cpp
static SizeType BuildFrame(StringView payload, String& output)
```

写出一条 [UInt32 长度][负载] 记录。

- 参数 `payload`：负载视图。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数（4 + 负载长度）。
#### `BinaryRecord::SkipRecord`（方法）

```cpp
static bool SkipRecord(const UInt8* data, SizeType length, SizeType& offset, SizeType& payloadLength) noexcept
```

跳过当前完整记录帧。

- 参数 `data`：字节流。
- 参数 `length`：可用字节数。
- 参数 `offset`：读写偏移，成功时推进到下一帧。
- 参数 `payloadLength`：成功时写入负载长度。
- 返回：头部与负载均完整返回 true；否则返回 false 且不改输出。
#### `BinaryRecord::CountRecords`（方法）

```cpp
static SizeType CountRecords(const UInt8* data, SizeType length) noexcept
```

统计从开头连续可解析的完整帧数。

- 参数 `data`：字节流。
- 参数 `length`：可用字节数。
- 返回：完整帧数量。
#### `BinaryRecord::ReadField`（方法）

```cpp
static bool ReadField(const UInt8* payload, SizeType payloadLength, SizeType& offset, StringView& field) noexcept
```

从记录负载中读取一个 UInt16 长度前缀字段。

- 参数 `payload`：负载字节。
- 参数 `payloadLength`：负载长度。
- 参数 `offset`：读写偏移，成功时推进到下一字段。
- 参数 `field`：成功时写入字段视图。
- 返回：头部与字段完整返回 true；否则返回 false 且不改输出。
#### `HexDumpOps`（类型）

```cpp
class HexDumpOps final {
```

缓冲区十六进制转储格式化工具。

#### `HexDumpOps::HexDumpOps`（方法）

```cpp
HexDumpOps()
```

静态类，禁止实例化。

#### `HexDumpOps::Format`（方法）

```cpp
static String Format(StringView data, SizeType width = 16, UInt32 baseOffset = 0)
```

把字节缓冲格式化为多行十六进制转储文本。

- 参数 `data`：字节缓冲。
- 参数 `width`：每行字节数，有效范围 1..32；0 按 16 处理。
- 参数 `baseOffset`：首行偏移地址（按 8 位十六进制输出）。
- 返回：转储文本；空输入返回空串。
#### `HexDumpOps::AppendFormatted`（方法）

```cpp
static void AppendFormatted(StringView data, String& output, SizeType width = 16, UInt32 baseOffset = 0)
```

把转储文本追加到目标字符串。

- 参数 `data`：字节缓冲。
- 参数 `output`：追加目标。
- 参数 `width`：每行字节数，0 按 16 处理。
- 参数 `baseOffset`：首行偏移。
#### `JsonNumber`（类型）

```cpp
class JsonNumber final {
```

JSON 数字解析与整数格式化快速路径。

#### `JsonNumber::JsonNumber`（方法）

```cpp
JsonNumber()
```

静态类，禁止实例化。

#### `JsonNumber::Parse`（方法）

```cpp
static bool Parse(StringView text, double& value) noexcept
```

按 JSON 数字文法解析为 double。

- 参数 `text`：候选数字文本（整串必须完全匹配）。
- 参数 `value`：成功时写入结果；失败保持不变。
- 返回：文法合法且未上溢返回 true；非法、空白、前导零或上溢返回 false。
#### `JsonNumber::ParseInt64`（方法）

```cpp
static bool ParseInt64(StringView text, Int64& value) noexcept
```

按 JSON 整数文法解析为 64 位有符号整数（不接受小数点与指数）。

- 参数 `text`：候选整数文本。
- 参数 `value`：成功时写入结果；失败保持不变。
- 返回：合法且未溢出返回 true。
#### `JsonNumber::AppendInt64`（方法）

```cpp
static void AppendInt64(Int64 value, String& output)
```

把十进制整数追加到目标字符串（无区域设置、无格式化开销）。

- 参数 `value`：有符号整数。
- 参数 `output`：追加目标。
#### `JsonNumber::FormatInt64`（方法）

```cpp
static String FormatInt64(Int64 value)
```

格式化为独立十进制字符串。

- 参数 `value`：有符号整数。
- 返回：十进制文本。
#### `JsonPointerOps`（类型）

```cpp
class JsonPointerOps final {
```

JSON Pointer 转义、分段与数组下标解析工具。

#### `JsonPointerOps::JsonPointerOps`（方法）

```cpp
JsonPointerOps()
```

静态类，禁止实例化。

#### `JsonPointerOps::EscapeToken`（方法）

```cpp
static SizeType EscapeToken(StringView token, String& output)
```

把单个引用令牌转义为 JSON Pointer 片段。

- 参数 `token`：原始键名。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：转义后长度。
#### `JsonPointerOps::UnescapeToken`（方法）

```cpp
static bool UnescapeToken(StringView token, String& output)
```

还原 JSON Pointer 令牌中的 ~0 与 ~1 转义。

- 参数 `token`：已转义令牌。
- 参数 `output`：输出字符串，先清空后写入；非法输入保持不变。
- 返回：成功返回 true；~ 后不是 0 或 1 返回 false。
#### `JsonPointerOps::IsValid`（方法）

```cpp
static bool IsValid(StringView pointer) noexcept
```

校验整条 JSON Pointer 的语法。

- 参数 `pointer`：指针文本；空串表示整个文档。
- 返回：空串或以 / 开头且转义合法返回 true。
#### `JsonPointerOps::CountTokens`（方法）

```cpp
static SizeType CountTokens(StringView pointer) noexcept
```

统计 JSON Pointer 中的令牌个数。

- 参数 `pointer`：指针文本。
- 返回：令牌个数；空指针返回 0，非法指针也返回 0。
#### `JsonPointerOps::GetToken`（方法）

```cpp
static bool GetToken(StringView pointer, SizeType index, StringView& rawToken) noexcept
```

按序号提取指针中的原始（未反转义）令牌视图。

- 参数 `pointer`：指针文本。
- 参数 `index`：令牌序号，从 0 开始。
- 参数 `rawToken`：成功时写入原始令牌视图。
- 返回：存在该令牌返回 true；空指针或越界返回 false。
#### `JsonPointerOps::ArrayIndex`（方法）

```cpp
static bool ArrayIndex(StringView rawToken, SizeType& index) noexcept
```

把数组令牌解析为非负下标（禁止前导零）。

- 参数 `rawToken`：未反转义的令牌，如 "0" 或 "12"。
- 参数 `index`：成功时写入下标。
- 返回：合法返回 true；空串、负号、前导零、非数字或溢出返回 false。
#### `JsonValidate`（类型）

```cpp
class JsonValidate final {
```

严格 JSON 语法校验工具。

#### `JsonValidate::JsonValidate`（方法）

```cpp
JsonValidate()
```

静态类，禁止实例化。

#### `JsonValidate::Validate`（方法）

```cpp
static bool Validate(StringView text) noexcept
```

校验文本是否为完整合法的 JSON 值（允许首尾空白）。

- 参数 `text`：待校验文本。
- 返回：合法返回 true；空文本或存在尾随内容返回 false。
#### `JsonValidate::ValidateNumber`（方法）

```cpp
static bool ValidateNumber(StringView text) noexcept
```

校验文本是否为单个合法 JSON 数字（不含首尾空白）。

- 参数 `text`：数字文本。
- 返回：符合 JSON number 文法返回 true。
#### `Leb128Ops`（类型）

```cpp
class Leb128Ops final {
```

LEB128 变长整数编码与解码工具。

#### `Leb128Ops::Leb128Ops`（方法）

```cpp
Leb128Ops()
```

静态类，禁止实例化。

#### `Leb128Ops::EncodedLengthUInt`（方法）

```cpp
static SizeType EncodedLengthUInt(UInt64 value) noexcept
```

计算无符号 LEB128 编码字节数。

- 参数 `value`：无符号值。
- 返回：1..10 字节。
#### `Leb128Ops::EncodedLengthInt`（方法）

```cpp
static SizeType EncodedLengthInt(Int64 value) noexcept
```

计算有符号 LEB128 编码字节数。

- 参数 `value`：有符号值。
- 返回：1..10 字节。
#### `Leb128Ops::EncodeUInt`（方法）

```cpp
static SizeType EncodeUInt(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

把无符号整数编码为 LEB128。

- 参数 `value`：待编码值。
- 参数 `output`：输出字节缓冲。
- 参数 `capacity`：输出缓冲容量。
- 返回：写入字节数；空指针或容量不足返回 0 且不写缓冲。
#### `Leb128Ops::DecodeUInt`（方法）

```cpp
static bool DecodeUInt(const UInt8* data, SizeType length, UInt64& value, SizeType& consumed) noexcept
```

解码无符号 LEB128。

- 参数 `data`：输入字节。
- 参数 `length`：输入字节数。
- 参数 `value`：成功时写入解码值。
- 参数 `consumed`：成功时写入消耗字节数。
- 返回：成功返回 true；截断或溢出返回 false 且不改输出。
#### `Leb128Ops::EncodeInt`（方法）

```cpp
static SizeType EncodeInt(Int64 value, UInt8* output, SizeType capacity) noexcept
```

把有符号整数编码为 SLEB128。

- 参数 `value`：待编码值。
- 参数 `output`：输出字节缓冲。
- 参数 `capacity`：输出缓冲容量。
- 返回：写入字节数；空指针或容量不足返回 0 且不写缓冲。
#### `Leb128Ops::DecodeInt`（方法）

```cpp
static bool DecodeInt(const UInt8* data, SizeType length, Int64& value, SizeType& consumed) noexcept
```

解码有符号 SLEB128。

- 参数 `data`：输入字节。
- 参数 `length`：输入字节数。
- 参数 `value`：成功时写入解码值。
- 参数 `consumed`：成功时写入消耗字节数。
- 返回：成功返回 true；截断或格式非法返回 false 且不改输出。
#### `Varint`（类型）

```cpp
class Varint final {
```

无符号 LEB128（proto2/proto3 varint）快速路径。

#### `Varint::Varint`（方法）

```cpp
Varint()
```

静态类，禁止实例化。

#### `Varint::EncodedLength`（方法）

```cpp
static SizeType EncodedLength(UInt64 value) noexcept
```

计算无符号整数的 varint 字节数。

- 参数 `value`：64 位无符号值。
- 返回：字节数，范围 1..10。
#### `Varint::Append`（方法）

```cpp
static SizeType Append(UInt64 value, String& output)
```

把 varint 追加到字节字符串（精确预留一次）。

- 参数 `value`：待编码值。
- 参数 `output`：字节输出（可已有前缀）。
- 返回：追加的字节数。
#### `Varint::Encode`（方法）

```cpp
static String Encode(UInt64 value)
```

编码为独立字节串。

- 参数 `value`：待编码值。
- 返回：varint 字节串。
#### `Varint::TryDecode`（方法）

```cpp
static bool TryDecode(StringView input, SizeType& offset, UInt64& output) noexcept
```

从偏移处解码一个 varint，并报告消费的字节数。

- 参数 `input`：字节输入。
- 参数 `offset`：起始偏移；成功时推进到下一个字节。
- 参数 `output`：成功时写入解码值，失败保持不变。
- 返回：成功返回 true；截断、超过 10 字节或第 10 字节溢出返回 false。
#### `Varint::TryDecodeAll`（方法）

```cpp
static bool TryDecodeAll(StringView input, UInt64& output) noexcept
```

要求整个输入恰好是一个合法 varint。

- 参数 `input`：字节输入。
- 参数 `output`：成功时写入解码值，失败保持不变。
- 返回：整串合法返回 true。
#### `Varint::ZigZagEncode`（方法）

```cpp
static UInt64 ZigZagEncode(Int64 value) noexcept
```

ZigZag 有符号编码（将小负数映射为小无符号数）。

- 参数 `value`：有符号值。
- 返回：无符号 ZigZag 值。
#### `Varint::ZigZagDecode`（方法）

```cpp
static Int64 ZigZagDecode(UInt64 value) noexcept
```

ZigZag 解码。

- 参数 `value`：无符号 ZigZag 值。
- 返回：原始有符号值。
#### `HexParse`（类型）

```cpp
class HexParse final {
```

十六进制文本解析。

- 说明：半字节用区间比较直接换算（数字 / 大写 / 小写三段），不需要 256 项表； 解析前先校验长度与字符集，失败时不写输出。
#### `HexParse::HexParse`（方法）

```cpp
HexParse()
```

静态类，禁止实例化。

#### `HexParse::Nibble`（方法）

```cpp
static Int32 Nibble(char ch) noexcept
```

单个十六进制字符转半字节。

- 参数 `ch`：字符。
- 返回：0-15；非法返回 -1。
#### `HexParse::IsHex`（方法）

```cpp
static bool IsHex(StringView text) noexcept
```

判断是否全为十六进制字符。

- 参数 `text`：文本。
- 返回：合法返回 true（空串视为合法）。
#### `HexParse::Parse`（方法）

```cpp
static SizeType Parse(StringView text, Byte* output, SizeType capacity) noexcept
```

解析为字节数组。

- 参数 `text`：十六进制文本。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：容量（字节）。
- 返回：写入字节数；奇数长度或容量不足返回 0。
#### `HexParse::ParseUInt32`（方法）

```cpp
static bool ParseUInt32(StringView text, UInt32& value) noexcept
```

解析 32 位无符号整数。

- 参数 `text`：十六进制文本。
- 参数 `value`：输出值。
- 返回：成功返回 true。
#### `VarintZigZag`（类型）

```cpp
class VarintZigZag final {
```

有符号整数的 zigzag + LEB128 编解码。

- 说明：zigzag 把小的负数映射到小的无符号数（-1→1、1→2）， 之后接 LEB128 即可让"接近零"的有符号值只占一个字节。
#### `VarintZigZag::VarintZigZag`（方法）

```cpp
VarintZigZag()
```

静态类，禁止实例化。

#### `VarintZigZag::ZigZagEncode`（方法）

```cpp
static UInt64 ZigZagEncode(Int64 value) noexcept
```

zigzag 编码。

- 参数 `value`：有符号值。
- 返回：无符号编码。
#### `VarintZigZag::ZigZagDecode`（方法）

```cpp
static Int64 ZigZagDecode(UInt64 value) noexcept
```

zigzag 解码。

- 参数 `value`：无符号编码。
- 返回：有符号值。
#### `VarintZigZag::Write`（方法）

```cpp
static SizeType Write(Int64 value, Byte* output, SizeType capacity) noexcept
```

编码有符号值到缓冲。

- 参数 `value`：有符号值。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：容量。
- 返回：写入字节数；容量不足返回 0。
#### `VarintZigZag::Read`（方法）

```cpp
static SizeType Read(const Byte* input, SizeType count, Int64& value) noexcept
```

从缓冲解码有符号值。

- 参数 `input`：输入缓冲。
- 参数 `count`：可用字节数。
- 参数 `value`：输出有符号值。
- 返回：消耗字节数；非法返回 0。
#### `VarintZigZag::SizeOf`（方法）

```cpp
static SizeType SizeOf(Int64 value) noexcept
```

编码后的字节数。

- 参数 `value`：有符号值。
- 返回：1-10。
## ASL/Serialization/Sleb128RoundTrip.h

#### `Sleb128RoundTrip`（类型）

```cpp
class Sleb128RoundTrip final {
```

有符号 LEB128 往返。

#### `Sleb128RoundTrip::Sleb128RoundTrip`（方法）

```cpp
Sleb128RoundTrip()
```

静态类，禁止实例化。

#### `Sleb128RoundTrip::Encode`（方法）

```cpp
static SizeType Encode(Int64 value, UInt8* output, SizeType capacity) noexcept
```

把整数编码为 LEB128 字节流。

- 参数 `value`：输入整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `Sleb128RoundTrip::Decode`（方法）

```cpp
static SizeType Decode(const UInt8* data, SizeType length, Int64& value) noexcept
```

解码 LEB128 字节流。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出整数。
- 返回：消费字节数；失败返回 0。
#### `Sleb128RoundTrip::RoundTrip`（方法）

```cpp
static bool RoundTrip(Int64 value) noexcept
```

验证编解码往返一致性（使用栈缓冲）。

- 参数 `value`：输入整数。
- 返回：往返一致返回 true。
#### `Sleb128RoundTrip::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(Int64 value) noexcept
```

计算编码后字节数。

- 参数 `value`：输入整数。
- 返回：字节数。
## ASL/Serialization/TlvEncode.h

#### `TlvEncode`（类型）

```cpp
class TlvEncode final {
```

单字节长度 TLV 编解码工具。

#### `TlvEncode::TlvEncode`（方法）

```cpp
TlvEncode()
```

静态类，禁止实例化。

#### `TlvEncode::Write`（方法）

```cpp
static SizeType Write(UInt8 tag, StringView value, String& output)
```

写入 tag + 单字节长度 + 值的 TLV 记录。

- 参数 `tag`：标签字节。
- 参数 `value`：值文本。
- 参数 `output`：输出字符串（追加）。
- 返回：写入的字节数；值超过 255 字节返回 0。
#### `TlvEncode::TryRead`（方法）

```cpp
static bool TryRead(StringView data, UInt8& tag, StringView& value)
```

从缓冲区读取一条 TLV 记录。

- 参数 `data`：输入字节视图。
- 参数 `tag`：输出标签字节。
- 参数 `value`：输出值视图。
- 返回：记录完整返回 true。
## ASL/Serialization/TlvLengthCodec.h

#### `TlvLengthCodec`（类型）

```cpp
class TlvLengthCodec final {
```

BER/DER 长度字段编解码工具内核。

#### `TlvLengthCodec::TlvLengthCodec`（方法）

```cpp
TlvLengthCodec()
```

静态类，禁止实例化。

#### `TlvLengthCodec::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(SizeType length) noexcept
```

计算 DER 长度字段字节数。

- 参数 `length`：内容长度。
- 返回：长度字段字节数。
#### `TlvLengthCodec::Encode`（方法）

```cpp
static SizeType Encode(SizeType length, UInt8* output) noexcept
```

编码 DER 长度字段。

- 参数 `length`：内容长度。
- 参数 `output`：输出缓冲（至少 9 字节）。
- 返回：写入字节数，不支持返回 0。
#### `TlvLengthCodec::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType length, SizeType& value, SizeType& consumed) noexcept
```

解码 DER 长度字段（拒绝非最短编码）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出内容长度。
- 参数 `consumed`：输出消耗字节数。
- 返回：合法返回 true。
## ASL/Serialization/UInt16BigEndian.h

#### `UInt16BigEndian`（类型）

```cpp
class UInt16BigEndian final {
```

16 位大端字节读写工具。

#### `UInt16BigEndian::UInt16BigEndian`（方法）

```cpp
UInt16BigEndian()
```

静态类，禁止实例化。

#### `UInt16BigEndian::Read`（方法）

```cpp
static UInt16 Read(const UInt8* data)
```

从大端字节序读取 16 位无符号整数。

- 参数 `data`：至少 2 字节的输入缓冲区。
- 返回：读取到的整数。
#### `UInt16BigEndian::Write`（方法）

```cpp
static SizeType Write(UInt16 value, UInt8* data)
```

把 16 位无符号整数按大端字节序写出。

- 参数 `value`：待写出的值。
- 参数 `data`：至少 2 字节的输出缓冲区。
- 返回：写出的字节数，固定为 2。
## ASL/Serialization/UInt32BigEndian.h

#### `UInt32BigEndian`（类型）

```cpp
class UInt32BigEndian final {
```

32 位大端读写工具。

#### `UInt32BigEndian::UInt32BigEndian`（方法）

```cpp
UInt32BigEndian()
```

静态类，禁止实例化。

#### `UInt32BigEndian::Read`（方法）

```cpp
static UInt32 Read(const UInt8* data)
```

从大端字节序读取 32 位无符号整数。

- 参数 `data`：至少 4 字节的输入缓冲区。
- 返回：读取到的整数。
#### `UInt32BigEndian::Write`（方法）

```cpp
static SizeType Write(UInt32 value, UInt8* data)
```

把 32 位无符号整数按大端字节序写出。

- 参数 `value`：待写出的值。
- 参数 `data`：至少 4 字节的输出缓冲区。
- 返回：写出的字节数，固定为 4。
## ASL/Serialization/Uleb128RoundTrip.h

#### `Uleb128RoundTrip`（类型）

```cpp
class Uleb128RoundTrip final {
```

无符号 LEB128 往返。

#### `Uleb128RoundTrip::Uleb128RoundTrip`（方法）

```cpp
Uleb128RoundTrip()
```

静态类，禁止实例化。

#### `Uleb128RoundTrip::Encode`（方法）

```cpp
static SizeType Encode(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

把整数编码为 LEB128 字节流。

- 参数 `value`：输入整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `Uleb128RoundTrip::Decode`（方法）

```cpp
static SizeType Decode(const UInt8* data, SizeType length, UInt64& value) noexcept
```

解码 LEB128 字节流。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出整数。
- 返回：消费字节数；失败返回 0。
#### `Uleb128RoundTrip::RoundTrip`（方法）

```cpp
static bool RoundTrip(UInt64 value) noexcept
```

验证编解码往返一致性（使用栈缓冲）。

- 参数 `value`：输入整数。
- 返回：往返一致返回 true。
#### `Uleb128RoundTrip::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(UInt64 value) noexcept
```

计算编码后字节数。

- 参数 `value`：输入整数。
- 返回：字节数。
## ASL/Serialization/Utf16LeCodec.h

#### `Utf16LeCodec`（类型）

```cpp
class Utf16LeCodec final {
```

UTF-16LE 编解码工具。

#### `Utf16LeCodec::Utf16LeCodec`（方法）

```cpp
Utf16LeCodec()
```

静态类，禁止实例化。

#### `Utf16LeCodec::Encode`（方法）

```cpp
static bool Encode(StringView utf8, Collections::List<UInt16>& units)
```

把 UTF-8 文本解码为 UTF-16 码元列表。

- 参数 `utf8`：UTF-8 文本。
- 参数 `units`：输出码元列表（先清空）。
- 返回：合法返回 true；失败清空。
#### `Utf16LeCodec::Decode`（方法）

```cpp
static bool Decode(const UInt16* units, SizeType count, String& utf8)
```

把 UTF-16 码元序列解码为 UTF-8 文本。

- 参数 `units`：UTF-16 码元。
- 参数 `count`：码元数量。
- 参数 `utf8`：输出字符串（先清空）。
- 返回：合法返回 true；失败清空。
#### `Utf16LeCodec::EncodeBytes`（方法）

```cpp
static bool EncodeBytes(StringView utf8, String& output)
```

把 UTF-8 文本编码为 UTF-16LE 字节流（不含 BOM）。

- 参数 `utf8`：UTF-8 文本。
- 参数 `output`：输出字符串（先清空，内容为原始字节）。
- 返回：合法返回 true。
#### `Utf16LeCodec::DecodeBytes`（方法）

```cpp
static bool DecodeBytes(const UInt8* data, SizeType length, String& utf8)
```

把 UTF-16LE 字节流解码为 UTF-8 文本。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
- 参数 `utf8`：输出字符串（先清空）。
- 返回：合法返回 true。
## ASL/Serialization/Utf32Codec.h

#### `Utf32Codec`（类型）

```cpp
class Utf32Codec final {
```

UTF-32 与 UTF-8 互转工具内核。

#### `Utf32Codec::Utf32Codec`（方法）

```cpp
Utf32Codec()
```

静态类，禁止实例化。

#### `Utf32Codec::EncodeCodePoint`（方法）

```cpp
static SizeType EncodeCodePoint(UInt32 code, UInt8* output) noexcept
```

将单个 Unicode 码点编码为 UTF-8。

- 参数 `code`：码点 0..0x10FFFF（不含代理区）。
- 参数 `output`：输出缓冲（至少 4 字节）。
- 返回：写入字节数，非法码点返回 0。
#### `Utf32Codec::DecodeCodePoint`（方法）

```cpp
static SizeType DecodeCodePoint(const UInt8* data, SizeType length, UInt32& code) noexcept
```

从 UTF-8 序列解码单个码点。

- 参数 `data`：输入字节。
- 参数 `length`：可用字节数。
- 参数 `code`：输出码点。
- 返回：消耗字节数，非法返回 0。
#### `Utf32Codec::FromUtf8`（方法）

```cpp
static bool FromUtf8(StringView text, UInt32* output, SizeType capacity)
```

把 UTF-8 文本转换为码点数组。

- 参数 `text`：输入 UTF-8 文本。
- 参数 `output`：输出码点数组。
- 参数 `capacity`：容量。
- 返回：转换成功返回 true。
## ASL/Serialization/Utf8CodePointWriter.h

#### `Utf8CodePointWriter`（类型）

```cpp
class Utf8CodePointWriter final {
```

UTF-8 码点写入工具。

#### `Utf8CodePointWriter::Utf8CodePointWriter`（方法）

```cpp
Utf8CodePointWriter()
```

静态类，禁止实例化。

#### `Utf8CodePointWriter::IsValid`（方法）

```cpp
static bool IsValid(UInt32 codePoint) noexcept
```

判断码点是否可编码。

- 参数 `codePoint`：Unicode 码点。
- 返回：非代理且不超过 0x10FFFF 返回 true。
#### `Utf8CodePointWriter::Length`（方法）

```cpp
static SizeType Length(UInt32 codePoint) noexcept
```

返回码点的 UTF-8 编码字节数。

- 参数 `codePoint`：Unicode 码点。
- 返回：1..4；非法返回 0。
#### `Utf8CodePointWriter::Append`（方法）

```cpp
static SizeType Append(UInt32 codePoint, String& output)
```

把码点追加到字符串。

- 参数 `codePoint`：Unicode 码点。
- 参数 `output`：目标字符串。
- 返回：追加字节数；非法码点返回 0。
## ASL/Serialization/Utf8EncodeTable.h

#### `Utf8EncodeTable`（类型）

```cpp
class Utf8EncodeTable final {
```

码点与 UTF-8 之间的紧凑编解码。

- 说明：编码按码点区间选择字节数与位掩码；解码按首字节的高位模式定长， 越界与代理区一律拒绝，输出缓冲由调用方提供以避免分配。
#### `Utf8EncodeTable::Utf8EncodeTable`（方法）

```cpp
Utf8EncodeTable()
```

静态类，禁止实例化。

#### `Utf8EncodeTable::Encode`（方法）

```cpp
static SizeType Encode(UInt32 codePoint, char* output, SizeType capacity) noexcept
```

编码单个码点。

- 参数 `codePoint`：码点（0-0x10FFFF）。
- 参数 `output`：输出缓冲（至少 4 字节）。
- 参数 `capacity`：容量。
- 返回：写入字节数；非法码点或容量不足返回 0。
#### `Utf8EncodeTable::Decode`（方法）

```cpp
static SizeType Decode(const char* input, SizeType count, UInt32& codePoint) noexcept
```

解码一个码点。

- 参数 `input`：输入缓冲。
- 参数 `count`：可用字节数。
- 参数 `codePoint`：输出码点。
- 返回：消耗字节数；非法返回 0。
#### `Utf8EncodeTable::SizeOf`（方法）

```cpp
static SizeType SizeOf(UInt32 codePoint) noexcept
```

取编码后的字节数。

- 参数 `codePoint`：码点。
- 返回：1-4；非法返回 0。
## ASL/Serialization/Utf8JsonReader.h

#### `JsonTokenType`（类型）

```cpp
enum class JsonTokenType : UInt8 {
```

token 类型（与 .NET 的 JsonTokenType 对齐）

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `StartObject`（枚举值）

```cpp
StartObject = 1
```

枚举值 `StartObject`。

#### `EndObject`（枚举值）

```cpp
EndObject = 2
```

枚举值 `EndObject`。

#### `StartArray`（枚举值）

```cpp
StartArray = 3
```

枚举值 `StartArray`。

#### `EndArray`（枚举值）

```cpp
EndArray = 4
```

枚举值 `EndArray`。

#### `PropertyName`（枚举值）

```cpp
PropertyName = 5
```

枚举值 `PropertyName`。

#### `String`（枚举值）

```cpp
String = 6
```

枚举值 `String`。

#### `Number`（枚举值）

```cpp
Number = 7
```

枚举值 `Number`。

#### `True`（枚举值）

```cpp
True = 8
```

枚举值 `True`。

#### `False`（枚举值）

```cpp
False = 9
```

枚举值 `False`。

#### `Null`（枚举值）

```cpp
Null = 10
```

枚举值 `Null`。

#### `JsonReaderOptions`（类型）

```cpp
struct JsonReaderOptions {
```

类型 `JsonReaderOptions`：职责与用法见下列公开成员。

#### `JsonReaderOptions::CommentHandling`（字段）

```cpp
JsonCommentHandling CommentHandling = JsonCommentHandling::Disallow
```

保存 `CommentHandling` 的状态；类型与取值范围见声明。

#### `JsonReaderOptions::AllowTrailingCommas`（字段）

```cpp
bool AllowTrailingCommas = false
```

保存 `AllowTrailingCommas` 的状态；类型与取值范围见声明。

#### `JsonReaderOptions::MaxDepth`（字段）

```cpp
SizeType MaxDepth = 64
```

嵌套深度上限：防止恶意的 "[[[[..." 把栈撑爆（.NET 默认 64）

#### `Utf8JsonReader`（类型）

```cpp
class Utf8JsonReader {
```

类型 `Utf8JsonReader`：职责与用法见下列公开成员。

#### `Utf8JsonReader::Utf8JsonReader`（方法）

```cpp
Utf8JsonReader(const Byte* data, SizeType length, JsonReaderOptions options = JsonReaderOptions()) : data(data) , length(length) , options(options)
```

构造 `Utf8JsonReader`：按参数初始化实例。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `options`：输入参数 `options`。
#### `Utf8JsonReader::Utf8JsonReader`（方法）

```cpp
explicit Utf8JsonReader(const String& text, JsonReaderOptions options = JsonReaderOptions()) : ownedText(text) , data(reinterpret_cast<const Byte*>(ownedText.Data())) , length(ownedText.Length()) , options(options)
```

从 UTF-8 字符串构造（String / U8String 就是 UTF-8 字节串） 这里刻意**持有一份 String**，而不是只记 text.Data() 裸指针： 调用方很自然地会写 `Utf8JsonReader reader(writer.ToText())` 或 `Utf8JsonReader reader(String("..."))`，源是临时量，分号之后缓冲 就失效了，后面每次 Read 都是 use-after-free（而且低优化级别下 常常"看起来正常"，极难查）。String 是引用计数缓冲，拷贝一次只是 一次原子增引用，不复制字符。 已有稳定缓冲、想完全零拷贝时用上面的 (Byte*, SizeType) 构造。

#### `Utf8JsonReader::Reset`（方法）

```cpp
void Reset(const Byte* newData, SizeType newLength) noexcept
```

复用同一个读取器解析下一份文档

- 参数 `newData`：其类型与用途由方法签名决定。
- 参数 `newLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::Reset`（方法）

```cpp
void Reset(const String& text) noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::Read`（方法）

```cpp
bool Read()
```

前进一个 token。返回 false 表示已到末尾**或**出错（用 HasError 区分）。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::Skip`（方法）

```cpp
bool Skip()
```

跳过当前值（含它的整个子树）。当前 token 不是容器时什么都不做。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::TokenType`（方法）

```cpp
JsonTokenType TokenType() const noexcept
```

函数 `TokenType`：按参数完成对应操作。

- 返回：操作结果。
#### `Utf8JsonReader::TokenStartIndex`（方法）

```cpp
SizeType TokenStartIndex() const noexcept
```

token 在输入里的起始字节偏移（字符串/属性名从引号算起）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::BytesConsumed`（方法）

```cpp
SizeType BytesConsumed() const noexcept
```

已经消费的字节数（token 之后的空白不算）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::CurrentDepth`（方法）

```cpp
SizeType CurrentDepth() const noexcept
```

当前 token 所在深度（StartObject 之后为 1；EndObject 仍是该容器深度）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::HasValue`（方法）

```cpp
bool HasValue() const noexcept
```

token 是否带可读值（PropertyName / String / Number / True / False / Null）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::ValueSpan`（方法）

```cpp
Collections::Span<const Byte> ValueSpan() const noexcept
```

原始字节区间：字符串包含引号与转义序列，数字/字面量是原文。 与 .NET 一样是"输入里的原文"，不做反转义。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::GetString`（方法）

```cpp
String GetString() const
```

解转义后的字符串（UTF-8）。 对 PropertyName / String / Number 有效；其它 token 返回空串。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::TryGetInt32`（方法）

```cpp
bool TryGetInt32(Int32& value) const noexcept
```

函数 `TryGetInt32`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Utf8JsonReader::TryGetInt64`（方法）

```cpp
bool TryGetInt64(Int64& value) const noexcept
```

函数 `TryGetInt64`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Utf8JsonReader::TryGetUInt64`（方法）

```cpp
bool TryGetUInt64(UInt64& value) const noexcept
```

函数 `TryGetUInt64`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Utf8JsonReader::TryGetDouble`（方法）

```cpp
bool TryGetDouble(double& value) const noexcept
```

函数 `TryGetDouble`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Utf8JsonReader::GetBoolean`（方法）

```cpp
bool GetBoolean() const noexcept
```

函数 `GetBoolean`：按参数完成对应操作。

- 返回：操作结果。
#### `Utf8JsonReader::IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

当前 token 是不是 null（比 GetString().IsEmpty() 可靠： 空字符串 "" 与 null 是两回事）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8JsonReader::HasError`（方法）

```cpp
bool HasError() const noexcept
```

函数 `HasError`：按参数完成对应操作。

- 返回：操作结果。
#### `Utf8JsonReader::ErrorMessage`（方法）

```cpp
String ErrorMessage() const
```

函数 `ErrorMessage`：按参数完成对应操作。

- 返回：操作结果。
#### `Utf8JsonReader::ErrorOffset`（方法）

```cpp
SizeType ErrorOffset() const noexcept
```

函数 `ErrorOffset`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Serialization/Utf8JsonWriter.h

#### `Utf8JsonWriter`（类型）

```cpp
class Utf8JsonWriter {
```

类型 `Utf8JsonWriter`：职责与用法见下列公开成员。

#### `Utf8JsonWriter::Utf8JsonWriter`（方法）

```cpp
explicit Utf8JsonWriter(bool indented = false) : destination(nullptr) , writeIndented(indented)
```

纯内存模式：结果用 ToText() / WrittenBytes() 取

- 参数 `indented`：是否美化输出；`true` 时每个值前插入换行与 2×depth 个空格，默认 `false` 输出紧凑形式。
- 说明：写入过程始终校验状态机（属性名须在对象内、每个名后须跟值、闭合符须匹配），违例抛 `InvalidOperationException`。与 .NET 的 `JsonWriterOptions.SkipValidation` 不同，这里没有关闭校验的开关：跳过校验虽能减少分支、略微提升吞吐，代价是可能静默产出非法 JSON 且错误延后到消费端才暴露。
#### `Utf8JsonWriter::Utf8JsonWriter`（方法）

```cpp
explicit Utf8JsonWriter(IO::Stream& output, bool indented = false) : destination(&output) , writeIndented(indented)
```

流模式：Flush() 把缓冲写进流

- 参数 `output`：目标流，以引用保存，须在写出器使用期间保持有效；`Flush` 成功后缓冲被清空。
- 参数 `indented`：是否美化输出；仅影响换行与缩进字节，不改变 JSON 语义。
- 说明：与纯内存模式共用同一状态机和校验规则；未调用 `Flush` 前数据仅在内存缓冲中。
#### `Utf8JsonWriter::WriteStartObject`（方法）

```cpp
void WriteStartObject()
```

开始对象作用域：先处理值前分隔再写 `{` 并入栈，随后用 `WritePropertyName` 写字段。

- 说明：对象内不允许直接写值，否则 `BeforeValue` 抛异常；必须用 `WriteEndObject` 闭合。
#### `Utf8JsonWriter::WriteEndObject`（方法）

```cpp
void WriteEndObject()
```

函数 `WriteEndObject`：按参数完成对应操作。

- 返回：操作结果。
#### `Utf8JsonWriter::WriteStartArray`（方法）

```cpp
void WriteStartArray()
```

开始数组作用域：先处理值前分隔再写 `[` 并入栈，数组内可直接连续写值。

- 说明：数组元素由逗号分隔，逗号由 `BeforeValue` 依据 `itemCount` 自动插入；须用 `WriteEndArray` 闭合。
#### `Utf8JsonWriter::WriteEndArray`（方法）

```cpp
void WriteEndArray()
```

闭合当前数组作用域：校验栈顶确为数组且无挂起属性名，按需缩进后写 `]` 出栈。

- 说明：作用域类型不匹配或存在未写值的属性名时抛 `InvalidOperationException`。
#### `Utf8JsonWriter::WriteStartObject`（方法）

```cpp
void WriteStartObject(const String& name)
```

先写属性名再开始对象，等价于依次调用 `WritePropertyName(name)` 与 `WriteStartObject()`。

- 参数 `name`：属性名，仅可在对象作用域内写；按 JSON 规则转义，重复名不去重。
#### `Utf8JsonWriter::WriteStartArray`（方法）

```cpp
void WriteStartArray(const String& name)
```

先写属性名再开始数组，等价于依次调用 `WritePropertyName(name)` 与 `WriteStartArray()`。

- 参数 `name`：属性名，仅可在对象作用域内写；按 JSON 规则转义。
#### `Utf8JsonWriter::WritePropertyName`（方法）

```cpp
void WritePropertyName(const char* name)
```

写属性名；下一个值会直接跟在这个冒号后面（不加逗号）。 有 const char* 重载是刻意的：`WritePropertyName("id")` 不该为了一个 字面量去构造 String（一次分配 + 一次拷贝）。写 6 万条记录时， 光这一项就占了端到端耗时的大头。

- 参数 `name`：以空字符结尾的属性名；传 `nullptr` 按空串处理，内容只在本次调用内被读取。
- 说明：写完后 `pendingName` 置位，下一个值不加逗号直接跟在冒号后；连续写名或就此闭合容器会抛异常。
#### `Utf8JsonWriter::WritePropertyName`（方法）

```cpp
void WritePropertyName(const String& name)
```

以 `String` 形式写属性名，语义与 `const char*` 重载一致。

- 参数 `name`：属性名，按内容长度写出并转义；允许空串。
- 说明：与 const char* 重载共用底层状态处理，仅省去调用方自行构造字符串的步骤。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const char* name, const String& value)
```

写一个字符串属性：先写属性名，再写字符串值，整体等价于两次独立调用。

- 参数 `name`：属性名，仅在对象作用域内有效；传 `nullptr` 按空串处理。
- 参数 `value`：字符串值，按 JSON 规则转义；非 ASCII 字节原样输出为 UTF-8。
- 说明：属性名与值各触发一次状态机，值写入时消费 `pendingName`。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const char* name, const char* value)
```

写字符串属性，值与名都用 C 字符串，避免为字面量构造 `String`。

- 参数 `name`：属性名，仅在对象作用域内有效；传 `nullptr` 按空串处理。
- 参数 `value`：以空字符结尾的字符串值；`nullptr` 按空串写入。
- 说明：值必须经 `WriteString` 写出以消费 `pendingName`，否则下一个属性名会因"已有名未写值"而抛异常。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const char* name, Int32 value)
```

写一个 32 位整数属性。

- 参数 `name`：属性名，仅在对象作用域内有效。
- 参数 `value`：整数值，按十进制写入，可为负数。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const char* name, Int64 value)
```

写一个 64 位整数属性，覆盖 `Int64` 全范围。

- 参数 `name`：属性名，仅在对象作用域内有效。
- 参数 `value`：整数值，按十进制写出，可为负数。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const char* name, UInt64 value)
```

写一个无符号 64 位整数属性，用于超过 `Int64` 上限的计数或位模式。

- 参数 `name`：属性名，仅在对象作用域内有效。
- 参数 `value`：无符号整数值，按十进制写出。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const char* name, double value)
```

写一个双精度浮点属性，NaN 与无穷大写成 `null`，其余按无损往返格式输出。

- 参数 `name`：属性名，仅在对象作用域内有效。
- 参数 `value`：浮点值；整数值写成整数形式，其余用 `%.17g` 保证往返精度。
#### `Utf8JsonWriter::WriteBoolean`（方法）

```cpp
void WriteBoolean(const char* name, bool value)
```

写一个布尔属性，输出 JSON 字面量 `true` 或 `false`。

- 参数 `name`：属性名，仅在对象作用域内有效。
- 参数 `value`：布尔值，决定写出的字面量。
#### `Utf8JsonWriter::WriteNull`（方法）

```cpp
void WriteNull(const char* name)
```

写一个值为 `null` 的属性。

- 参数 `name`：属性名，仅在对象作用域内有效。
#### `Utf8JsonWriter::WriteStartObject`（方法）

```cpp
void WriteStartObject(const char* name)
```

写属性名并开始对象值，C 字符串版本省去构造 `String`。

- 参数 `name`：属性名，仅在对象作用域内有效；`nullptr` 按空串处理。
- 说明：等价于先 `WritePropertyName` 再 `WriteStartObject`，须以 `WriteEndObject` 闭合。
#### `Utf8JsonWriter::WriteStartArray`（方法）

```cpp
void WriteStartArray(const char* name)
```

写属性名并开始数组值，C 字符串版本省去构造 `String`。

- 参数 `name`：属性名，仅在对象作用域内有效；`nullptr` 按空串处理。
- 说明：等价于先 `WritePropertyName` 再 `WriteStartArray`，须以 `WriteEndArray` 闭合。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const String& name, const String& value)
```

用 `String` 形式的名和值写一个字符串属性。

- 参数 `name`：属性名，按内容长度写出并转义；仅在对象作用域内有效。
- 参数 `value`：字符串值，非 ASCII 字节原样输出为 UTF-8，不转成 `\uXXXX`。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const String& name, Int32 value)
```

用 `String` 属性名写 32 位整数值。

- 参数 `name`：属性名，按内容长度转义后写出；仅在对象作用域内有效。
- 参数 `value`：整数值，按十进制写出，可为负数。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const String& name, UInt64 value)
```

用 `String` 属性名写无符号 64 位整数值。

- 参数 `name`：属性名，按内容长度转义后写出；仅在对象作用域内有效。
- 参数 `value`：无符号整数值，按十进制写出。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const String& name, Int64 value)
```

用 `String` 属性名写 64 位整数值。

- 参数 `name`：属性名，按内容长度转义后写出；仅在对象作用域内有效。
- 参数 `value`：整数值，覆盖 `Int64` 全范围。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const String& name, double value)
```

用 `String` 属性名写双精度浮点值，NaN 与无穷大写成 `null`。

- 参数 `name`：属性名，按内容长度转义后写出；仅在对象作用域内有效。
- 参数 `value`：浮点值；整数值写成整数形式，其余用 `%.17g` 保证无损往返。
#### `Utf8JsonWriter::WriteBoolean`（方法）

```cpp
void WriteBoolean(const String& name, bool value)
```

用 `String` 属性名写布尔值。

- 参数 `name`：属性名，仅在对象作用域内有效。
- 参数 `value`：布尔值，写出 `true` 或 `false` 字面量。
#### `Utf8JsonWriter::WriteNull`（方法）

```cpp
void WriteNull(const String& name)
```

用 `String` 属性名写值为 `null` 的属性。

- 参数 `name`：属性名，仅在对象作用域内有效。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const String& value)
```

写字符串值：先经 `BeforeValue` 处理分隔，再追加转义后的内容。

- 参数 `value`：字符串值；仅转义引号、反斜杠及 `0x20` 以下控制字符，非 ASCII 字节原样输出为 UTF-8。
- 说明：按连续无需转义的区间批量追加，普通文本一次 `memcpy` 完成，不逐字节写入。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const char* value)
```

用 C 字符串写字符串值，字面量无需先构造 `String`。

- 参数 `value`：以空字符结尾的字符串；传 `nullptr` 按空串写入。
- 说明：仍经 `BeforeValue` 消费 `pendingName`，转义规则与 `String` 版本一致。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(Int32 value)
```

写 32 位整数值，作为数组元素或对象中属性名后的值。

- 参数 `value`：整数值，按 `%d` 十进制写出，可为负数。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(Int64 value)
```

写 64 位整数值，按 `%lld` 格式化以支持完整范围。

- 参数 `value`：整数值，覆盖 `Int64` 全范围。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(UInt64 value)
```

写无符号 64 位整数值，按 `%llu` 格式化。

- 参数 `value`：无符号整数值，不会输出负号。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(double value)
```

写双精度浮点值：NaN 与无穷大写成 `null`，其余走最短往返格式。

- 参数 `value`：浮点值；值为整数且在安全范围内时写成整数形式，避免 `1.0000000000000001` 这类冗余。
- 说明：非整数用 `%.17g` 保证二进制往返无损；NaN/Infinity 写 `null` 因为 JSON 无对应字面量。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(float value)
```

写单精度浮点值，先提升为 `double` 再复用双精度格式化路径。

- 参数 `value`：单精度浮点值；提升到双精度不改变其数值，故输出与直接写该 double 一致。
#### `Utf8JsonWriter::WriteBoolean`（方法）

```cpp
void WriteBoolean(bool value)
```

写布尔值，输出 JSON 字面量 `true` 或 `false`。

- 参数 `value`：布尔值，决定写出的字面量。
#### `Utf8JsonWriter::WriteNull`（方法）

```cpp
void WriteNull()
```

写 JSON 字面量 `null`，表示空值。

- 说明：与布尔、数值一样先经 `BeforeValue`，保证数组中元素间自动补逗号。
#### `Utf8JsonWriter::WriteBase64String`（方法）

```cpp
void WriteBase64String(const Byte* data, SizeType count)
```

写成 Base64 字符串（对应 JsonSerializer 的 byte[] 约定）

- 参数 `data`：待编码字节缓冲；可与 `count` 同为 0 或空指针表示空数组。
- 参数 `count`：缓冲中的字节数；`data` 为空指针时须为 0。
- 说明：先按编码上限预留空间再按实际长度收窄；若编码未完成则回滚，只保留空引号对。
#### `Utf8JsonWriter::WriteBase64String`（方法）

```cpp
void WriteBase64String(const String& name, const Byte* data, SizeType count)
```

用属性名写 Base64 字符串值，等价于先写名再写字节数组。

- 参数 `name`：属性名，仅在对象作用域内有效。
- 参数 `data`：待编码字节缓冲，允许为空指针（需 `count` 为 0）。
- 参数 `count`：字节数，决定编码后的字符串长度。
#### `Utf8JsonWriter::WritePropertyName`（方法）

```cpp
void WritePropertyName(const CharT* name)
```

写任意宽度的 C 字符串属性名，先转码为 UTF-8 再交给同一套属性名逻辑。

- 参数 `name`：宽字符 C 字符串，传 `nullptr` 按空串处理。
- 说明：`CharT` 为 `char` 时本模板被排除，落回不转码的非模板快路径。
#### `Utf8JsonWriter::WritePropertyName`（方法）

```cpp
void WritePropertyName(const BasicString<CharT>& name)
```

写 `BasicString` 形式的宽字符属性名，按内容长度转码为 UTF-8。

- 参数 `name`：任意字符宽度的字符串，允许为空串。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const CharT* value)
```

写任意宽度的 C 字符串值，先转码为 UTF-8 再走相同的转义路径。

- 参数 `value`：宽字符 C 字符串，传 `nullptr` 按空串处理。
- 说明：输出永远是 UTF-8；`char` 输入落回非模板快路径，不产生转码开销。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const BasicString<CharT>& value)
```

写 `BasicString` 形式的宽字符值，按内容长度转码为 UTF-8。

- 参数 `value`：任意字符宽度的字符串，允许为空串。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const NameChar* name, const BasicString<ValueChar>& value)
```

属性名任意字符宽度，值可以是任意字符宽度的 BasicString （覆盖 `WriteString(L"名", String("值"))` 这类组合； (char, char) 被 enable_if 排除，落回上面的非模板快路径）

- 参数 `name`：宽字符属性名，先转码为 UTF-8 再写出。
- 参数 `value`：任意字符宽度的值字符串，按 `ValueChar` 转码后写出。
#### `Utf8JsonWriter::WriteString`（方法）

```cpp
void WriteString(const NameChar* name, const ValueChar* value)
```

属性名与值都可以是任意字符宽度（可以不同：L"名" 配 "值" 也行）

- 参数 `name`：宽字符属性名 C 字符串，先转码为 UTF-8。
- 参数 `value`：宽字符值 C 字符串，可与名的字符宽度不同，按 `ValueChar` 转码。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const CharT* name, Int32 value)
```

用宽字符属性名写 32 位整数值，名先转码为 UTF-8。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 参数 `value`：整数值，按十进制写出。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const CharT* name, Int64 value)
```

用宽字符属性名写 64 位整数值，覆盖 `Int64` 全范围。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 参数 `value`：整数值，按十进制写出。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const CharT* name, UInt64 value)
```

用宽字符属性名写无符号 64 位整数值。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 参数 `value`：无符号整数值，按十进制写出。
#### `Utf8JsonWriter::WriteNumber`（方法）

```cpp
void WriteNumber(const CharT* name, double value)
```

用宽字符属性名写双精度浮点值，NaN 与无穷大写成 `null`。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 参数 `value`：浮点值，按整数或 `%.17g` 形式写出。
#### `Utf8JsonWriter::WriteBoolean`（方法）

```cpp
void WriteBoolean(const CharT* name, bool value)
```

用宽字符属性名写布尔值。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 参数 `value`：布尔值，写出 `true` 或 `false`。
#### `Utf8JsonWriter::WriteNull`（方法）

```cpp
void WriteNull(const CharT* name)
```

用宽字符属性名写值为 `null` 的属性。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
#### `Utf8JsonWriter::WriteStartObject`（方法）

```cpp
void WriteStartObject(const CharT* name)
```

用宽字符属性名写名并开始对象值，名先转码为 UTF-8。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 说明：须以 `WriteEndObject` 闭合。
#### `Utf8JsonWriter::WriteStartArray`（方法）

```cpp
void WriteStartArray(const CharT* name)
```

用宽字符属性名写名并开始数组值，名先转码为 UTF-8。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 说明：须以 `WriteEndArray` 闭合。
#### `Utf8JsonWriter::WriteBase64String`（方法）

```cpp
void WriteBase64String(const CharT* name, const Byte* data, SizeType count)
```

用宽字符属性名写 Base64 字符串值，名先转码为 UTF-8。

- 参数 `name`：宽字符属性名，转码后按 JSON 规则转义。
- 参数 `data`：待编码字节缓冲，允许为空指针（需 `count` 为 0）。
- 参数 `count`：字节数，决定编码后的字符串长度。
#### `Utf8JsonWriter::Flush`（方法）

```cpp
bool Flush()
```

把缓冲写进底层流（纯内存模式下什么都不做）

- 返回：成功时返回 `true`，包括流为空或纯内存模式的短路情况；底层写入返回负值时返回 `false` 且保留缓冲。
- 说明：成功后只清空字节缓冲，不重置作用域栈与 `pendingName`；要完全复用请调用 `Reset`。
#### `Utf8JsonWriter::Reset`（方法）

```cpp
void Reset() noexcept
```

清空所有状态，可复用同一个写出器写下一个文档

- 说明：同时清空缓冲、作用域栈并复位 `pendingName`；不解除与底层流的绑定关系。
#### `Utf8JsonWriter::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

还没闭合的对象 / 数组层数（写完一个完整文档后应为 0）

- 返回：返回当前作用域栈深度；顶层单值文档为 0，每打开一个容器加一。
#### `Utf8JsonWriter::WrittenBytes`（方法）

```cpp
const Collections::List<Byte>& WrittenBytes() const noexcept
```

读取当前累积的 UTF-8 字节缓冲，供直接写出或调试检查。

- 返回：返回内部字节列表的常量引用，包含尚未 `Flush` 的内容；流模式下 `Flush` 后会清空。
#### `Utf8JsonWriter::ToText`（方法）

```cpp
String ToText() const
```

取全部输出（纯内存模式）。空文档返回**空字符串**而不是默认构造的 String—— 后者 CStr() 是 nullptr，调用方 `std::string(writer.ToText().CStr())` 会崩。

- 返回：返回由缓冲字节直接构造的 `String`（按 UTF-8 解释）；空缓冲返回空串而非空指针。
## ASL/Serialization/Utf8SequenceLength.h

#### `Utf8SequenceLength`（类型）

```cpp
class Utf8SequenceLength final {
```

UTF-8 序列长度与前缀合法性判定。

- 说明：用首字节的高位模式一次性判断长度：0xxxxxxx 为 1、110xxxxx 为 2、 1110xxxx 为 3、11110xxx 为 4；其余（含 10xxxxxx 连续字节与 5/6 字节旧式） 一律视为非法，避免逐字节分支。
#### `Utf8SequenceLength::Utf8SequenceLength`（方法）

```cpp
Utf8SequenceLength()
```

静态类，禁止实例化。

#### `Utf8SequenceLength::Of`（方法）

```cpp
static SizeType Of(Byte lead) noexcept
```

取首字节对应的序列长度。

- 参数 `lead`：首字节。
- 返回：1-4；非法首字节返回 0。
#### `Utf8SequenceLength::IsContinuation`（方法）

```cpp
static bool IsContinuation(Byte value) noexcept
```

判断是否为连续字节（10xxxxxx）。

- 参数 `value`：字节。
- 返回：是连续字节返回 true。
#### `Utf8SequenceLength::ValidateAt`（方法）

```cpp
static SizeType ValidateAt(const Byte* data, SizeType count, SizeType offset) noexcept
```

判断缓冲在 offset 处是否构成一个完整合法的 UTF-8 序列。

- 参数 `data`：缓冲。
- 参数 `count`：字节数。
- 参数 `offset`：起始偏移。
- 返回：序列长度（1-4）；不完整或非法返回 0。
#### `Utf8SequenceLength::CountCodePoints`（方法）

```cpp
static SizeType CountCodePoints(const Byte* data, SizeType count) noexcept
```

统计字节流中的码点个数（不做完整校验）。

- 参数 `data`：缓冲。
- 参数 `count`：字节数。
- 返回：首字节个数。
## ASL/Serialization/VarintDecode.h

#### `VarintDecode`（类型）

```cpp
class VarintDecode final {
```

无符号 LEB128 解码工具。

#### `VarintDecode::VarintDecode`（方法）

```cpp
VarintDecode()
```

静态类，禁止实例化。

#### `VarintDecode::Decode`（方法）

```cpp
static bool Decode(const UInt8* data, SizeType length, UInt64& value, SizeType& consumed)
```

从字节缓冲区解码无符号 LEB128 变长整数。

- 参数 `data`：输入字节数组。
- 参数 `length`：可用字节数。
- 参数 `value`：输出解码值。
- 参数 `consumed`：输出消耗字节数。
- 返回：完整终止且不超过 10 字节返回 true。
## ASL/Serialization/VarintKernels.h

#### `VarintKernels`（类型）

```cpp
class VarintKernels final {
```

LEB128 变长整数编解码内核工具。

#### `VarintKernels::VarintKernels`（方法）

```cpp
VarintKernels()
```

静态类，禁止实例化。

#### `VarintKernels::EncodedSize32`（方法）

```cpp
static SizeType EncodedSize32(UInt32 value) noexcept
```

计算 32 位无符号整数 LEB128 编码长度。

- 参数 `value`：输入值。
- 返回：字节数（1-5）。
#### `VarintKernels::Encode32`（方法）

```cpp
static SizeType Encode32(UInt32 value, UInt8* output, SizeType capacity) noexcept
```

编码 32 位无符号整数为 LEB128。

- 参数 `value`：输入值。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：输出容量。
- 返回：写入字节数；容量不足返回 0。
#### `VarintKernels::Decode32`（方法）

```cpp
static bool Decode32(const UInt8* data, SizeType length, UInt32& value, SizeType& consumed) noexcept
```

解码 32 位无符号 LEB128。

- 参数 `data`：输入字节。
- 参数 `length`：可用字节数。
- 参数 `value`：输出值。
- 参数 `consumed`：输出消耗字节数。
- 返回：编码完整合法返回 true。
#### `VarintKernels::EncodedSize64`（方法）

```cpp
static SizeType EncodedSize64(UInt64 value) noexcept
```

计算 64 位无符号整数 LEB128 编码长度。

- 参数 `value`：输入值。
- 返回：字节数（1-10）。
#### `VarintKernels::Encode64`（方法）

```cpp
static SizeType Encode64(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

编码 64 位无符号整数为 LEB128。

- 参数 `value`：输入值。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：输出容量。
- 返回：写入字节数；容量不足返回 0。
#### `VarintKernels::Decode64`（方法）

```cpp
static bool Decode64(const UInt8* data, SizeType length, UInt64& value, SizeType& consumed) noexcept
```

解码 64 位无符号 LEB128。

- 参数 `data`：输入字节。
- 参数 `length`：可用字节数。
- 参数 `value`：输出值。
- 参数 `consumed`：输出消耗字节数。
- 返回：编码完整合法返回 true。
## ASL/Serialization/VarintSizeTable.h

#### `VarintSizeTable`（类型）

```cpp
class VarintSizeTable final {
```

LEB128 变长整数的编码长度判定。

- 说明：常见值都落在 1-3 字节，用区间比较即可 O(1) 得出长度， 不必真的编码一遍再数字节；批量接口可先累加总长度再一次性分配。
#### `VarintSizeTable::VarintSizeTable`（方法）

```cpp
VarintSizeTable()
```

静态类，禁止实例化。

#### `VarintSizeTable::SizeOf`（方法）

```cpp
static SizeType SizeOf(UInt64 value) noexcept
```

单个无符号整数编码后的字节数。

- 参数 `value`：输入值。
- 返回：1-10。
#### `VarintSizeTable::TotalSize`（方法）

```cpp
static SizeType TotalSize(const UInt64* values, SizeType count) noexcept
```

批量累加编码长度。

- 参数 `values`：值数组。
- 参数 `count`：元素个数。
- 返回：总字节数。
#### `VarintSizeTable::Write`（方法）

```cpp
static SizeType Write(UInt64 value, Byte* output, SizeType capacity) noexcept
```

编码一个值到缓冲。

- 参数 `value`：输入值。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入的字节数；容量不足返回 0。
#### `VarintSizeTable::Read`（方法）

```cpp
static SizeType Read(const Byte* input, SizeType count, UInt64& value) noexcept
```

解码一个值。

- 参数 `input`：输入缓冲。
- 参数 `count`：可用字节数。
- 参数 `value`：输出值。
- 返回：消耗的字节数；数据非法返回 0。
## ASL/Serialization/VarintStreamCount.h

#### `VarintStreamCount`（类型）

```cpp
class VarintStreamCount final {
```

变长流条目计数。

#### `VarintStreamCount::VarintStreamCount`（方法）

```cpp
VarintStreamCount()
```

静态类，禁止实例化。

#### `VarintStreamCount::Count`（方法）

```cpp
static SizeType Count(const UInt8* data, SizeType length) noexcept
```

统计完整 LEB128 变长条目数。

- 参数 `data`：输入字节流。
- 参数 `length`：字节数。
- 返回：完整条目数。
#### `VarintStreamCount::IsTerminated`（方法）

```cpp
static bool IsTerminated(const UInt8* data, SizeType length) noexcept
```

判定字节流是否以完整变长条目结尾。

- 参数 `data`：输入字节流。
- 参数 `length`：字节数。
- 返回：完整结束返回 true。
#### `VarintStreamCount::FirstSize`（方法）

```cpp
static SizeType FirstSize(const UInt8* data, SizeType length) noexcept
```

首条目的字节长度；不完整返回 0。

- 参数 `data`：输入字节流。
- 参数 `length`：字节数。
- 返回：条目字节数。
#### `VarintStreamCount::Skip`（方法）

```cpp
static SizeType Skip(const UInt8* data, SizeType length, SizeType index) noexcept
```

跳过前 index 个条目后返回偏移；不足返回 length。

- 参数 `data`：输入字节流。
- 参数 `length`：字节数。
- 参数 `index`：跳过条目数。
- 返回：偏移下标。
## ASL/Serialization/VarintStreamKernels.h

#### `VarintStreamKernels`（类型）

```cpp
class VarintStreamKernels final {
```

LEB128 可变长整数流式内核内核。

#### `VarintStreamKernels::VarintStreamKernels`（方法）

```cpp
VarintStreamKernels()
```

静态类，禁止实例化。

#### `VarintStreamKernels::EncodedSize`（方法）

```cpp
static SizeType EncodedSize(UInt64 value) noexcept
```

计算 LEB128 编码字节数。

- 参数 `value`：输入值。
- 返回：字节数。
#### `VarintStreamKernels::Encode`（方法）

```cpp
static SizeType Encode(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

将无符号整数编码为 LEB128。

- 参数 `value`：输入值。
- 参数 `output`：输出字节数组。
- 参数 `capacity`：输出容量。
- 返回：写入字节数，容量不足返回 0。
#### `VarintStreamKernels::Decode`（方法）

```cpp
static SizeType Decode(const UInt8* data, SizeType length, UInt64& value) noexcept
```

解码 LEB128 整数。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `value`：输出值。
- 返回：消耗字节数，非法或截断返回 0。
## ASL/Serialization/WirePerfKernels.h

#### `WirePerfKernels`（类型）

```cpp
class WirePerfKernels final {
```

序列化编码与解析内核。

#### `WirePerfKernels::WirePerfKernels`（方法）

```cpp
WirePerfKernels()
```

静态类，禁止实例化。

#### `WirePerfKernels::WirePerfKernelsEncodeHex`（方法）

```cpp
static void WirePerfKernelsEncodeHex(const UInt8* src, SizeType length, char* dst) noexcept
```

把字节序列编码为大写十六进制文本（AVX2 半字节查表，对比格式化输出）。

- 参数 `src`：源字节序列。
- 参数 `length`：字节个数。
- 参数 `dst`：输出缓冲，长度至少 2 * length。
- 返回：无。
#### `WirePerfKernels::WirePerfKernelsParseUInt32`（方法）

```cpp
static bool WirePerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `WirePerfKernels::WirePerfKernelsHash64`（方法）

```cpp
static UInt64 WirePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Serialization/XmlEscapeCodec.h

#### `XmlEscapeCodec`（类型）

```cpp
class XmlEscapeCodec final {
```

XML 文本转义与反转义工具。

#### `XmlEscapeCodec::XmlEscapeCodec`（方法）

```cpp
XmlEscapeCodec()
```

静态类，禁止实例化。

#### `XmlEscapeCodec::NeedsEscape`（方法）

```cpp
static bool NeedsEscape(StringView text) noexcept
```

判断文本是否需要 XML 转义。

- 参数 `text`：输入文本。
- 返回：需要返回 true。
#### `XmlEscapeCodec::EscapedSize`（方法）

```cpp
static SizeType EscapedSize(StringView text) noexcept
```

计算转义后的字节数。

- 参数 `text`：输入文本。
- 返回：输出字节数。
#### `XmlEscapeCodec::Escape`（方法）

```cpp
static SizeType Escape(StringView text, String& output)
```

把文本转义为 XML 逃逸文本。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `XmlEscapeCodec::Unescape`（方法）

```cpp
static bool Unescape(StringView text, String& output)
```

反转义 XML 实体（含十进制与十六进制数字实体）。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：实体合法返回 true；失败清空。
## ASL/Serialization/ZigZagCode.h

#### `ZigZagCode`（类型）

```cpp
class ZigZagCode final {
```

ZigZag 有符号映射。

#### `ZigZagCode::ZigZagCode`（方法）

```cpp
ZigZagCode()
```

静态类，禁止实例化。

#### `ZigZagCode::Encode`（方法）

```cpp
static UInt64 Encode(Int64 value) noexcept
```

把有符号整数映射为无符号 ZigZag 值。

- 参数 `value`：输入整数。
- 返回：ZigZag 编码值。
#### `ZigZagCode::Decode`（方法）

```cpp
static Int64 Decode(UInt64 value) noexcept
```

把 ZigZag 值还原为有符号整数。

- 参数 `value`：ZigZag 编码值。
- 返回：原始整数。
#### `ZigZagCode::Magnitude`（方法）

```cpp
static UInt64 Magnitude(Int64 value) noexcept
```

ZigZag 值的绝对值通道（小负数编码为较小无符号数）。

- 参数 `value`：输入整数。
- 返回：无符号幅度。
#### `ZigZagCode::RoundTrip`（方法）

```cpp
static bool RoundTrip(Int64 value) noexcept
```

验证编解码往返一致性。

- 参数 `value`：输入整数。
- 返回：往返一致返回 true。
## ASL/Serialization/ZigZagCodec.h

#### `ZigZagCodec`（类型）

```cpp
class ZigZagCodec final {
```

ZigZag 有符号变长编码映射工具。

#### `ZigZagCodec::ZigZagCodec`（方法）

```cpp
ZigZagCodec()
```

静态类，禁止实例化。

#### `ZigZagCodec::Encode`（方法）

```cpp
static UInt32 Encode(Int32 value)
```

将有符号 32 位整数映射为无符号 ZigZag 编码值。

- 参数 `value`：有符号整数。
- 返回：无符号编码值。
#### `ZigZagCodec::Decode`（方法）

```cpp
static Int32 Decode(UInt32 encoded)
```

将 ZigZag 无符号值还原为有符号 32 位整数。

- 参数 `encoded`：无符号编码值。
- 返回：原始有符号整数。
## ASL/Serialization/Json/JsonCanonical.h

#### `AppendQuoted`（方法）

```cpp
inline void AppendQuoted(StringBuilder& output, const String& text)
```

函数 `AppendQuoted`：按参数完成对应操作。

- 参数 `output`：输入参数 `output`。
- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `Write`（方法）

```cpp
inline void Write(StringBuilder& output, const JsonValue& value)
```

函数 `Write`：按参数完成对应操作。

- 参数 `output`：输入参数 `output`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `ToCanonicalJson`（方法）

```cpp
inline String ToCanonicalJson(const JsonValue& value)
```

函数 `ToCanonicalJson`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `ToCanonicalJson`（方法）

```cpp
inline String ToCanonicalJson(const JsonNode& node)
```

函数 `ToCanonicalJson`：按参数完成对应操作。

- 参数 `node`：输入参数 `node`。
- 返回：操作结果。
#### `JsonCanonicalHash`（方法）

```cpp
inline UInt64 JsonCanonicalHash(const JsonValue& value)
```

函数 `JsonCanonicalHash`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `JsonCanonicalHash`（方法）

```cpp
inline UInt64 JsonCanonicalHash(const JsonNode& node)
```

函数 `JsonCanonicalHash`：按参数完成对应操作。

- 参数 `node`：输入参数 `node`。
- 返回：操作结果。
## ASL/Serialization/Json/JsonNode.h

#### `JsonNodePtr`（别名）

```cpp
using JsonNodePtr = Memory::UniquePointer<JsonNode>
```

树节点的独占句柄

#### `JsonNode`（类型）

```cpp
class JsonNode {
```

类型 `JsonNode`：职责与用法见下列公开成员。

#### `JsonNode::~JsonNode`（方法）

```cpp
virtual ~JsonNode()
```

提供 `~JsonNode` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNode::JsonNode`（方法）

```cpp
JsonNode(const JsonNode&)
```

构造 `JsonNode`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const JsonNode&`。
#### `JsonNode::operator`（方法）

```cpp
JsonNode& operator=(const JsonNode&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `JsonNode::JsonNode`（方法）

```cpp
JsonNode(JsonNode&&) noexcept
```

构造 `JsonNode`：按参数初始化实例。

- 参数 `arg1`：输入参数 `JsonNode&&`。
#### `JsonNode::operator`（方法）

```cpp
JsonNode& operator=(JsonNode&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `JsonNode::Type`（方法）

```cpp
virtual JsonType Type() const noexcept
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNode::TypeName`（方法）

```cpp
const char* TypeName() const noexcept
```

提供 `TypeName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNode::IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::IsBoolean`（方法）

```cpp
bool IsBoolean() const noexcept
```

判断 `IsBoolean` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::IsNumber`（方法）

```cpp
bool IsNumber() const noexcept
```

判断 `IsNumber` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::IsString`（方法）

```cpp
bool IsString() const noexcept
```

判断 `IsString` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::IsArray`（方法）

```cpp
bool IsArray() const noexcept
```

判断 `IsArray` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::IsObject`（方法）

```cpp
bool IsObject() const noexcept
```

判断 `IsObject` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::DeepClone`（方法）

```cpp
virtual JsonNodePtr DeepClone() const
```

深拷贝：返回一棵独立的新树

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::ToValue`（方法）

```cpp
virtual JsonValue ToValue() const
```

转回不可变的 JsonValue（可与 JsonDocument / JsonSerializer 互通）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonNode::ToJsonString`（方法）

```cpp
String ToJsonString(bool pretty = false, int indentWidth = 2) const
```

提供 `ToJsonString` 相关的功能；具体语义见实现。

- 参数 `pretty`：其类型与用途由方法签名决定。
- 参数 `indentWidth`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonNode::AsObject`（方法）

```cpp
JsonObject& AsObject()
```

提供 `AsObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNode::AsObject`（方法）

```cpp
const JsonObject& AsObject() const
```

提供 `AsObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNode::AsArray`（方法）

```cpp
JsonArray& AsArray()
```

提供 `AsArray` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNode::AsArray`（方法）

```cpp
const JsonArray& AsArray() const
```

提供 `AsArray` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonNode::Parse`（方法）

```cpp
static JsonNodePtr Parse( const String& text, const JsonDocumentOptions& options = JsonDocumentOptions())
```

解析失败抛 FormatException

#### `JsonNode::FromValue`（方法）

```cpp
static JsonNodePtr FromValue(const JsonValue& value)
```

从输入构造或解析出 `FromValue` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive`（类型）

```cpp
class JsonPrimitive final : public JsonNode {
```

类型 `JsonPrimitive`：职责与用法见下列公开成员。

#### `JsonPrimitive::JsonPrimitive`（方法）

```cpp
explicit JsonPrimitive(JsonValue primitive) noexcept : value(std::move(primitive))
```

提供 `JsonPrimitive` 相关的功能；具体语义见实现。

- 参数 `primitive`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::CreateNull`（方法）

```cpp
static JsonNodePtr CreateNull()
```

构造并返回 `CreateNull` 描述的新实例或结果。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Create`（方法）

```cpp
static JsonNodePtr Create(bool boolean)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `boolean`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Create`（方法）

```cpp
static JsonNodePtr Create(double number)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `number`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Create`（方法）

```cpp
static JsonNodePtr Create(Int32 number)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `number`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Create`（方法）

```cpp
static JsonNodePtr Create(Int64 number)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `number`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Create`（方法）

```cpp
static JsonNodePtr Create(const String& text)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Create`（方法）

```cpp
static JsonNodePtr Create(const char* text)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Type`（方法）

```cpp
JsonType Type() const noexcept override
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::Value`（方法）

```cpp
const JsonValue& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::AsBoolean`（方法）

```cpp
bool AsBoolean(bool fallback = false) const noexcept
```

提供 `AsBoolean` 相关的功能；具体语义见实现。

- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::AsNumber`（方法）

```cpp
double AsNumber(double fallback = 0.0) const noexcept
```

提供 `AsNumber` 相关的功能；具体语义见实现。

- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::AsInteger`（方法）

```cpp
Int64 AsInteger(Int64 fallback = 0) const noexcept
```

提供 `AsInteger` 相关的功能；具体语义见实现。

- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::AsString`（方法）

```cpp
String AsString(const String& fallback = String()) const
```

提供 `AsString` 相关的功能；具体语义见实现。

- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::DeepClone`（方法）

```cpp
JsonNodePtr DeepClone() const override
```

提供 `DeepClone` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonPrimitive::ToValue`（方法）

```cpp
JsonValue ToValue() const override
```

提供 `ToValue` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonArray`（类型）

```cpp
class JsonArray final : public JsonNode {
```

类型 `JsonArray`：职责与用法见下列公开成员。

#### `JsonArray::JsonArray`（方法）

```cpp
JsonArray()
```

提供 `JsonArray` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::JsonArray`（方法）

```cpp
JsonArray(JsonArray&&) noexcept
```

构造 `JsonArray`：按参数初始化实例。

- 参数 `arg1`：输入参数 `JsonArray&&`。
#### `JsonArray::operator`（方法）

```cpp
JsonArray& operator=(JsonArray&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `JsonArray::Type`（方法）

```cpp
JsonType Type() const noexcept override
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `JsonArray::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonArray::operator`（方法）

```cpp
JsonNode& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `JsonArray::operator`（方法）

```cpp
const JsonNode& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `JsonArray::Add`（方法）

```cpp
JsonArray& Add(JsonNodePtr item)
```

追加一个节点（接管所有权）

- 参数 `item`：单个元素。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonArray::Add`（方法）

```cpp
JsonArray& Add(const JsonValue& value)
```

追加一个标量（便捷重载）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonArray::Insert`（方法）

```cpp
JsonArray& Insert(SizeType index, JsonNodePtr item)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 参数 `item`：单个元素。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::RemoveAt`（方法）

```cpp
bool RemoveAt(SizeType index)
```

移除 `RemoveAt` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::TakeAt`（方法）

```cpp
JsonNodePtr TakeAt(SizeType index)
```

移出某个位置的节点（所有权交给调用方）

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::Items`（方法）

```cpp
const Collections::List<JsonNodePtr>& Items() const noexcept
```

提供 `Items` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::DeepClone`（方法）

```cpp
JsonNodePtr DeepClone() const override
```

提供 `DeepClone` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonArray::ToValue`（方法）

```cpp
JsonValue ToValue() const override
```

提供 `ToValue` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `JsonObject`（类型）

```cpp
class JsonObject final : public JsonNode {
```

类型 `JsonObject`：职责与用法见下列公开成员。

#### `JsonObject::JsonObject`（方法）

```cpp
JsonObject()
```

提供 `JsonObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonObject::JsonObject`（方法）

```cpp
JsonObject(JsonObject&&) noexcept
```

构造 `JsonObject`：按参数初始化实例。

- 参数 `arg1`：输入参数 `JsonObject&&`。
#### `JsonObject::operator`（方法）

```cpp
JsonObject& operator=(JsonObject&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `JsonObject::Type`（方法）

```cpp
JsonType Type() const noexcept override
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonObject::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `JsonObject::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonObject::ContainsKey`（方法）

```cpp
bool ContainsKey(const String& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonObject::TryGetProperty`（方法）

```cpp
JsonNode* TryGetProperty(const String& key) const
```

查找成员；不存在返回 nullptr

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonObject::GetProperty`（方法）

```cpp
JsonNode& GetProperty(const String& key) const
```

取成员，不存在时抛 KeyNotFoundException

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonObject::Add`（方法）

```cpp
JsonObject& Add(const String& key, JsonNodePtr value)
```

添加成员；键已存在抛 InvalidOperationException（与 .NET 的 Add 一致）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonObject::Set`（方法）

```cpp
JsonObject& Set(const String& key, JsonNodePtr value)
```

设置成员（存在则替换，保持原有顺序）

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonObject::Set`（方法）

```cpp
JsonObject& Set(const String& key, const JsonValue& value)
```

便捷重载：直接放标量

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `JsonObject::Remove`（方法）

```cpp
bool Remove(const String& key)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonObject::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonObject::Members`（方法）

```cpp
const Collections::List<Pair<String, JsonNodePtr>>& Members() const noexcept
```

提供 `Members` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonObject::DeepClone`（方法）

```cpp
JsonNodePtr DeepClone() const override
```

提供 `DeepClone` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JsonObject::ToValue`（方法）

```cpp
JsonValue ToValue() const override
```

提供 `ToValue` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `AsObject`（方法）

```cpp
inline JsonObject& JsonNode::AsObject()
```

函数 `AsObject`：按参数完成对应操作。

- 返回：操作结果。
#### `AsObject`（方法）

```cpp
inline const JsonObject& JsonNode::AsObject() const
```

函数 `AsObject`：按参数完成对应操作。

- 返回：操作结果。
#### `AsArray`（方法）

```cpp
inline JsonArray& JsonNode::AsArray()
```

函数 `AsArray`：按参数完成对应操作。

- 返回：操作结果。
#### `AsArray`（方法）

```cpp
inline const JsonArray& JsonNode::AsArray() const
```

函数 `AsArray`：按参数完成对应操作。

- 返回：操作结果。
#### `FromValue`（方法）

```cpp
inline JsonNodePtr JsonNode::FromValue(const JsonValue& value)
```

函数 `FromValue`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Parse`（方法）

```cpp
inline JsonNodePtr JsonNode::Parse(const String& text, const JsonDocumentOptions& options)
```

函数 `Parse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。