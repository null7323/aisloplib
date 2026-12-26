# ASL API 参考 · Globalization

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 18 |
| 类型 / 别名 | 43 |
| 方法 / 函数 | 200 |
| 字段 | 105 |
| 枚举值 | 32 |
| 符号总数 | 380 |
| 已文档化 | 380 |

## 头文件

- `ASL/Globalization/AddressFormat.h`
- `ASL/Globalization/Bcp47.h`
- `ASL/Globalization/Calendar.h`
- `ASL/Globalization/CultureInfo.h`
- `ASL/Globalization/Globalization.h`
- `ASL/Globalization/ISOWeek.h`
- `ASL/Globalization/Iban.h`
- `ASL/Globalization/JulianDay.h`
- `ASL/Globalization/LocaleFallback.h`
- `ASL/Globalization/LocaleTextPerfKernels.h`
- `ASL/Globalization/NumberSpelling.h`
- `ASL/Globalization/PhoneNumber.h`
- `ASL/Globalization/PluralRules.h`
- `ASL/Globalization/PosixTz.h`
- `ASL/Globalization/Punycode.h`
- `ASL/Globalization/RegionInfo.h`
- `ASL/Globalization/StringInfo.h`
- `ASL/Globalization/Tzif.h`

## ASL/Globalization/AddressFormat.h

#### `AddressParts`（类型）

```cpp
struct AddressParts final {
```

一条邮寄地址的各组成部分。

#### `AddressParts::Name`（字段）

```cpp
String Name
```

收件人姓名。

#### `AddressParts::Line1`（字段）

```cpp
String Line1
```

地址第一行（街道、区、门牌等）。

#### `AddressParts::Line2`（字段）

```cpp
String Line2
```

地址第二行（补充信息）。

#### `AddressParts::City`（字段）

```cpp
String City
```

城市 / 区县。

#### `AddressParts::Region`（字段）

```cpp
String Region
```

省 / 州 / 都道府县。

#### `AddressParts::PostalCode`（字段）

```cpp
String PostalCode
```

邮政编码。

#### `AddressParts::Country`（字段）

```cpp
String Country
```

国家 / 地区名称或代码。

#### `AddressFormat`（类型）

```cpp
class AddressFormat final {
```

按国家或地区规则把 `AddressParts` 拼成多行地址，并做粗粒度校验。

#### `AddressFormat::NormalizeCountry`（方法）

```cpp
static String NormalizeCountry(StringView code)
```

把国家代码 / 别名规范化为支持的 ISO 两位代码；不支持时返回空串。

- 参数 `code`：国家代码或别名。
- 返回："CN" / "US" / "JP" 等已支持代码，否则空串。
- 说明：大小写不敏感；接受三位代码、英文别名与常见中文别名（中国 / 美国 / 日本 / 英国）。
#### `AddressFormat::Format`（方法）

```cpp
static String Format(const AddressParts& parts, StringView country = StringView())
```

按国家规则把地址各部分拼成多行字符串。

- 参数 `parts`：地址各部分。
- 参数 `country`：国家代码或别名；为空时使用通用顺序。
- 返回：格式化后的多行地址。
- 说明：CN：姓名行 + "国家 省 市 区 邮编" 单行； US：Name / Line1 / City, Region ZIP / Country； JP：姓名行 + "〒邮编" 行 + 地区行 + Country 行； 其它（含空 country 与未知代码）：Name / Line1 / Line2 / City Region Postal / Country。 空字段不会留下空行，末尾可能带换行符。
#### `AddressFormat::Validate`（方法）

```cpp
static bool Validate(const AddressParts& parts, String& error)
```

校验必填字段与国家相关的邮编形态。

- 参数 `parts`：地址各部分。
- 参数 `error`：失败时写入可读错误信息。
- 返回：全部通过时返回 true。
- 说明：Name 与 City 不可为空；CN 邮编为 6 位数字，US 为 5 位或 ZIP+4， JP 为 7 位且形如 3-4；其它国家不校验邮编。成功时清空 error。
## ASL/Globalization/Bcp47.h

#### `LanguageTag`（类型）

```cpp
struct LanguageTag final {
```

解析后的语言标签。

#### `LanguageTag::Language`（字段）

```cpp
std::string Language
```

主语言（小写）。

#### `LanguageTag::Extlang`（字段）

```cpp
std::vector<std::string> Extlang
```

扩展语言（每个 3 alpha，小写）。

#### `LanguageTag::Script`（字段）

```cpp
std::string Script
```

文字（4 alpha，规范为首字母大写）。

#### `LanguageTag::Region`（字段）

```cpp
std::string Region
```

地区（2 alpha 或 3 数字，规范为大写）。

#### `LanguageTag::Variants`（字段）

```cpp
std::vector<std::string> Variants
```

变体（小写）。

#### `LanguageTag::Extensions`（字段）

```cpp
std::vector<std::pair<char, std::vector<std::string>>> Extensions
```

扩展：单例 + 子标签。

#### `LanguageTag::PrivateUse`（字段）

```cpp
std::vector<std::string> PrivateUse
```

私有子标签（小写）。

#### `Bcp47`（类型）

```cpp
class Bcp47 final {
```

BCP 47 工具。

#### `Bcp47::Bcp47`（方法）

```cpp
Bcp47()
```

构造 `Bcp47`：按参数初始化实例。

#### `Bcp47::Parse`（方法）

```cpp
static bool Parse(const std::string& text, LanguageTag& tag)
```

解析标签；失败返回 false 且 tag 不变。

#### `Bcp47::Format`（方法）

```cpp
static std::string Format(const LanguageTag& tag)
```

按规范大小写输出。

#### `Bcp47::Canonicalize`（方法）

```cpp
static std::string Canonicalize(const std::string& text)
```

解析并按规范大小写重写；非法返回空串。

#### `Bcp47::IsValid`（方法）

```cpp
static bool IsValid(const std::string& text)
```

语法是否合法。

## ASL/Globalization/Calendar.h

#### `CalendarWeekRule`（类型）

```cpp
enum class CalendarWeekRule : UInt8 {
```

类型 `CalendarWeekRule`：职责与用法见下列公开成员。

#### `FirstDay`（枚举值）

```cpp
FirstDay = 0
```

枚举值 `FirstDay`。

#### `FirstFullWeek`（枚举值）

```cpp
FirstFullWeek = 1
```

枚举值 `FirstFullWeek`。

#### `FirstFourDayWeek`（枚举值）

```cpp
FirstFourDayWeek = 2
```

枚举值 `FirstFourDayWeek`。

#### `GregorianCalendarTypes`（类型）

```cpp
enum class GregorianCalendarTypes : UInt8 {
```

类型 `GregorianCalendarTypes`：职责与用法见下列公开成员。

#### `Localized`（枚举值）

```cpp
Localized = 1
```

枚举值 `Localized`。

#### `USEnglish`（枚举值）

```cpp
USEnglish = 2
```

枚举值 `USEnglish`。

#### `MiddleEastFrench`（枚举值）

```cpp
MiddleEastFrench = 9
```

枚举值 `MiddleEastFrench`。

#### `Arabic`（枚举值）

```cpp
Arabic = 10
```

枚举值 `Arabic`。

#### `TransliteratedEnglish`（枚举值）

```cpp
TransliteratedEnglish = 11
```

枚举值 `TransliteratedEnglish`。

#### `TransliteratedFrench`（枚举值）

```cpp
TransliteratedFrench = 12
```

枚举值 `TransliteratedFrench`。

#### `Calendar`（类型）

```cpp
class Calendar {
```

类型 `Calendar`：职责与用法见下列公开成员。

#### `Calendar::Calendar`（方法）

```cpp
Calendar()
```

提供 `Calendar` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::~Calendar`（方法）

```cpp
virtual ~Calendar()
```

提供 `~Calendar` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::Calendar`（方法）

```cpp
Calendar(const Calendar&)
```

构造 `Calendar`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Calendar&`。
#### `Calendar::operator`（方法）

```cpp
Calendar& operator=(const Calendar&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `Calendar::Era`（方法）

```cpp
virtual Int32 Era() const noexcept
```

提供 `Era` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::IsLeapYear`（方法）

```cpp
virtual bool IsLeapYear(Int32 year) const
```

判断 `IsLeapYear` 描述的条件是否成立。

- 参数 `year`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Calendar::DaysInMonth`（方法）

```cpp
virtual Int32 DaysInMonth(Int32 year, Int32 month) const
```

提供 `DaysInMonth` 相关的功能；具体语义见实现。

- 参数 `year`：其类型与用途由方法签名决定。
- 参数 `month`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::DaysInYear`（方法）

```cpp
virtual Int32 DaysInYear(Int32 year) const
```

提供 `DaysInYear` 相关的功能；具体语义见实现。

- 参数 `year`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::GetYear`（方法）

```cpp
virtual Int32 GetYear(const DateTime& time) const
```

获取 `GetYear` 对应的值；只读，不改变对象状态。

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Calendar::GetMonth`（方法）

```cpp
virtual Int32 GetMonth(const DateTime& time) const
```

获取 `GetMonth` 对应的值；只读，不改变对象状态。

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Calendar::GetDayOfMonth`（方法）

```cpp
virtual Int32 GetDayOfMonth(const DateTime& time) const
```

获取 `GetDayOfMonth` 对应的值；只读，不改变对象状态。

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Calendar::GetDayOfWeek`（方法）

```cpp
virtual Int32 GetDayOfWeek(const DateTime& time) const
```

获取 `GetDayOfWeek` 对应的值；只读，不改变对象状态。

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Calendar::AddDays`（方法）

```cpp
virtual DateTime AddDays(const DateTime& time, Int32 days) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `time`：其类型与用途由方法签名决定。
- 参数 `days`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::AddHours`（方法）

```cpp
virtual DateTime AddHours(const DateTime& time, Int32 hours) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `time`：其类型与用途由方法签名决定。
- 参数 `hours`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::AddMinutes`（方法）

```cpp
virtual DateTime AddMinutes(const DateTime& time, Int32 minutes) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `time`：其类型与用途由方法签名决定。
- 参数 `minutes`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::AddMonths`（方法）

```cpp
virtual DateTime AddMonths(const DateTime& time, Int32 months) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `time`：其类型与用途由方法签名决定。
- 参数 `months`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::AddYears`（方法）

```cpp
virtual DateTime AddYears(const DateTime& time, Int32 years) const
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `time`：其类型与用途由方法签名决定。
- 参数 `years`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Calendar::GetWeekOfYear`（方法）

```cpp
Int32 GetWeekOfYear(const DateTime& time, CalendarWeekRule rule, ASL::Time::DayOfWeek firstDayOfWeek) const
```

函数 `GetWeekOfYear`：按参数完成对应操作。

- 参数 `time`：输入参数 `time`。
- 参数 `rule`：输入参数 `rule`。
- 参数 `firstDayOfWeek`：输入参数 `firstDayOfWeek`。
- 返回：操作结果。
#### `Calendar::ToDateTime`（方法）

```cpp
virtual DateTime ToDateTime(Int32 year, Int32 month, Int32 day, Int32 hour, Int32 minute, Int32 second, Int32 millisecond = 0) const
```

函数 `ToDateTime`：按参数完成对应操作。

- 参数 `year`：输入参数 `year`。
- 参数 `month`：输入参数 `month`。
- 参数 `day`：输入参数 `day`。
- 参数 `hour`：输入参数 `hour`。
- 参数 `minute`：输入参数 `minute`。
- 参数 `second`：输入参数 `second`。
- 参数 `millisecond`：输入参数 `millisecond`。
- 返回：操作结果。
#### `Calendar::Eras`（方法）

```cpp
virtual Collections::List<Int32> Eras() const
```

提供 `Eras` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GregorianCalendar`（类型）

```cpp
class GregorianCalendar final : public Calendar {
```

类型 `GregorianCalendar`：职责与用法见下列公开成员。

#### `GregorianCalendar::GregorianCalendar`（方法）

```cpp
GregorianCalendar()
```

提供 `GregorianCalendar` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GregorianCalendar::GregorianCalendar`（方法）

```cpp
explicit GregorianCalendar(GregorianCalendarTypes types) : calendarType(types)
```

提供 `GregorianCalendar` 相关的功能；具体语义见实现。

- 参数 `types`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GregorianCalendar::CalendarType`（方法）

```cpp
GregorianCalendarTypes CalendarType() const noexcept
```

提供 `CalendarType` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GregorianCalendar::SetCalendarType`（方法）

```cpp
void SetCalendarType(GregorianCalendarTypes types) noexcept
```

设置 `SetCalendarType` 对应的值；校验与副作用见实现。

- 参数 `types`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GregorianCalendar::IsLeapYear`（方法）

```cpp
bool IsLeapYear(Int32 year) const override
```

判断 `IsLeapYear` 描述的条件是否成立。

- 参数 `year`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `GregorianCalendar::DaysInMonth`（方法）

```cpp
Int32 DaysInMonth(Int32 year, Int32 month) const override
```

提供 `DaysInMonth` 相关的功能；具体语义见实现。

- 参数 `year`：其类型与用途由方法签名决定。
- 参数 `month`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GregorianCalendar::DaysInYear`（方法）

```cpp
Int32 DaysInYear(Int32 year) const override
```

提供 `DaysInYear` 相关的功能；具体语义见实现。

- 参数 `year`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `GregorianCalendar::Default`（方法）

```cpp
static GregorianCalendar& Default()
```

提供 `Default` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Globalization/CultureInfo.h

#### `CompareOptions`（类型）

```cpp
enum class CompareOptions : Int32 {
```

类型 `CompareOptions`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `IgnoreCase`（枚举值）

```cpp
IgnoreCase = 1
```

枚举值 `IgnoreCase`。

#### `IgnoreNonSpace`（枚举值）

```cpp
IgnoreNonSpace = 2
```

枚举值 `IgnoreNonSpace`。

#### `IgnoreSymbols`（枚举值）

```cpp
IgnoreSymbols = 4
```

枚举值 `IgnoreSymbols`。

#### `IgnoreKanaType`（枚举值）

```cpp
IgnoreKanaType = 8
```

枚举值 `IgnoreKanaType`。

#### `IgnoreWidth`（枚举值）

```cpp
IgnoreWidth = 16
```

枚举值 `IgnoreWidth`。

#### `Ordinal`（枚举值）

```cpp
Ordinal = 0x40000000
```

枚举值 `Ordinal`。

#### `OrdinalIgnoreCase`（枚举值）

```cpp
OrdinalIgnoreCase = 0x10000000 | 1
```

枚举值 `OrdinalIgnoreCase`。

#### `StringSort`（枚举值）

```cpp
StringSort = 0x20000000
```

枚举值 `StringSort`。

#### `NumericOrdering`（枚举值）

```cpp
NumericOrdering = 0x00000020
```

.NET 10 新增：数字按数值大小比较（"file10" > "file2"）

#### `CompareOptionsExtensions`（类型）

```cpp
class CompareOptionsExtensions {
```

类型 `CompareOptionsExtensions`：职责与用法见下列公开成员。

#### `CompareOptionsExtensions::HasFlag`（方法）

```cpp
static inline bool HasFlag(CompareOptions value, CompareOptions flag) noexcept
```

判断当前对象是否具有 `HasFlag` 描述的特征或成员。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `NumberFormatInfo`（类型）

```cpp
class NumberFormatInfo {
```

类型 `NumberFormatInfo`：职责与用法见下列公开成员。

#### `NumberFormatInfo::DecimalSeparator`（字段）

```cpp
String DecimalSeparator
```

保存 `DecimalSeparator` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::GroupSeparator`（字段）

```cpp
String GroupSeparator
```

保存 `GroupSeparator` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::NegativeSign`（字段）

```cpp
String NegativeSign
```

保存 `NegativeSign` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::PositiveSign`（字段）

```cpp
String PositiveSign
```

保存 `PositiveSign` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::CurrencySymbol`（字段）

```cpp
String CurrencySymbol
```

保存 `CurrencySymbol` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::NaN`（字段）

```cpp
String NaN
```

保存 `NaN` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::PositiveInfinity`（字段）

```cpp
String PositiveInfinity
```

保存 `PositiveInfinity` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::NegativeInfinity`（字段）

```cpp
String NegativeInfinity
```

保存 `NegativeInfinity` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::NumberDecimalDigits`（字段）

```cpp
Int32 NumberDecimalDigits
```

保存 `NumberDecimalDigits` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::CurrencyDecimalDigits`（字段）

```cpp
Int32 CurrencyDecimalDigits
```

保存 `CurrencyDecimalDigits` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::UseGroupSeparator`（字段）

```cpp
bool UseGroupSeparator
```

保存 `UseGroupSeparator` 的状态；类型与取值范围见声明。

#### `NumberFormatInfo::NumberFormatInfo`（方法）

```cpp
NumberFormatInfo() : DecimalSeparator(".") , GroupSeparator(",") , NegativeSign("-") , PositiveSign("") , CurrencySymbol("\u00A4") , NaN("NaN") , PositiveInfinity("Infinity") , NegativeInfinity("-Infinity") , NumberDecimalDigits(2) , CurrencyDecimalDigits(2) , UseGroupSeparator(true)
```

提供 `NumberFormatInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NumberFormatInfo::FormatInt64`（方法）

```cpp
String FormatInt64(Int64 value) const
```

千分位分组：从右往左每 3 位插入 GroupSeparator

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NumberFormatInfo::FormatDouble`（方法）

```cpp
String FormatDouble(double value, Int32 decimalDigits = -1) const
```

提供 `FormatDouble` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `decimalDigits`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `NumberFormatInfo::TryParse`（方法）

```cpp
bool TryParse(const String& text, double& value) const
```

解析（接受分组分隔符与正负号）；失败返回 false

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DateTimeFormatInfo`（类型）

```cpp
class DateTimeFormatInfo {
```

类型 `DateTimeFormatInfo`：职责与用法见下列公开成员。

#### `DateTimeFormatInfo::ShortDatePattern`（字段）

```cpp
String ShortDatePattern
```

保存 `ShortDatePattern` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::LongDatePattern`（字段）

```cpp
String LongDatePattern
```

保存 `LongDatePattern` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::ShortTimePattern`（字段）

```cpp
String ShortTimePattern
```

保存 `ShortTimePattern` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::LongTimePattern`（字段）

```cpp
String LongTimePattern
```

保存 `LongTimePattern` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::DateSeparator`（字段）

```cpp
String DateSeparator
```

保存 `DateSeparator` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::TimeSeparator`（字段）

```cpp
String TimeSeparator
```

保存 `TimeSeparator` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::AMDesignator`（字段）

```cpp
String AMDesignator
```

保存 `AMDesignator` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::PMDesignator`（字段）

```cpp
String PMDesignator
```

保存 `PMDesignator` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::MonthNames`（字段）

```cpp
Collections::List<String> MonthNames
```

保存 `MonthNames` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::AbbreviatedMonthNames`（字段）

```cpp
Collections::List<String> AbbreviatedMonthNames
```

保存 `AbbreviatedMonthNames` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::DayNames`（字段）

```cpp
Collections::List<String> DayNames
```

保存 `DayNames` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::AbbreviatedDayNames`（字段）

```cpp
Collections::List<String> AbbreviatedDayNames
```

保存 `AbbreviatedDayNames` 的状态；类型与取值范围见声明。

#### `DateTimeFormatInfo::DateTimeFormatInfo`（方法）

```cpp
DateTimeFormatInfo()
```

提供 `DateTimeFormatInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTimeFormatInfo::Format`（方法）

```cpp
String Format(const Time::DateTime& time, const String& pattern) const
```

按自定义模式格式化（支持 y/M/d/H/h/m/s/f/t 与引号字面量）

- 参数 `time`：其类型与用途由方法签名决定。
- 参数 `pattern`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextInfo`（类型）

```cpp
class TextInfo {
```

类型 `TextInfo`：职责与用法见下列公开成员。

#### `TextInfo::ToLowerChar`（方法）

```cpp
static char ToLowerChar(char character) noexcept
```

单字符小写（供比较使用，避免为每个字符构造 String）

- 参数 `character`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TextInfo::ToUpperChar`（方法）

```cpp
static char ToUpperChar(char character) noexcept
```

提供 `ToUpperChar` 相关的功能；具体语义见实现。

- 参数 `character`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TextInfo::ToUpper`（方法）

```cpp
static String ToUpper(const String& text)
```

提供 `ToUpper` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TextInfo::ToLower`（方法）

```cpp
static String ToLower(const String& text)
```

提供 `ToLower` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TextInfo::ToTitleCase`（方法）

```cpp
static String ToTitleCase(const String& text)
```

每个单词首字母大写、其余小写（以空格/连字符/下划线分词）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CompareInfo`（类型）

```cpp
class CompareInfo {
```

类型 `CompareInfo`：职责与用法见下列公开成员。

#### `CompareInfo::Compare`（方法）

```cpp
static Int32 Compare(const String& left, const String& right, CompareOptions options = CompareOptions::None)
```

函数 `Compare`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `CompareInfo::StartsWith`（方法）

```cpp
static bool StartsWith(const String& source, const String& value, CompareOptions options = CompareOptions::None)
```

函数 `StartsWith`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `CompareInfo::EndsWith`（方法）

```cpp
static bool EndsWith(const String& source, const String& value, CompareOptions options = CompareOptions::None)
```

函数 `EndsWith`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 参数 `value`：输入参数 `value`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `CompareInfo::IndexOf`（方法）

```cpp
static SizeType IndexOf(const String& source, const String& value, CompareOptions options = CompareOptions::None)
```

简单子串查找（不区分大小写时按小写比较）

#### `CultureInfo`（类型）

```cpp
class CultureInfo {
```

类型 `CultureInfo`：职责与用法见下列公开成员。

#### `CultureInfo::CultureInfo`（方法）

```cpp
CultureInfo() : cultureName("") , englishName("Invariant Language (Invariant Country)")
```

提供 `CultureInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::GetCultureInfo`（方法）

```cpp
static CultureInfo GetCultureInfo(const String& name)
```

按名称取文化；未知名称保留名字并回退到不变格式

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::InvariantCulture`（方法）

```cpp
static CultureInfo InvariantCulture()
```

提供 `InvariantCulture` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::CurrentCulture`（方法）

```cpp
static CultureInfo CurrentCulture()
```

提供 `CurrentCulture` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::EnglishName`（方法）

```cpp
const String& EnglishName() const noexcept
```

提供 `EnglishName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::NumberFormat`（方法）

```cpp
NumberFormatInfo& NumberFormat() noexcept
```

提供 `NumberFormat` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::NumberFormat`（方法）

```cpp
const NumberFormatInfo& NumberFormat() const noexcept
```

提供 `NumberFormat` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::DateTimeFormat`（方法）

```cpp
DateTimeFormatInfo& DateTimeFormat() noexcept
```

提供 `DateTimeFormat` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::DateTimeFormat`（方法）

```cpp
const DateTimeFormatInfo& DateTimeFormat() const noexcept
```

提供 `DateTimeFormat` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `CultureInfo::ToString`（方法）

```cpp
String ToString(Int64 value) const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CultureInfo::ToString`（方法）

```cpp
String ToString(double value, Int32 decimalDigits = -1) const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `decimalDigits`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CultureInfo::FormatShortDate`（方法）

```cpp
String FormatShortDate(const Time::DateTime& time) const
```

短日期（按文化的 ShortDatePattern）

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CultureInfo::FormatLongDate`（方法）

```cpp
String FormatLongDate(const Time::DateTime& time) const
```

长日期

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `CultureInfo::FormatIso8601`（方法）

```cpp
static String FormatIso8601(const Time::DateTime& time)
```

ISO 8601（与区域性无关）

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Globalization/ISOWeek.h

#### `ISOWeek`（类型）

```cpp
class ISOWeek {
```

类型 `ISOWeek`：职责与用法见下列公开成员。

#### `ISOWeek::GetWeekOfYear`（方法）

```cpp
static Int32 GetWeekOfYear(const Time::DateTime& time) noexcept
```

对应 ISOWeek.GetWeekOfYear

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ISOWeek::GetYear`（方法）

```cpp
static Int32 GetYear(const Time::DateTime& time) noexcept
```

对应 ISOWeek.GetYear：返回该周所属的 ISO 年份

- 参数 `time`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ISOWeek::ToDateTime`（方法）

```cpp
static Time::DateTime ToDateTime(Int32 year, Int32 week, Time::DayOfWeek dayOfWeek)
```

对应 ISOWeek.ToDateTime：由 ISO 年 / 周 / 星期几构造日期

- 参数 `year`：其类型与用途由方法签名决定。
- 参数 `week`：其类型与用途由方法签名决定。
- 参数 `dayOfWeek`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ISOWeek::GetYearEnd`（方法）

```cpp
static Time::DateTime GetYearEnd(Int32 year) noexcept
```

该 ISO 年的最后一天

- 参数 `year`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ISOWeek::GetYearStart`（方法）

```cpp
static Time::DateTime GetYearStart(Int32 year) noexcept
```

该 ISO 年的第一天

- 参数 `year`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Globalization/Iban.h

#### `Iban`（类型）

```cpp
class Iban final {
```

IBAN 静态门面：无状态、全部公开 API 为 PascalCase 静态方法。

#### `Iban::IbanInfo`（类型）

```cpp
struct IbanInfo final {
```

一次解析的结构化结果：国家码、校验位、BBAN 三段分开保存。

- 说明：保留三段而不是只给规范串，是为了让调用方无需再次切分（避免重复解析）； Format() / PrintFormat() 可从任意来源（手工构造或 TryParse）还原输出。 注意：本结构只保证"字段存在"，字段是否构成合法 IBAN 由 TryParse 决定， 手工填写的字段不会自动做 mod-97 校验。
#### `Iban::IbanInfo::CountryCode`（字段）

```cpp
String CountryCode
```

两位国家码（大写字母）。

#### `Iban::IbanInfo::CheckDigits`（字段）

```cpp
String CheckDigits
```

两位校验位（数字字符）。

#### `Iban::IbanInfo::Bban`（字段）

```cpp
String Bban
```

银行账号基本标识 BBAN（大写字母 + 数字）。

#### `Iban::IbanInfo::Format`（方法）

```cpp
String Format() const
```

还原为规范 IBAN（全大写、无空格）。

- 返回：国家码 + 校验位 + BBAN 拼接后的字符串。
#### `Iban::IbanInfo::PrintFormat`（方法）

```cpp
String PrintFormat() const
```

还原为便于人眼阅读的打印格式：每 4 字符一组，空格分隔。

- 返回：带分组空格的字符串。
- 说明：最后一组可以不足 4 字符（例如英国 IBAN 末尾是 2 字符）。
#### `Iban::Iban`（方法）

```cpp
Iban()
```

构造 `Iban`：按参数初始化实例。

#### `Iban::TryParse`（方法）

```cpp
static bool TryParse(const StringView& text, IbanInfo& result)
```

解析并完整校验 IBAN：去空白、统一大写、检查结构、执行 mod-97。

- 参数 `text`：待解析文本，可含空格、可大小写混合。
- 参数 `result`：成功时写入三段字段；失败时保持原样（不产生半解析结果）。
- 返回：是合法 IBAN 则 true。
#### `Iban::IsValid`（方法）

```cpp
static bool IsValid(const StringView& text)
```

是否为合法 IBAN（TryParse 的便捷包装，不需要结构化结果时用）。

- 参数 `text`：待校验文本。
- 返回：是合法 IBAN 则 true。
#### `Iban::ComputeCheckDigits`（方法）

```cpp
static String ComputeCheckDigits(const StringView& countryCode, const StringView& bban)
```

按 ISO 13616 计算校验位：构造 BBAN + countryCode + "00"，mod-97 后取 98 - 余数。

- 参数 `countryCode`：两位国家码（大小写不敏感）。
- 参数 `bban`：BBAN（大小写不敏感，不含空格）。
- 返回：两位数字校验位；参数非法时返回空 String。
- 说明：countryCode 必须是恰好两位 ASCII 字母；bban 必须非空且只含 ASCII 字母/数字。 这里不接受空白（BBAN 的规范形式无空格），与 TryParse 的输入宽容度有意不同： 生成校验位是"写"操作，输入应当精确；解析是"读"操作，才需要容忍用户排版。 "00" 追加在末尾与验证时的"前 4 后移"互为逆运算，这是算法正确性的关键。
#### `Iban::Format`（方法）

```cpp
static String Format(const StringView& countryCode, const StringView& checkDigits, const StringView& bban)
```

拼接规范 IBAN：各段统一大写并剔除空白。

- 参数 `countryCode`：国家码。
- 参数 `checkDigits`：校验位。
- 参数 `bban`：BBAN。
- 返回：全大写、无空格的 IBAN。
#### `Iban::GetCountryCode`（方法）

```cpp
static String GetCountryCode(const StringView& text)
```

提取合法 IBAN 的国家码；非法输入返回空 String。

- 参数 `text`：待提取文本。
- 返回：两位大写国家码，或空 String。
#### `Iban::GetBban`（方法）

```cpp
static String GetBban(const StringView& text)
```

提取合法 IBAN 的 BBAN；非法输入返回空 String。

- 参数 `text`：待提取文本。
- 返回：大写 BBAN，或空 String。
#### `IbanInfo`（别名）

```cpp
using IbanInfo = Iban::IbanInfo
```

命名空间级别名：让 IbanInfo 既可写作 Iban::IbanInfo 也可写作 Globalization::IbanInfo。

- 说明：两者是同一类型；提供别名是为了兼容不同的使用习惯，不引入任何新类型。
#### `Format`（方法）

```cpp
inline String Iban::IbanInfo::Format() const
```

函数 `Format`：按参数完成对应操作。

- 返回：操作结果。
#### `PrintFormat`（方法）

```cpp
inline String Iban::IbanInfo::PrintFormat() const
```

函数 `PrintFormat`：按参数完成对应操作。

- 返回：操作结果。
#### `TryParse`（方法）

```cpp
inline bool Iban::TryParse(const StringView& text, IbanInfo& result)
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `IsValid`（方法）

```cpp
inline bool Iban::IsValid(const StringView& text)
```

函数 `IsValid`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ComputeCheckDigits`（方法）

```cpp
inline String Iban::ComputeCheckDigits(const StringView& countryCode, const StringView& bban)
```

函数 `ComputeCheckDigits`：按参数完成对应操作。

- 参数 `countryCode`：输入参数 `countryCode`。
- 参数 `bban`：输入参数 `bban`。
- 返回：操作结果。
#### `Format`（方法）

```cpp
inline String Iban::Format(const StringView& countryCode, const StringView& checkDigits, const StringView& bban)
```

函数 `Format`：按参数完成对应操作。

- 参数 `countryCode`：输入参数 `countryCode`。
- 参数 `checkDigits`：输入参数 `checkDigits`。
- 参数 `bban`：输入参数 `bban`。
- 返回：操作结果。
#### `GetCountryCode`（方法）

```cpp
inline String Iban::GetCountryCode(const StringView& text)
```

函数 `GetCountryCode`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `GetBban`（方法）

```cpp
inline String Iban::GetBban(const StringView& text)
```

函数 `GetBban`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
## ASL/Globalization/JulianDay.h

#### `JulianDayParts`（类型）

```cpp
struct JulianDayParts final {
```

儒略日的分解结果：日历年月日 + 日内 UT 小数部分。

- 说明：对应一次 ToGregorian / ToJulian 调用的返回值。Fraction 与 Year/Month/Day 同属一个 JD 瞬时，关系恒为 JD = JDN(Year,Month,Day) - 0.5 + Fraction。
#### `JulianDayParts::Year`（字段）

```cpp
Int32 Year
```

天文年编号的年份（1 BC = 0，更早为负数）。

#### `JulianDayParts::Day`（字段）

```cpp
UInt8 Month, Day
```

月份（1..12）与日（1..该月天数）。

#### `JulianDayParts::Fraction`（字段）

```cpp
Float64 Fraction
```

日内 UT 小数部分，取值 [0,1)；0 为当日 00:00 UT。

#### `FloorDiv`（方法）

```cpp
inline Int64 FloorDiv(Int64 dividend, Int64 divisor) noexcept
```

对正除数做数学上的向下取整除法（floor division）。

- 参数 `dividend`：被除数，可为负。
- 参数 `divisor`：除数，必须为正。
- 返回：不大于 dividend/divisor 的最大整数。
- 说明：C++ 的整数除法向零截断，而 era 分解需要 floor 语义；负余数时把商 再减一即可。这是让公历 / 儒略历公式在公元前年份仍然正确的关键。
#### `IsGregorianLeapYear`（方法）

```cpp
inline bool IsGregorianLeapYear(Int64 year) noexcept
```

判断天文年份是否为公历闰年（proleptic Gregorian）。

- 参数 `year`：天文年编号的年份。
- 返回：是闰年返回 true。
- 说明：能被 4 整除且（不能被 100 整除，或能被 400 整除）。year 为负数时 C++ 的 % 所得余数为负，但判零不受影响，故无需特殊处理。
#### `IsJulianLeapYear`（方法）

```cpp
inline bool IsJulianLeapYear(Int64 year) noexcept
```

判断天文年份是否为儒略历闰年。

- 参数 `year`：天文年编号的年份。
- 返回：是闰年返回 true。
- 说明：儒略历每 4 年一闰（无百年例外），这正是它与公历渐行渐远的原因， 也是 CalendarGap 每过一个公历百年（1700/1800/1900...）加一的根源。
#### `DaysInMonth`（方法）

```cpp
inline UInt8 DaysInMonth(Int64 year, UInt8 month, bool gregorian) noexcept
```

返回指定历法下某年某月的天数。

- 参数 `year`：天文年编号的年份。
- 参数 `month`：月份，必须已在 [1,12] 内（由 ValidateDate 保证）。
- 参数 `gregorian`：true 用公历闰年规则，false 用儒略历。
- 返回：该月的天数（28/29/30/31）。
- 说明：供 ValidateDate 做日边界检查使用，避免越界访问月份表。
#### `ValidateDate`（方法）

```cpp
inline void ValidateDate(Int32 year, UInt8 month, UInt8 day, bool gregorian)
```

校验日历日期的月份与日是否合法。

- 参数 `year`：天文年编号的年份（任意 Int32 均合法）。
- 参数 `month`：月份，必须在 [1,12]。
- 参数 `day`：日，必须在 [1, 该月天数]。
- 参数 `gregorian`：用哪种历法的闰年规则检查 2 月。
- 返回：无返回值；非法时抛出 Runtime::ArgumentOutOfRangeException。
- 说明：年份不设边界：天文年编号允许 0 与负数。月份 / 日的越界统一走 ThrowHelper 的冷路径抛出，不污染正常转换的热路径代码尺寸。
#### `ValidateFraction`（方法）

```cpp
inline void ValidateFraction(Float64 fraction)
```

校验日内小数是否位于 [0,1)。

- 参数 `fraction`：待校验的日内 UT 小数。
- 返回：无返回值；非法时抛出 Runtime::ArgumentOutOfRangeException。
- 说明：用 !(fraction >= 0 && fraction < 1) 而非 fraction < 0 || fraction >= 1，这样 NaN 也会被判为非法，避免把 NaN 传进 JDN 计算。
#### `GregorianJdn`（方法）

```cpp
inline Int64 GregorianJdn(Int32 year, UInt8 month, UInt8 day) noexcept
```

公历日期 → 整数儒略日数 JDN。

- 参数 `year`：天文年编号的年份。
- 参数 `month`：月份 [1,12]。
- 参数 `day`：日 [1, 该月天数]。
- 返回：该公历日中午对应的整数 JDN。
- 说明：采用 Fliegel & Van Flandern (1968) 的 400 年 = 146097 日循环分解， 但以 era = floor(y/400) 平移得到恒为正的年内序号，从而对负年份也 成立。常数 1721120 = 2440588（1970-01-01 的 JDN） - 719468。
#### `JulianJdn`（方法）

```cpp
inline Int64 JulianJdn(Int32 year, UInt8 month, UInt8 day) noexcept
```

儒略历日期 → 整数儒略日数 JDN。

- 参数 `year`：天文年编号的年份。
- 参数 `month`：月份 [1,12]。
- 参数 `day`：日 [1, 该月天数]。
- 返回：该儒略历日中午对应的整数 JDN。
- 说明：与公历同构，但循环是 4 年 = 1461 日（儒略历每 4 年一闰）。 常数 1721118 由 Fliegel-Van Flandern 儒略历形式（-32083）等价推出， 使儒略历 1582-10-05 与公历 1582-10-15 同得 JDN 2299161。
#### `GregorianFromJdn`（方法）

```cpp
inline JulianDayParts GregorianFromJdn(Int64 jdn) noexcept
```

整数 JDN → 公历日期（不含日内小数）。

- 参数 `jdn`：整数儒略日数。
- 返回：分解出的年月日，Fraction 置 0。
- 说明：Hinnant civil_from_days 的闭式逆变换，是 GregorianJdn 的严格逆运算。 全程整数运算，不用 Meeus 的 floor(365.25*y) 浮点式，故无舍入误差。
#### `JulianFromJdn`（方法）

```cpp
inline JulianDayParts JulianFromJdn(Int64 jdn) noexcept
```

整数 JDN → 儒略历日期（不含日内小数）。

- 参数 `jdn`：整数儒略日数。
- 返回：分解出的年月日，Fraction 置 0。
- 说明：经典 JDN→儒略历闭式逆式（先平移 +32082 再做 1461/153 分解）， 除法改用 FloorDiv 以覆盖公元前年份；是 JulianJdn 的严格逆运算。
#### `JulianDay`（类型）

```cpp
class JulianDay final {
```

儒略日工具类：公历 / 儒略历与儒略日（JD / JDN）之间的静态互转。

- 说明：全部函数为 static，类不可实例化。年份一律使用天文年编号（1 BC = 0）。 算法依据 Meeus《Astronomical Algorithms》Ch.7 与 Fliegel & Van Flandern (1968) 的整数 JDN 公式；内部以 era + floor 除法实现以覆盖负年份。
#### `JulianDay::FromGregorian`（方法）

```cpp
static Float64 FromGregorian(Int32 year, UInt8 month, UInt8 day, Float64 fraction = 0.0)
```

公历日期（可含日内小数）→ 儒略日 JD。

- 参数 `year`：天文年编号的年份（1 BC = 0，可为负）。
- 参数 `month`：月份 [1,12]。
- 参数 `day`：日 [1, 该月天数]。
- 参数 `fraction`：日内 UT 小数 [0,1)，0 为当日 00:00 UT。
- 返回：对应的儒略日 JD，例如 2000-01-01 12:00 UT → 2451545.0。
- 说明：JD = JDN - 0.5 + fraction。JDN 用 Fliegel-Van Flandern 的 400 年循环 整数式求得，故 1957-10-04.81 UT 精确得到 Meeus 的 2436116.31。 月份 / 日越界或 fraction 不在 [0,1) 抛 Runtime::ArgumentException。
#### `JulianDay::ToGregorian`（方法）

```cpp
static JulianDayParts ToGregorian(Float64 jd)
```

儒略日 JD → 公历日期 + 日内 UT 小数。

- 参数 `jd`：儒略日（有限值，且落在可表示的 JDN 范围内）。
- 返回：公历年月日与 Fraction，满足 FromGregorian(结果) == jd。
- 说明：令 shifted = jd + 0.5，JDN = floor(shifted)，Fraction = shifted - JDN， 再用闭式逆变换求年月日。有限性 / 范围检查防止 NaN 或超大值把 浮点转成 Int64 时产生未定义行为；非法 jd 抛 Runtime::ArgumentException。
#### `JulianDay::FromJulian`（方法）

```cpp
static Float64 FromJulian(Int32 year, UInt8 month, UInt8 day, Float64 fraction = 0.0)
```

儒略历日期（可含日内小数）→ 儒略日 JD。

- 参数 `year`：天文年编号的年份（1 BC = 0，可为负）。
- 参数 `month`：月份 [1,12]。
- 参数 `day`：日 [1, 该月天数]。
- 参数 `fraction`：日内 UT 小数 [0,1)。
- 返回：对应的儒略日 JD。
- 说明：与 FromGregorian 同构，仅 JDN 改由 4 年 = 1461 日的儒略历循环式求得。 儒略历 1582-10-05 与公历 1582-10-15 因此得到相同的 JDN 2299161。 非法月份 / 日 / fraction 抛 Runtime::ArgumentException。
#### `JulianDay::ToJulian`（方法）

```cpp
static JulianDayParts ToJulian(Float64 jd)
```

儒略日 JD → 儒略历日期 + 日内 UT 小数。

- 参数 `jd`：儒略日（有限值，且落在可表示的 JDN 范围内）。
- 返回：儒略历年月日与 Fraction，满足 FromJulian(结果) == jd。
- 说明：拆分 JD 的方式与 ToGregorian 完全相同，仅日期逆变换换成儒略历 闭式式（+32082 平移 + FloorDiv），保障正负年份都能精确往返。 非法 jd 抛 Runtime::ArgumentException。
#### `JulianDay::CalendarGap`（方法）

```cpp
static Int32 CalendarGap(Int32 year, UInt8 month, UInt8 day)
```

某公历日期所处历法下，儒略历比公历超前（落后）的天数差。

- 参数 `year`：公历年份（天文年编号）。
- 参数 `month`：公历月份 [1,12]。
- 参数 `day`：公历日 [1, 该月天数]。
- 返回：1582-10-15 之前返回 0；之后返回 10/11/12/13/...
- 说明：1582-10-15 之前通行儒略历、无改历差，故返回 0。改历后按 Meeus Ch.7 的修正式 floor(Y/100) - floor(Y/400) - 2：1582 年为 10 天，1900 年起 为 13 天（每遇一个公历平百年 1700/1800/1900/2100... 再加一）。 非法日期抛 Runtime::ArgumentException。
## ASL/Globalization/LocaleFallback.h

#### `LocaleFallback`（类型）

```cpp
class LocaleFallback final {
```

LocaleFallback —— BCP-47 风格语言标签的回退链生成与解析。

#### `LocaleFallback::Chain`（方法）

```cpp
static Collections::List<String> Chain( StringView tag, StringView finalTag = StringView("und"))
```

生成 BCP-47 标签的回退链：逐级丢弃末段，再附上 finalTag。

- 参数 `tag`：BCP-47 风格标签，如 "zh-Hans-CN"。按 '-' 逐段截断；空段与 标准化后重复的子段会被忽略。传入空串时结果只有 {finalTag}。
- 参数 `finalTag`：回退链末项，默认 "und"。
- 返回：去重后的回退链，最具体的项在前。
#### `LocaleFallback::Resolve`（方法）

```cpp
static String Resolve( StringView tag, const Collections::List<String>& available, StringView finalTag = StringView("und"))
```

从回退链中挑出第一个存在于 available 的项（OrdinalIgnoreCase 匹配）。

- 参数 `tag`：待解析的 BCP-47 风格标签。
- 参数 `available`：可用标签集合；匹配不区分大小写。
- 参数 `finalTag`：回退链末项，默认 "und"。
- 返回：第一个命中的链项；没有任何命中时返回空串。
## ASL/Globalization/LocaleTextPerfKernels.h

#### `LocaleTextPerfKernels`（类型）

```cpp
class LocaleTextPerfKernels final {
```

本地化文本分类与解析内核。

#### `LocaleTextPerfKernels::LocaleTextPerfKernels`（方法）

```cpp
LocaleTextPerfKernels()
```

静态类，禁止实例化。

#### `LocaleTextPerfKernels::LocaleTextPerfKernelsCountAsciiClasses`（方法）

```cpp
static void LocaleTextPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
#### `LocaleTextPerfKernels::LocaleTextPerfKernelsParseUInt32`（方法）

```cpp
static bool LocaleTextPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `LocaleTextPerfKernels::LocaleTextPerfKernelsHash64`（方法）

```cpp
static UInt64 LocaleTextPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Globalization/NumberSpelling.h

#### `EnglishUnderTwenty`（字段）

```cpp
inline constexpr const char* EnglishUnderTwenty[] = { "zero", "one", "two", "three", "four", "five", "six", "seven", "eight", "nine", "ten", "eleven", "twelve", "thirteen", "fourteen", "fifteen", "sixteen", "seventeen", "eighteen", "nineteen"}
```

0..19 的基数词。0 也放进来，小数逐位朗读时要用到。

#### `EnglishTens`（字段）

```cpp
inline constexpr const char* EnglishTens[] = { "", "", "twenty", "thirty", "forty", "fifty", "sixty", "seventy", "eighty", "ninety"}
```

十位词；下标即十位数（0、1 留空，避免用值/10 时越界判断）。

#### `EnglishScales`（字段）

```cpp
inline constexpr const char* EnglishScales[] = { "", "thousand", "million", "billion", "trillion", "quadrillion", "quintillion"}
```

千分位组名，下标即组号（组 n 的权是 10^(3n)）。

- 说明：需求只要求到 trillion（10^12），但 Int64 最大 9.2×10^18 需要第 6 组， 所以补上 quadrillion / quintillion；UInt64 上限 1.8×10^19 也刚好落在 quintillion 内，7 个名字够用。
#### `EnglishScaleCount`（字段）

```cpp
inline constexpr UInt32 EnglishScaleCount = 7
```

组名的个数（也是 UInt64 十进制下最多需要的组数）。

#### `DecimalPlaceValues`（字段）

```cpp
inline constexpr UInt32 DecimalPlaceValues[] = {1, 10, 100, 1000}
```

十的幂（0..3），用于从一节里取千 / 百 / 十 / 个位。

#### `ChineseDigits`（字段）

```cpp
inline constexpr const char* ChineseDigits[] = { "零", "一", "二", "三", "四", "五", "六", "七", "八", "九"}
```

中文口语数字（0..9）。

#### `ChineseFinancialDigits`（字段）

```cpp
inline constexpr const char* ChineseFinancialDigits[] = { "零", "壹", "贰", "叁", "肆", "伍", "陆", "柒", "捌", "玖"}
```

中文财务大写数字（0..9）。

#### `ChinesePlaces`（字段）

```cpp
inline constexpr const char* ChinesePlaces[] = {"", "十", "百", "千"}
```

节内位名，下标即位号（0 个位、1 十、2 百、3 千）。

#### `ChineseFinancialPlaces`（字段）

```cpp
inline constexpr const char* ChineseFinancialPlaces[] = {"", "拾", "佰", "仟"}
```

节内位名的财务大写形式。

#### `ChineseMyriad`（字段）

```cpp
inline constexpr const char* ChineseMyriad = "万"
```

万位单位；财务体与口语体同形（简体不写"萬"）。

#### `ChineseBillionSuffixes`（字段）

```cpp
inline constexpr const char* ChineseBillionSuffixes[] = {"", "亿", "亿亿"}
```

亿节后缀，下标即亿节号（节 n 的权是 10^(8n)）。 亿节号直接决定"亿"重复几次：10^8 → "亿"，10^16 → "亿亿"。 采用 8 位一节的理由见文件头"约定 2"。

#### `ChineseBillionSectionCount`（字段）

```cpp
inline constexpr UInt32 ChineseBillionSectionCount = 3
```

亿节个数：Int64 最大 9.2×10^18 只有 19 位，3 节足够。

#### `ChineseBillionSectionSpan`（字段）

```cpp
inline constexpr UInt32 ChineseBillionSectionSpan = 100000000
```

一个亿节覆盖的数值跨度（10^8）。

#### `ChineseMyriadSpan`（字段）

```cpp
inline constexpr UInt32 ChineseMyriadSpan = 10000
```

一个亿节里"万"以下的部分跨度（10^4）。

#### `ChineseBillionSectionMinimum`（字段）

```cpp
inline constexpr UInt32 ChineseBillionSectionMinimum = 10000000
```

一个亿节里千位以上才算"没缺高位"，低于此值要补"零"。

#### `MaxFractionDigits`（字段）

```cpp
inline constexpr UInt32 MaxFractionDigits = 6
```

小数最多支持的位数。

- 说明：double 只有约 15~17 位有效数字，6 位小数已经能覆盖货币、汇率、赔率 等常见场景；再多的位只是把二进制噪声读出来。
#### `MagnitudeOf`（方法）

```cpp
inline UInt64 MagnitudeOf(Int64 value) noexcept
```

取 Int64 的绝对值并以无符号返回。

- 参数 `value`：任意 Int64，包括 INT64_MIN。
- 返回：绝对值。
- 说明：不能直接写 `-value`：INT64_MIN 的相反数无法用 Int64 表示， 那是有符号溢出的未定义行为。先 +1 再取负，最后补回 1，全程不溢出。
#### `AppendEnglishBelowHundred`（方法）

```cpp
inline void AppendEnglishBelowHundred(String& text, UInt32 value)
```

追加 1..99 的英语基数词。

- 参数 `text`：输出串，直接追加在尾部。
- 参数 `value`：取值 1..99；调用方负责保证范围。
#### `AppendEnglishGroup`（方法）

```cpp
inline void AppendEnglishGroup(String& text, UInt32 value)
```

追加 1..999 的英语基数词（不含更高位的组名）。

- 参数 `text`：输出串。
- 参数 `value`：取值 1..999。
- 说明：整百不加 and（100 → "one hundred"），有零头才加（101 → "one hundred and one"）。这条规则对每一个三位组都成立，所以 12345 中间的 "three hundred and forty-five" 自带一个 and。
#### `BuildEnglishCardinal`（方法）

```cpp
inline String BuildEnglishCardinal(UInt64 magnitude)
```

把无符号数读成英语基数词（不含符号前缀）。

- 参数 `magnitude`：数值，0..UInt64 上限。
- 返回：如 "twelve thousand three hundred and forty-five"。
- 说明：组间 "and" 的规则见文件头"约定 1"：只有最靠后的非零组、 且该组小于 100、且前面还有更高组时，才补一个 "and"。
#### `ToOrdinalWord`（方法）

```cpp
inline String ToOrdinalWord(const String& word)
```

把单个基数词改写成序数词。

- 参数 `word`：一个基数词，如 "one"、"twenty"、"hundred"。
- 返回：对应的序数词。
#### `OrdinalizeLastWord`（方法）

```cpp
inline String OrdinalizeLastWord(const String& cardinal)
```

把一整串基数词的最后"一个词"改写成序数词。

- 参数 `cardinal`：完整的基数词串，如 "one hundred and twenty-one"。
- 返回：序数词串，如 "one hundred and twenty-first"。
- 说明：英语只把最后一个词变序数（one hundred and twenty-first），前面的 词保持基数形式。复合十位 "twenty-one" 是一个词但含连字符，真正的 词干在连字符之后，所以要再定位一次连字符。
#### `AppendChineseSection`（方法）

```cpp
inline void AppendChineseSection(String& text, UInt32 value, const char* const* digits, const char* const* places)
```

追加"万"以下一节（1..9999）的读法。

- 参数 `text`：输出串。
- 参数 `value`：取值 1..9999。
- 参数 `digits`：数字词表（口语或财务）。
- 参数 `places`：位名词表（口语或财务）。
- 说明：零的省略规则在这里落地：只有"前面已经读过数字"且"后面还有非零 数字"时才补一个"零"。于是 1001 → "一千零一"（不是"一千零零一"）， 1010 → "一千零一十"，1000 → "一千"（末尾零不读）。
#### `AppendChineseBillionSection`（方法）

```cpp
inline void AppendChineseBillionSection(String& text, UInt32 value, const char* const* digits, const char* const* places)
```

追加一个亿节（1..99999999）的读法，节内的"万"在这里展开。

- 参数 `text`：输出串。
- 参数 `value`：取值 1..99999999。
- 参数 `digits`：数字词表（口语或财务）。
- 参数 `places`：位名词表（口语或财务）。
- 说明：亿节内部先读万位以上，再读"万"，最后读万位以下。万位以下不足四位 时要补"零"（10001 → "一万零一"）；不足三位（如 10010 的 0010） 也只要一个"零"，由 AppendChineseSection 保证。
#### `BuildChinese`（方法）

```cpp
inline String BuildChinese(UInt64 magnitude, bool financial)
```

把无符号数读成中文（口语基数或财务大写）。

- 参数 `magnitude`：数值，0..UInt64 上限。
- 参数 `financial`：true 用财务大写字形，false 用口语字形。
- 返回：如 "一万二千三百四十五" / "壹万贰仟叁佰肆拾伍"。
- 说明：按 8 位一节（亿节）拆分，节内再按"万"读，因此 1,2345,6789,0123 读作 "一万二千三百四十五亿六千七百八十九万零一百二十三"——与日常口语一致； 若改成 4 位一节（万/亿/万亿/亿亿）会读成"一万亿二千三百四十五亿…"， 同一个数出现两个"亿"，反而不像中文。10^12 仍读"一万亿"（亿节内的 一万 + 亿），10^16 读"一亿亿"（亿节号 2 → "亿"重复两次），与文件头 "约定 2"一致。口语体最后把开头的"一十"缩成"十"，财务体不缩写。
#### `SpellFractionDigits`（方法）

```cpp
inline String SpellFractionDigits(UInt64 fractionValue, UInt32 digitCount)
```

逐位朗读小数部分，并抹掉尾随零。

- 参数 `fractionValue`：小数部分的定点整数表示（如 0.50 → 50）。
- 参数 `digitCount`：小数位数（含前导零，如 0.05 → 2）。
- 返回：如 "five"、"one four"；全零时返回空串。
- 说明：12.50 应读 "twelve point five" 而不是 "twelve point five zero"： 口语里不会把补位的零读出来。所以先补足位数，再从尾部删零。
#### `NumberSpelling`（类型）

```cpp
class NumberSpelling final {
```

数字的自然语言读法（英语 / 中文，基数 / 序数 / 财务大写）。

#### `NumberSpelling::ToEnglish`（方法）

```cpp
static String ToEnglish(Int64 value)
```

英语基数词（英式，含 "and"）。

- 参数 `value`：任意 64 位有符号整数。
- 返回：如 12345 → "twelve thousand three hundred and forty-five"。
- 说明：负数加 "minus " 前缀；组间 "and" 的规则见文件头"约定 1"。
#### `NumberSpelling::ToEnglishOrdinal`（方法）

```cpp
static String ToEnglishOrdinal(Int64 value)
```

英语序数词。

- 参数 `value`：任意 64 位有符号整数。
- 返回：如 21 → "twenty-first"、1000 → "one thousandth"。
- 说明：先取基数词，再把最后一个词改成序数形式：大数只有末词变化 （"one hundred and twenty-first"），前面的词保持基数。 负数读作 "minus …"，末词同样变序数（-5 → "minus fifth"）。
#### `NumberSpelling::ToChinese`（方法）

```cpp
static String ToChinese(Int64 value)
```

中文基数词（简体口语）。

- 参数 `value`：任意 64 位有符号整数。
- 返回：如 12345 → "一万二千三百四十五"。
- 说明：负数前缀"负"；末尾零不读、连续零只读一个；开头"一十"缩成"十"； 统一用"二"不生成"两百"（见文件头"约定 3"）。
#### `NumberSpelling::ToChineseFinancial`（方法）

```cpp
static String ToChineseFinancial(Int64 value)
```

中文财务大写（票据金额写法）。

- 参数 `value`：任意 64 位有符号整数。
- 返回：如 12345 → "壹万贰仟叁佰肆拾伍"。
- 说明：财务体与口语体只有字形不同，零的省略规则完全一致（10001 → "壹万零壹"）。但 10 必须写"壹拾"而不是"拾"：票据首位若是空的， "拾元"前面添一笔就能改成"贰拾元"，"壹拾元"没有这个空间——这正是 大写金额存在的目的，所以财务体不做"一十 → 十"的缩写。
#### `NumberSpelling::ToEnglishDecimal`（方法）

```cpp
static String ToEnglishDecimal(Float64 value, UInt32 fractionDigits = 2)
```

带小数的英语读法（整数部分按基数词，小数部分逐位朗读）。

- 参数 `value`：浮点数。
- 参数 `fractionDigits`：保留的小数位数，0..6，默认 2。
- 返回：如 12.5 → "twelve point five"、3.14 → "three point one four"。
- 说明：小数部分按位数四舍五入后逐位朗读，并去掉尾随零；因此 12.5 与 12.50 都读 "twelve point five"。超过 6 位的小数被截到 6 位， 因为 double 的有效数字本来就不足以支撑更长的读数。 非有限值无法用词读出，返回 "not a number" / "infinity" / "minus infinity"，而不是抛出异常——读数是展示层工具，调用方 不该为了一个 NaN 去写 try/catch。
## ASL/Globalization/PhoneNumber.h

#### `CountryRule`（类型）

```cpp
struct CountryRule final {
```

一条国家码规则：国家码字符串 + 国内号码长度的闭区间。

#### `CountryRule::Code`（字段）

```cpp
const char* Code
```

国家码数字串（不含 '+'），长度 1..3。

#### `CountryRule::MinLength`（字段）

```cpp
UInt32 MinLength
```

国内号码最小长度（含端点）。

#### `CountryRule::MaxLength`（字段）

```cpp
UInt32 MaxLength
```

国内号码最大长度（含端点）。

#### `CountryRules`（字段）

```cpp
inline constexpr CountryRule CountryRules[] = { { "1", 10, 10 }, /// US / CA（NANP） { "7", 10, 10 }, /// RU / KZ { "33", 9, 9 }, /// FR { "34", 9, 9 }, /// ES { "39", 9, 10 }, /// IT { "44", 9, 10 }, /// UK { "49", 6, 11 }, /// DE { "55", 10, 11 }, /// BR { "61", 9, 9 }, /// AU { "81", 9, 10 }, //...
```

已知国家码表。数据来自 ITU-T E.164 与各国编号规划； 「国内号码长度」一列即题设给定的区间，未列出的国家码按保守策略拒绝。

#### `CodeLength`（方法）

```cpp
inline SizeType CodeLength(const char* code) noexcept
```

求以 NUL 结尾的国家码字面量的长度（避免引入 cstring 依赖）。

- 参数 `code`：国家码字面量。
- 返回：字符数。
#### `FindRule`（方法）

```cpp
inline const CountryRule* FindRule(const StringView& countryCode) noexcept
```

精确查找国家码（用于 GetNationalNumberLengthRange）。

- 参数 `countryCode`：待查询的国家码。
- 返回：命中则指向表项，否则 nullptr。
- 说明：精确匹配而非前缀匹配：查询规则时必须给出完整国家码，避免 "1" 误命中 "234" 之类。
#### `MatchLongestPrefix`（方法）

```cpp
inline const CountryRule* MatchLongestPrefix(const String& digits, SizeType& matchedLength) noexcept
```

从纯数字串的开头做「最长国家码」前缀匹配（E.164 国家码为 1..3 位）。

- 参数 `digits`：已剥离分隔符的纯数字串。
- 参数 `matchedLength`：成功时写回匹配到的国家码位数。
- 返回：命中则指向表项，否则 nullptr。
- 说明：从 3 位向 1 位递减，命中即返回，因此保证取到最长匹配。 本表内不存在互为前缀的国家码，但实现仍按最长匹配书写，以便未来扩表时保持正确。
#### `PhoneNumber`（类型）

```cpp
class PhoneNumber final {
```

PhoneNumber 静态门面：无状态，全部公开 API 为 PascalCase 静态方法。

#### `PhoneNumber::Parsed`（类型）

```cpp
struct Parsed final {
```

解析结果：国家码、国内号码与规范 E.164 三段。

- 说明：三个字段都只保存数字 / '+'，不含任何分隔符；因此 E164 可直接再次交给 TryParse， 构成幂等往返（这是本模块保证的核心不变量之一）。
#### `PhoneNumber::Parsed::CountryCode`（字段）

```cpp
String CountryCode
```

国家码数字串（如 "1" / "44" / "86"），不含 '+'。

#### `PhoneNumber::Parsed::NationalNumber`（字段）

```cpp
String NationalNumber
```

国内号码，已去掉所有允许的分隔符，仅剩数字。

#### `PhoneNumber::Parsed::E164`（字段）

```cpp
String E164
```

规范形式："+" + CountryCode + NationalNumber。

#### `PhoneNumber::PhoneNumber`（方法）

```cpp
PhoneNumber()
```

构造 `PhoneNumber`：按参数初始化实例。

#### `PhoneNumber::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Parsed& result)
```

从「带 + 的国际格式」解析并校验：允许空格、'-'、'('、')'、'.' 作为分隔符。

- 参数 `text`：待解析文本，必须是国际格式（以 '+' 开头）。
- 参数 `result`：成功时写入三段字段；失败时保持原样，不产生半解析结果。
- 返回：符合 E.164 语法且国家码 / 长度均通过校验则 true。
- 说明：校验链（任一失败即返回 false，且不触碰 result）： 1. 首字符必须是 '+'；其后出现的任何 '+' 都视为非法（第二个 '+' 直接拒绝）。 2. 除数字与上述 5 种分隔符外的字符一律拒绝：字母、Tab、换行、NUL 等都不放行。 括号只当作可忽略的排版符号，不校验配对——E.123 中括号仅用于阅读分组， 不属于号码本体，强行校验配对只会让「只有左括号」这类无害排版被误判。 3. 数字总数 1..15（E.164 上限），且至少 1 位。 4. 数字串开头按「最长匹配」从已知国家码表中选出国家码；未命中即拒绝（保守策略）。 5. 国内号码长度必须落在该国家码的区间内，且 1..(15 - 国家码位数)。 注意：本函数不做国内格式解析，也不验证号码是否被分配。
#### `PhoneNumber::IsValidE164`（方法）

```cpp
static bool IsValidE164(StringView text)
```

纯 E.164 语法校验：必须以 '+' 开头，其后只含数字，数字数 1..15。

- 参数 `text`：待校验的纯 E.164 文本。
- 返回：符合纯 E.164 语法则 true。
- 说明：这是「语法层」校验，刻意比 TryParse 宽松：不查国家码表、不查号码长度区间， 因此 "+1" 合法（语法层长度 2），"+999" 也合法。 E.164 规定国际号码最多 15 位数字（不含 '+'），故数字数上限定为 15。 任何空格、制表符、换行或第二个 '+' 都使校验失败——E.164 本体不含分隔符， 带分隔符的书写形式属于 E.123 表示层，须先由 TryParse 剥离。
#### `PhoneNumber::ToE123`（方法）

```cpp
static String ToE123(const Parsed& number)
```

按 E.123 风格输出 "+CC national"，其中国家码与国内号码之间以一个空格分隔。

- 参数 `number`：由 TryParse 得到的解析结果。
- 返回：E.123 风格的带空格字符串；空字段按原样输出，仅保证不崩溃。
- 说明：分组规则（必须明确说明，故在此写清楚）： - 国家码后恒定插入 1 个空格，与国内号码分开； - 国家码为 "1"（NANP）时，国内号码按 3-3-4 分组（NPA-NXX-XXXX）， 这与 E.123 示例中 "+1 202 555 0123" 的通行写法一致； - 其它国家码按「自左向右每 3 位一组，最后一组容纳剩余 1..3 位」的通用规则分组。 Parsed 只保存数字、不保留用户原始排版，因此 ToE123 不承诺还原输入的分组方式， 只保证输出稳定、可读且符合 E.123 的表示形式；本函数不重新校验号码合法性， 调用方应传入由 TryParse 产生的 Parsed（或自行保证字段为纯数字）。
#### `PhoneNumber::GetNationalNumberLengthRange`（方法）

```cpp
static bool GetNationalNumberLengthRange(const StringView& countryCode, UInt32& minLength, UInt32& maxLength)
```

查询已知国家码对应的国内号码长度闭区间 [minLength, maxLength]。

- 参数 `countryCode`：国家码数字串（不含 '+'）。
- 参数 `minLength`：成功时写回最小国内号码长度。
- 参数 `maxLength`：成功时写回最大国内号码长度。
- 返回：国家码在已知表内则 true。
- 说明：只做精确匹配，且表外国家码一律返回 false——这是有意的保守策略： 与其返回一个猜测的区间，不如让调用方显式扩展表并承担数据正确性责任。 失败时不修改两个输出参数，避免调用方误用上一次查询的残留值。
#### `TryParse`（方法）

```cpp
inline bool PhoneNumber::TryParse(StringView text, Parsed& result)
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `result`：输入参数 `result`。
- 返回：操作结果。
#### `IsValidE164`（方法）

```cpp
inline bool PhoneNumber::IsValidE164(StringView text)
```

函数 `IsValidE164`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `ToE123`（方法）

```cpp
inline String PhoneNumber::ToE123(const Parsed& number)
```

函数 `ToE123`：按参数完成对应操作。

- 参数 `number`：输入参数 `number`。
- 返回：操作结果。
#### `GetNationalNumberLengthRange`（方法）

```cpp
inline bool PhoneNumber::GetNationalNumberLengthRange(const StringView& countryCode, UInt32& minLength, UInt32& maxLength)
```

函数 `GetNationalNumberLengthRange`：按参数完成对应操作。

- 参数 `countryCode`：输入参数 `countryCode`。
- 参数 `minLength`：输入参数 `minLength`。
- 参数 `maxLength`：输入参数 `maxLength`。
- 返回：操作结果。
## ASL/Globalization/PluralRules.h

#### `PluralCategory`（类型）

```cpp
enum class PluralCategory : UInt8 {
```

CLDR 复数类别。

#### `Zero`（枚举值）

```cpp
Zero = 0
```

零（阿拉伯语等）。

#### `One`（枚举值）

```cpp
One
```

单数。

#### `Two`（枚举值）

```cpp
Two
```

双数（阿拉伯语等）。

#### `Few`（枚举值）

```cpp
Few
```

少量（俄语 2~4、波兰语等）。

#### `Many`（枚举值）

```cpp
Many
```

大量（俄语 5~20、波兰语等）。

#### `Other`（枚举值）

```cpp
Other
```

其它（默认类别，所有语言都有）。

#### `PluralRules`（类型）

```cpp
class PluralRules final {
```

CLDR 复数规则查询。

#### `PluralRules::ForNumber`（方法）

```cpp
static PluralCategory ForNumber(const String& language, double value)
```

按语言与浮点数值选择复数类别。

- 参数 `language`：语言代码（大小写与地区后缀都不敏感）。
- 参数 `value`：数值。
- 返回：复数类别。
#### `PluralRules::ForCount`（方法）

```cpp
static PluralCategory ForCount(const String& language, Int64 count)
```

按语言与整数选择复数类别（推荐入口，语义最明确）。

- 参数 `language`：语言代码。
- 参数 `count`：整数。
- 返回：复数类别。
#### `PluralRules::Select`（方法）

```cpp
static PluralCategory Select(const String& language, Int64 integer, bool hasFraction)
```

按语言、整数部分与"是否有小数"选择类别。

- 参数 `language`：语言代码。
- 参数 `integer`：整数部分。
- 参数 `hasFraction`：是否存在可见小数位。
- 返回：复数类别。
#### `PluralRules::OrdinalForCount`（方法）

```cpp
static PluralCategory OrdinalForCount(const String& language, Int64 count)
```

按语言与整数选择**序数**类别（1st / 2nd / 3rd）。

- 参数 `language`：语言代码（大小写与地区后缀都不敏感）。
- 参数 `count`：整数。
- 返回：序数类别；无专门规则的语言返回 Other。
#### `PluralRules::HasOrdinalRules`（方法）

```cpp
static bool HasOrdinalRules(const String& language)
```

该语言是否有专门的序数规则。

- 参数 `language`：语言代码。
- 返回：有专门规则（en / sv / ca / fr / it）时 true。
#### `PluralRules::Name`（方法）

```cpp
static const char* Name(PluralCategory category) noexcept
```

类别名（与 CLDR 关键字一致，可直接用于属性键）。

- 参数 `category`：类别。
- 返回：形如 `one` 的字符串。
#### `PluralRules::IsSupported`（方法）

```cpp
static bool IsSupported(const String& language)
```

语言是否有专门的复数规则（否则退回英文规则）。

- 参数 `language`：语言代码。
- 返回：收录过则 true。
## ASL/Globalization/PosixTz.h

#### `PosixDayKind`（类型）

```cpp
enum class PosixDayKind : UInt8 {
```

DST 切换日的三种形式（POSIX §8.3）。

#### `JulianNoLeap`（枚举值）

```cpp
JulianNoLeap = 0
```

Jn：1-365，2 月 29 日从不计数（J60 永远是 3 月 1 日）。

#### `ZeroBasedDay`（枚举值）

```cpp
ZeroBasedDay = 1
```

n：0-365，闰年计 2 月 29 日。

#### `MonthWeekDay`（枚举值）

```cpp
MonthWeekDay = 2
```

Mm.w.d：m 月第 w 个星期 d（w=5 表最后一个）。

#### `PosixDayRule`（类型）

```cpp
struct PosixDayRule final {
```

一条切换日期规则 + 当日时刻（秒）。

#### `PosixDayRule::Kind`（字段）

```cpp
PosixDayKind Kind = PosixDayKind::MonthWeekDay
```

日期形式。

#### `PosixDayRule::Month`（字段）

```cpp
UInt32 Month = 3
```

M 形式的月（1-12）。

#### `PosixDayRule::Week`（字段）

```cpp
UInt32 Week = 2
```

M 形式的第几周（1-5，5 = 最后一个）。

#### `PosixDayRule::DayOfWeek`（字段）

```cpp
UInt32 DayOfWeek
```

M 形式的星期（0 = 周日）。

#### `PosixDayRule::DayOfYear`（字段）

```cpp
UInt32 DayOfYear
```

Jn / n 形式的年内天数。

#### `PosixDayRule::TimeSeconds`（字段）

```cpp
Int32 TimeSeconds = 7200
```

当地墙钟时刻（秒，0 起算；缺省 2 点 = 7200）。

#### `PosixTzResult`（类型）

```cpp
struct PosixTzResult final {
```

POSIX TZ 串的解析结果。

#### `PosixTzResult::Valid`（字段）

```cpp
bool Valid = false
```

解析成功。

#### `PosixTzResult::StandardName`（字段）

```cpp
String StandardName
```

标准时缩写（如 "EST"）。

#### `PosixTzResult::StandardOffset`（字段）

```cpp
Int32 StandardOffset
```

标准时 UTC 偏移秒（东正西负；EST5 → -18000）。

#### `PosixTzResult::HasDst`（字段）

```cpp
bool HasDst = false
```

是否有夏令时。

#### `PosixTzResult::DstName`（字段）

```cpp
String DstName
```

夏令时缩写（如 "EDT"）。

#### `PosixTzResult::DstOffset`（字段）

```cpp
Int32 DstOffset
```

夏令时 UTC 偏移秒（缺省 = 标准 + 3600）。

#### `PosixTzResult::Start`（字段）

```cpp
PosixDayRule Start
```

进入夏令时的规则。

#### `PosixTzResult::End`（字段）

```cpp
PosixDayRule End
```

退出夏令时的规则。

#### `PosixTzResult::Error`（字段）

```cpp
String Error
```

错误说明（Valid=false 时非空）。

#### `PosixTimeZone`（类型）

```cpp
class PosixTimeZone final {
```

POSIX TZ 串的解析与求值（静态门面）。

#### `PosixTimeZone::PosixTimeZone`（方法）

```cpp
PosixTimeZone()
```

禁用实例化。

#### `PosixTimeZone::TryParse`（方法）

```cpp
static bool TryParse(const StringView& text, PosixTzResult& result)
```

解析 POSIX TZ 串。

- 参数 `text`：TZ 串（不含两侧换行）。
- 参数 `result`：解析结果；失败时 Valid=false 且 Error 说明。
- 返回：解析成功返回 true。
- 说明：DST 出现但没有规则段时，按 POSIX 惯例采用美国规则 （M3.2.0/2 与 M11.1.0/2）。缩写仅接受字母；<...> 引用形式拒绝。
#### `PosixTimeZone::IsDstAt`（方法）

```cpp
static bool IsDstAt(const PosixTzResult& tz, Int64 unixSeconds)
```

某 Unix 时点是否处于夏令时。

- 参数 `tz`：已解析的 TZ。
- 参数 `unixSeconds`：Unix 时点。
- 返回：处于夏令时返回 true（无 DST 恒为 false）。
- 说明：对时点所在 UTC 年及其前后一年的切换区间各查一次，覆盖南半球 的区间环绕（startUtc > endUtc）。
#### `PosixTimeZone::OffsetAt`（方法）

```cpp
static Int32 OffsetAt(const PosixTzResult& tz, Int64 unixSeconds)
```

某 Unix 时点的 UTC 偏移秒（东正西负）。

- 参数 `tz`：已解析的 TZ。
- 参数 `unixSeconds`：Unix 时点。
- 返回：生效偏移秒。
#### `PosixTimeZone::TransitionsForYear`（方法）

```cpp
static void TransitionsForYear(const PosixTzResult& tz, Int64 year, Int64& startUtc, Int64& endUtc)
```

计算某年的两个切换时刻（Unix 秒）。

- 参数 `tz`：已解析的 TZ。
- 参数 `year`：民用年（规则在该年的当地墙上时间生效）。
- 参数 `startUtc`：输出：进入夏令时的 UTC 时点。
- 参数 `endUtc`：输出：退出夏令时的 UTC 时点。
- 返回：有 DST 规则返回 true。
- 说明：进入时刻的墙钟按**标准时**解释（startUtc = local - 标准偏移）， 退出时刻按**夏令时**解释（endUtc = local - 夏令时偏移）——POSIX 的规定，两个偏移不同向时会出现"先退出再进入"的怪年（南半球）。
## ASL/Globalization/Punycode.h

#### `Punycode`（类型）

```cpp
class Punycode final {
```

类型 `Punycode`：职责与用法见下列公开成员。

#### `Punycode::AcePrefix`（字段）

```cpp
static constexpr const char* AcePrefix = "xn--"
```

ACE 前缀（ASCII Compatible Encoding）。

#### `Punycode::Base`（字段）

```cpp
static constexpr UInt32 Base = 36
```

base 参数。

#### `Punycode::Tmin`（字段）

```cpp
static constexpr UInt32 Tmin = 1
```

tmin 参数。

#### `Punycode::Tmax`（字段）

```cpp
static constexpr UInt32 Tmax = 26
```

tmax 参数。

#### `Punycode::Skew`（字段）

```cpp
static constexpr UInt32 Skew = 38
```

skew 参数。

#### `Punycode::Damp`（字段）

```cpp
static constexpr UInt32 Damp = 700
```

damp 参数（首个 adapt 用）。

#### `Punycode::InitialBias`（字段）

```cpp
static constexpr UInt32 InitialBias = 72
```

初始 bias。

#### `Punycode::InitialN`（字段）

```cpp
static constexpr UInt32 InitialN = 0x80u
```

初始 n（第一个非 ASCII 码点）。

#### `Punycode::Punycode`（方法）

```cpp
Punycode()
```

构造 `Punycode`：按参数初始化实例。

#### `Punycode::Adapt`（方法）

```cpp
static UInt32 Adapt(UInt32 delta, SizeType pointCount, bool firstTime) noexcept
```

bias 适配函数（RFC 3492 6.1）。

- 参数 `delta`：累积 delta。
- 参数 `pointCount`：已输出码点数。
- 参数 `firstTime`：是否第一次（用 damp）。
- 返回：新的 bias。
#### `Punycode::DigitChar`（方法）

```cpp
static char DigitChar(UInt32 value) noexcept
```

把 0..35 编码为 punycode 字符（0..25 → a..z，26..35 → 0..9）。

- 参数 `value`：数字值。
- 返回：对应字符。
#### `Punycode::TryDigitValue`（方法）

```cpp
static bool TryDigitValue(char character, UInt32& value) noexcept
```

解码一个 punycode 字符（大小写不敏感）；非法返回 false。

- 参数 `character`：字符。
- 参数 `value`：输出数字值。
- 返回：是否合法。
#### `Punycode::TryEncode`（方法）

```cpp
static bool TryEncode(const StringView& utf8Text, String& output)
```

把 UTF-8 标签编码为 punycode ASCII（不带 xn-- 前缀）。

- 参数 `utf8Text`：UTF-8 编码的标签文本。
- 参数 `output`：输出 ASCII 文本；失败时不修改。
- 返回：输入含非法 UTF-8 时 false。
#### `Punycode::Encode`（方法）

```cpp
static String Encode(const StringView& utf8Text)
```

把 UTF-8 标签编码为 punycode；非法输入返回空串。

- 参数 `utf8Text`：UTF-8 编码的标签文本。
- 返回：ASCII punycode 文本（不含 xn-- 前缀）；失败时为空。
#### `Punycode::TryDecode`（方法）

```cpp
static bool TryDecode(const StringView& ascii, String& output)
```

把 punycode ASCII 标签解码为 UTF-8。

- 参数 `ascii`：punycode 文本（不含 xn-- 前缀）。
- 参数 `output`：输出 UTF-8 文本；失败时不修改。
- 返回：格式非法（非法字符 / 溢出 / 非法码点）时 false。
#### `Punycode::Decode`（方法）

```cpp
static String Decode(const StringView& ascii)
```

把 punycode ASCII 标签解码为 UTF-8；非法输入返回空串。

- 参数 `ascii`：punycode 文本（不含 xn-- 前缀）。
- 返回：UTF-8 文本；失败时为空。
## ASL/Globalization/RegionInfo.h

#### `RegionInfo`（类型）

```cpp
class RegionInfo {
```

类型 `RegionInfo`：职责与用法见下列公开成员。

#### `RegionInfo::RegionInfo`（方法）

```cpp
RegionInfo() noexcept : twoLetter(CurrentRegionName) , threeLetter("") , englishName("Invariant Country") , nativeName("Invariant Country") , currencySymbol("¤") , currencyCode("XXX") , metric(true)
```

不变文化对应的"世界"地区（对应 RegionInfo.CurrentRegion 的退化形式）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::Create`（方法）

```cpp
static RegionInfo Create(const String& twoLetterCode)
```

按两位 ISO 代码构造；未知代码抛 ArgumentException（与 .NET 一致）

- 参数 `twoLetterCode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::TryCreate`（方法）

```cpp
static bool TryCreate(const String& twoLetterCode, RegionInfo& result)
```

尝试完成 `TryCreate` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `twoLetterCode`：其类型与用途由方法签名决定。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `RegionInfo::Name`（方法）

```cpp
String Name() const
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::TwoLetterISORegionName`（方法）

```cpp
String TwoLetterISORegionName() const
```

提供 `TwoLetterISORegionName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::ThreeLetterISORegionName`（方法）

```cpp
String ThreeLetterISORegionName() const
```

提供 `ThreeLetterISORegionName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::EnglishName`（方法）

```cpp
String EnglishName() const
```

提供 `EnglishName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::NativeName`（方法）

```cpp
String NativeName() const
```

提供 `NativeName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::CurrencySymbol`（方法）

```cpp
String CurrencySymbol() const
```

提供 `CurrencySymbol` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::ISOCurrencySymbol`（方法）

```cpp
String ISOCurrencySymbol() const
```

提供 `ISOCurrencySymbol` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::IsMetric`（方法）

```cpp
bool IsMetric() const noexcept
```

是否使用公制

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::IsInvariantRegion`（方法）

```cpp
bool IsInvariantRegion() const noexcept
```

不变地区

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegionInfo::Equals`（方法）

```cpp
bool Equals(const RegionInfo& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RegionInfo::operator`（方法）

```cpp
bool operator==(const RegionInfo& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RegionInfo::operator`（方法）

```cpp
bool operator!=(const RegionInfo& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `RegionInfo::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
## ASL/Globalization/StringInfo.h

#### `StringInfo`（类型）

```cpp
class StringInfo {
```

类型 `StringInfo`：职责与用法见下列公开成员。

#### `StringInfo::StringInfo`（方法）

```cpp
StringInfo()
```

提供 `StringInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringInfo::StringInfo`（方法）

```cpp
explicit StringInfo(const String& text) : textValue(text)
```

提供 `StringInfo` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringInfo::SetText`（方法）

```cpp
void SetText(const String& text)
```

设置 `SetText` 对应的值；校验与副作用见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringInfo::Text`（方法）

```cpp
const String& Text() const noexcept
```

提供 `Text` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringInfo::LengthInTextElements`（方法）

```cpp
static Int32 LengthInTextElements(const String& text)
```

文本元素个数

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringInfo::LengthInTextElements`（方法）

```cpp
Int32 LengthInTextElements() const
```

返回 `LengthInTextElements` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `StringInfo::ParseCombiningCharacters`（方法）

```cpp
static Collections::List<SizeType> ParseCombiningCharacters(const String& text)
```

每个元素的起始下标（等价于 .NET 的 ParseCombiningCharacters）

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回计数、长度或容量；空对象返回 0。
#### `StringInfo::GetNextTextElement`（方法）

```cpp
static String GetNextTextElement(const String& text, SizeType index, SizeType& nextIndex)
```

取第 index 个文本元素

#### `StringInfo::GetNextTextElement`（方法）

```cpp
static String GetNextTextElement(const String& text, SizeType index)
```

获取 `GetNextTextElement` 对应的值；只读，不改变对象状态。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `StringInfo::SubstringByTextElements`（方法）

```cpp
static String SubstringByTextElements(const String& text, Int32 startingIndex, Int32 count)
```

按文本元素切片

#### `StringInfo::SubstringByTextElements`（方法）

```cpp
String SubstringByTextElements(Int32 startingIndex, Int32 count) const
```

提供 `SubstringByTextElements` 相关的功能；具体语义见实现。

- 参数 `startingIndex`：其类型与用途由方法签名决定。
- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdnMapping`（类型）

```cpp
class IdnMapping {
```

类型 `IdnMapping`：职责与用法见下列公开成员。

#### `IdnMapping::IdnMapping`（方法）

```cpp
IdnMapping()
```

提供 `IdnMapping` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdnMapping::AllowUnassigned`（方法）

```cpp
bool AllowUnassigned() const noexcept
```

提供 `AllowUnassigned` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdnMapping::SetAllowUnassigned`（方法）

```cpp
void SetAllowUnassigned(bool value) noexcept
```

设置 `SetAllowUnassigned` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdnMapping::GetAscii`（方法）

```cpp
static String GetAscii(const String& unicode)
```

Unicode 域名 → ASCII（IDN）形式

- 参数 `unicode`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdnMapping::GetUnicode`（方法）

```cpp
static String GetUnicode(const String& ascii)
```

ASCII（IDN）形式 → Unicode 域名

- 参数 `ascii`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IdnMapping::GetAsciiOf`（方法）

```cpp
String GetAsciiOf(const String& unicode) const
```

获取 `GetAsciiOf` 对应的值；只读，不改变对象状态。

- 参数 `unicode`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `IdnMapping::GetUnicodeOf`（方法）

```cpp
String GetUnicodeOf(const String& ascii) const
```

获取 `GetUnicodeOf` 对应的值；只读，不改变对象状态。

- 参数 `ascii`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Globalization/Tzif.h

#### `TzifVersion`（类型）

```cpp
enum class TzifVersion : UInt8 {
```

TZif 版本（头部第 5 字节）。

#### `V1`（枚举值）

```cpp
V1 = '1'
```

v1：只有 32 位时间块。

#### `V2`（枚举值）

```cpp
V2 = '2'
```

v2：新增 64 位时间块 + POSIX 尾串。

#### `V3`（枚举值）

```cpp
V3 = '3'
```

v3：允许 footer 引用 %z 等扩展。

#### `V4`（枚举值）

```cpp
V4 = '4'
```

v4：同 v3（tzcode 新版标记）。

#### `TzifTransition`（类型）

```cpp
struct TzifTransition final {
```

一条转换：从该 Unix 时点起切换到指定本地时间类型。

#### `TzifTransition::Occurrence`（字段）

```cpp
Int64 Occurrence
```

切换发生的 Unix 秒（v2+ 为 64 位；v1 会有符号扩展）。

#### `TzifTransition::TypeIndex`（字段）

```cpp
UInt32 TypeIndex
```

本地时间类型下标。

#### `TzifType`（类型）

```cpp
struct TzifType final {
```

一个本地时间类型（ttinfo）。

#### `TzifType::UtcOffset`（字段）

```cpp
Int32 UtcOffset
```

UTC 偏移秒数（东正西负；如中国 +28800）。

#### `TzifType::IsDst`（字段）

```cpp
bool IsDst = false
```

是否夏令时。

#### `TzifType::Designation`（字段）

```cpp
String Designation
```

指定缩写（已从指定名区解出，如 "CST"）。

#### `TzifType::IsStandard`（字段）

```cpp
bool IsStandard = false
```

standard/wall 指示位（isstdcnt 覆盖时才有意义）。

#### `TzifType::IsUt`（字段）

```cpp
bool IsUt = false
```

UT/local 指示位（isutcnt 覆盖时才有意义）。

#### `TzifLeapSecond`（类型）

```cpp
struct TzifLeapSecond final {
```

一条闰秒记录。

#### `TzifLeapSecond::Occurrence`（字段）

```cpp
Int64 Occurrence
```

发生时刻（Unix 秒）。

#### `TzifLeapSecond::Correction`（字段）

```cpp
Int32 Correction
```

该时刻之后的累计修正秒数（正负均可）。

#### `TzifResult`（类型）

```cpp
struct TzifResult final {
```

TZif 解析结果。

#### `TzifResult::Valid`（字段）

```cpp
bool Valid = false
```

解析成功。

#### `TzifResult::Version`（字段）

```cpp
TzifVersion Version = TzifVersion::V1
```

版本。

#### `TzifResult::Transitions`（字段）

```cpp
Collections::List<TzifTransition> Transitions
```

转换表（按发生时刻升序；来自 v2+ 的 64 位块）。

#### `TzifResult::Types`（字段）

```cpp
Collections::List<TzifType> Types
```

本地时间类型表。

#### `TzifResult::LeapSeconds`（字段）

```cpp
Collections::List<TzifLeapSecond> LeapSeconds
```

闰秒记录。

#### `TzifResult::FooterPosix`（字段）

```cpp
String FooterPosix
```

v2+ 的 POSIX TZ 尾串（不含两侧换行；v1 为空）。

#### `TzifResult::Error`（字段）

```cpp
String Error
```

错误说明（Valid=false 时非空）。

#### `TzifLayout`（类型）

```cpp
class TzifLayout final {
```

以只读视图方式解析 TZif 文件并做时点查询。

- 说明：全部多整数字段为**大端**。不分配整个文件的副本，数据来自调用方的 `Span`。解析失败以 Valid=false + Error 结束，绝不越界读。
#### `TzifLayout::TzifLayout`（方法）

```cpp
TzifLayout()
```

禁止实例化。

#### `TzifLayout::Read32`（方法）

```cpp
static UInt32 Read32(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 32 位大端；越界返回 0。

#### `TzifLayout::Read64`（方法）

```cpp
static UInt64 Read64(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读 64 位大端；越界返回 0。

#### `TzifLayout::Read32Signed`（方法）

```cpp
static Int32 Read32Signed(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读有符号 32 位大端。

#### `TzifLayout::Read64Signed`（方法）

```cpp
static Int64 Read64Signed(Collections::Span<const Byte> image, UInt64 offset)
```

在指定偏移读有符号 64 位大端。

#### `TzifLayout::Parse`（方法）

```cpp
static bool Parse(Collections::Span<const Byte> image, TzifResult& result)
```

解析 TZif 文件（v1/v2/v3/v4）。

- 参数 `image`：完整文件字节。
- 参数 `result`：解析结果；失败时 Valid=false 且 Error 说明。
- 返回：解析成功返回 true。
- 说明：v2+ 文件先携带一份 v1 兼容块（现代 tzdata 生成时通常为空），再 携带 64 位块；转换表取自 64 位块。RFC 8536 §3.2 的计数约束 （isutcnt/isstdcnt 为 0 或 typecnt；typecnt/charcnt 非零）全部校验。
#### `TzifLayout::OffsetAt`（方法）

```cpp
static Int32 OffsetAt(const TzifResult& result, Int64 unixSeconds)
```

查询某 Unix 时点的 UTC 偏移（秒）。

- 参数 `result`：已解析的 TZif。
- 参数 `unixSeconds`：Unix 时点。
- 返回：生效类型的偏移；无类型可用返回 0。
- 说明：转换表按发生时刻升序：取最后一个 ≤ 时点的转换所属类型； 早于首个转换时用"第一个非 DST 类型"（没有则用类型 0）—— RFC 8536 §3.1 的规则。
#### `TzifLayout::DesignationAt`（方法）

```cpp
static String DesignationAt(const TzifResult& result, Int64 unixSeconds)
```

查询某 Unix 时点的缩写。

- 参数 `result`：已解析的 TZif。
- 参数 `unixSeconds`：Unix 时点。
- 返回：生效类型的指定缩写；无类型可用返回空串。
#### `TzifLayout::TypeIndexAt`（方法）

```cpp
static UInt32 TypeIndexAt(const TzifResult& result, Int64 unixSeconds)
```

定位某 Unix 时点生效的类型下标。
