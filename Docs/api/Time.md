# ASL API 参考 · Time

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 21 |
| 类型 / 别名 | 52 |
| 方法 / 函数 | 537 |
| 字段 | 88 |
| 枚举值 | 18 |
| 符号总数 | 695 |
| 已文档化 | 695 |

## 头文件

- `ASL/Time/BusinessCalendar.h`
- `ASL/Time/CalendarArithmetic.h`
- `ASL/Time/CalendarMath.h`
- `ASL/Time/CalendarPerfKernels.h`
- `ASL/Time/CronExpression.h`
- `ASL/Time/CronScheduler.h`
- `ASL/Time/DateOnly.h`
- `ASL/Time/DateTime.h`
- `ASL/Time/DateTimeFormat.h`
- `ASL/Time/DateTimeOffset.h`
- `ASL/Time/DateTimeParse.h`
- `ASL/Time/DurationFormat.h`
- `ASL/Time/HolidayRules.h`
- `ASL/Time/Iso8601Duration.h`
- `ASL/Time/Time.h`
- `ASL/Time/TimeIntervalIndex.h`
- `ASL/Time/TimeOnly.h`
- `ASL/Time/TimeProvider.h`
- `ASL/Time/TimeSpan.h`
- `Extension/Time/CronSchedule.h`
- `Extension/Time/RecurrenceRule.h`

## ASL/Time/BusinessCalendar.h

#### `BusinessCalendar`（类型）

```cpp
class BusinessCalendar final {
```

工作日日历。

#### `BusinessCalendar::BusinessCalendar`（方法）

```cpp
BusinessCalendar()
```

构造默认日历（周六、周日休息）。

#### `BusinessCalendar::SetWeekend`（方法）

```cpp
void SetWeekend(std::initializer_list<DayOfWeek> days)
```

整组替换周末规则。

- 参数 `days`：休息日集合（至少 1 天、至多 6 天）。
#### `BusinessCalendar::AddHoliday`（方法）

```cpp
void AddHoliday(const DateOnly& date)
```

添加一次性节假日。

- 参数 `date`：日期。
#### `BusinessCalendar::AddAnnualHoliday`（方法）

```cpp
void AddAnnualHoliday(Int32 month, Int32 day)
```

添加每年重复的节假日（如 1 月 1 日）。

- 参数 `month`：月（1..12）。
- 参数 `day`：日（1..31）。
#### `BusinessCalendar::ClearHolidays`（方法）

```cpp
void ClearHolidays() noexcept
```

清空全部节假日。

#### `BusinessCalendar::IsWeekend`（方法）

```cpp
bool IsWeekend(const DateOnly& date) const noexcept
```

是否为周末。

- 参数 `date`：日期。
- 返回：周末时 true。
#### `BusinessCalendar::IsHoliday`（方法）

```cpp
bool IsHoliday(const DateOnly& date) const noexcept
```

是否为节假日（不含周末规则）。

- 参数 `date`：日期。
- 返回：节假日时 true。
#### `BusinessCalendar::IsBusinessDay`（方法）

```cpp
bool IsBusinessDay(const DateOnly& date) const noexcept
```

是否为工作日（非周末且非节假日）。

- 参数 `date`：日期。
- 返回：工作日时 true。
#### `BusinessCalendar::NextBusinessDay`（方法）

```cpp
DateOnly NextBusinessDay(const DateOnly& start, Int32 steps = 1) const
```

向后第 N 个工作日（不含起点）。

- 参数 `start`：起点。
- 参数 `steps`：步数（≥1）。
- 返回：目标日期。
#### `BusinessCalendar::PreviousBusinessDay`（方法）

```cpp
DateOnly PreviousBusinessDay(const DateOnly& start, Int32 steps = 1) const
```

向前第 N 个工作日（不含起点）。

- 参数 `start`：起点。
- 参数 `steps`：步数（≥1）。
- 返回：目标日期。
#### `BusinessCalendar::AddBusinessDays`（方法）

```cpp
DateOnly AddBusinessDays(const DateOnly& start, Int32 days) const
```

工作日加减：days > 0 向后数，days < 0 向前数，0 表示"把起点对齐到 最近的工作日（向后）"。起点本身不计入步数。

- 参数 `start`：起点。
- 参数 `days`：工作日天数。
- 返回：目标日期。
#### `BusinessCalendar::CountBusinessDays`（方法）

```cpp
Int32 CountBusinessDays(const DateOnly& first, const DateOnly& last) const
```

区间内工作日数量（含 first、不含 last）。

- 参数 `first`：起始日期。
- 参数 `last`：结束日期（不含）。
- 返回：工作日数量；last 早于 first 时返回负数。
#### `BusinessCalendar::NthBusinessDayOfMonth`（方法）

```cpp
DateOnly NthBusinessDayOfMonth(Int32 year, Int32 month, Int32 n) const
```

某月第 N 个工作日（N 从 1 起）。

- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 参数 `n`：序号（≥1）。
- 返回：日期。
#### `BusinessCalendar::BusinessDaysInMonth`（方法）

```cpp
Int32 BusinessDaysInMonth(Int32 year, Int32 month) const
```

某月工作日总数。

- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 返回：工作日数量。
#### `BusinessCalendar::BusinessDaysPerWeek`（方法）

```cpp
Int32 BusinessDaysPerWeek() const noexcept
```

当前周末规则下每周的工作日天数。

- 返回：1..6。
#### `BusinessCalendar::HolidayCount`（方法）

```cpp
SizeType HolidayCount() const noexcept
```

已登记的一次性节假日数量。

- 返回：数量。
#### `BusinessCalendar::AnnualHolidayCount`（方法）

```cpp
SizeType AnnualHolidayCount() const noexcept
```

已登记的年度节假日规则数量。

- 返回：数量。
#### `BusinessCalendar::Quantize4`（方法）

```cpp
static UInt8 Quantize4(UInt8 value) noexcept
```

将 8 位通道量化到 16 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `BusinessCalendar::Quantize5`（方法）

```cpp
static UInt8 Quantize5(UInt8 value) noexcept
```

将 8 位通道量化到 32 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `BusinessCalendar::ApproxSrgbLuma`（方法）

```cpp
static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
```

定点近似感知亮度（77R + 150G + 29B 右移 8 位）。

- 参数 `red`：红通道。
- 参数 `green`：绿通道。
- 参数 `blue`：蓝通道。
- 返回：近似亮度（0 到 255）。
#### `BusinessCalendar::BlendHalf`（方法）

```cpp
static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
```

无溢出取平均（适合 16 位通道或深度值）。

- 参数 `left`：左侧值。
- 参数 `right`：右侧值。
- 返回：平均值。
#### `BusinessCalendar::ApproxDecibel`（方法）

```cpp
static double ApproxDecibel(double ratio) noexcept
```

基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。

- 参数 `ratio`：正幅值比。
- 返回：近似分贝值；非正数返回 -300。
## ASL/Time/CalendarArithmetic.h

#### `CalendarArithmetic`（类型）

```cpp
class CalendarArithmetic final {
```

日历算术工具集。

#### `CalendarArithmetic::CalendarArithmetic`（方法）

```cpp
CalendarArithmetic()
```

构造 `CalendarArithmetic`：按参数初始化实例。

#### `CalendarArithmetic::IsLeapYear`（方法）

```cpp
static bool IsLeapYear(Int32 year) noexcept
```

是否闰年。

#### `CalendarArithmetic::DaysInMonth`（方法）

```cpp
static Int32 DaysInMonth(Int32 year, Int32 month) noexcept
```

某月天数。

#### `CalendarArithmetic::JulianDay`（方法）

```cpp
static Int64 JulianDay(Int32 year, Int32 month, Int32 day) noexcept
```

儒略日数（JDN，正午起算）。

- 参数 `year`：年。
- 参数 `month`：月。
- 参数 `day`：日。
- 返回：JDN。
#### `CalendarArithmetic::IsoWeekday`（方法）

```cpp
static Int32 IsoWeekday(Int32 year, Int32 month, Int32 day) noexcept
```

星期几（0=周一 ... 6=周日，ISO 口径）。

#### `CalendarArithmetic::IsoWeek`（方法）

```cpp
static void IsoWeek(Int32 year, Int32 month, Int32 day, Int32& isoYear, Int32& isoWeek, Int32& isoDay) noexcept
```

ISO 8601 周编号三元组。

- 参数 `year`：年。
- 参数 `month`：月。
- 参数 `day`：日。
- 参数 `isoYear`：输出 ISO 年。
- 参数 `isoWeek`：输出周号 1..53。
- 参数 `isoDay`：输出周内日 1..7。
#### `CalendarArithmetic::ParseTimeZoneOffset`（方法）

```cpp
static Int32 ParseTimeZoneOffset(StringView text) noexcept
```

解析时区偏移为分钟数。

- 参数 `text`：如 +08:00 / -0530 / Z。
- 返回：分钟偏移；非法返回 0（并置 ok=false 的调用方请自行校验格式）。
#### `CalendarArithmetic::ParseDuration`（方法）

```cpp
static Int64 ParseDuration(StringView text) noexcept
```

解析时长文本为秒。

- 参数 `text`：如 1h30m / 2d / 90s。
- 返回：秒数。
#### `CalendarArithmetic::AddWorkdays`（方法）

```cpp
static void AddWorkdays(Int32 year, Int32 month, Int32 day, Int32 workdays, Int32& outYear, Int32& outMonth, Int32& outDay) noexcept
```

加 N 个工作日（跳过周六日）。

- 参数 `year`：年。
- 参数 `month`：月。
- 参数 `day`：日。
- 参数 `workdays`：工作日数。
- 参数 `outYear`：输出年。
- 参数 `outMonth`：输出月。
- 参数 `outDay`：输出日。
#### `CalendarArithmetic::FromJulianDay`（方法）

```cpp
static void FromJulianDay(Int64 jdn, Int32& year, Int32& month, Int32& day) noexcept
```

由 JDN 反推日期。

- 参数 `jdn`：JDN。
- 参数 `year`：输出年。
- 参数 `month`：输出月。
- 参数 `day`：输出日。
#### `CalendarArithmetic::CronFieldMatches`（方法）

```cpp
static bool CronFieldMatches(StringView field, Int32 minimum, Int32 maximum, Int32 query) noexcept
```

Cron 单字段是否匹配。

- 参数 `field`：字段文本（* / */n / 具体值）。
- 参数 `minimum`：该字段最小值。
- 参数 `maximum`：该字段最大值。
- 参数 `query`：待查值。
- 返回：匹配返回 true。
#### `CalendarArithmetic::SwrBroadcastByte`（方法）

```cpp
static UInt64 SwrBroadcastByte(UInt8 value) noexcept
```

把单字节广播到 64 位字（SWAR 乘法，无循环）。

- 参数 `value`：源字节。
- 返回：8 个相同字节组成的 64 位字。
#### `CalendarArithmetic::SwrPopCount`（方法）

```cpp
static SizeType SwrPopCount(UInt64 value) noexcept
```

SWAR 并行位计数（无 popcnt 指令依赖，可移植）。

- 参数 `value`：输入 64 位字。
- 返回：置位个数（0 到 64）。
#### `CalendarArithmetic::SwrTrailingZeros`（方法）

```cpp
static SizeType SwrTrailingZeros(UInt64 value) noexcept
```

统计最低位连续零的个数；输入为 0 时返回 64。

- 参数 `value`：输入 64 位字。
- 返回：尾部零位个数。
#### `CalendarArithmetic::SwrSwapBytes`（方法）

```cpp
static UInt64 SwrSwapBytes(UInt64 value) noexcept
```

SWAR 三阶段字节序反转（无内置 bswap 依赖）。

- 参数 `value`：输入 64 位字。
- 返回：字节序反转后的字。
#### `CalendarArithmetic::SwrMaskLowBits`（方法）

```cpp
static UInt64 SwrMaskLowBits(UInt32 bits) noexcept
```

无分支生成低 bits 位全 1 掩码（bits 不小于 64 时返回全 1）。

- 参数 `bits`：掩码位数。
- 返回：低位连续置位掩码。
## ASL/Time/CalendarMath.h

#### `CivilFromDays`（方法）

```cpp
inline void CivilFromDays(Int64 days, Int64& year, UInt32& month, UInt32& day) noexcept
```

儒略日序号 → 年月日（Hinnant 算法）

- 参数 `days`：其类型与用途由方法签名决定。
- 参数 `year`：其类型与用途由方法签名决定。
- 参数 `month`：其类型与用途由方法签名决定。
- 参数 `day`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DaysFromCivil`（方法）

```cpp
inline Int64 DaysFromCivil(Int64 year, UInt32 month, UInt32 day) noexcept
```

年月日 → 儒略日序号（Hinnant 算法）

- 参数 `year`：其类型与用途由方法签名决定。
- 参数 `month`：其类型与用途由方法签名决定。
- 参数 `day`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsLeapYear`（方法）

```cpp
inline bool IsLeapYear(Int64 year) noexcept
```

是否为闰年

- 参数 `year`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DaysInMonth`（方法）

```cpp
inline UInt32 DaysInMonth(Int64 year, UInt32 month) noexcept
```

某年某月的天数

- 参数 `year`：其类型与用途由方法签名决定。
- 参数 `month`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Time/CalendarPerfKernels.h

#### `CalendarPerfKernels`（类型）

```cpp
class CalendarPerfKernels final {
```

日历数值解析与哈希内核。

#### `CalendarPerfKernels::CalendarPerfKernels`（方法）

```cpp
CalendarPerfKernels()
```

静态类，禁止实例化。

#### `CalendarPerfKernels::CalendarPerfKernelsParseUInt32`（方法）

```cpp
static bool CalendarPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `CalendarPerfKernels::CalendarPerfKernelsHash64`（方法）

```cpp
static UInt64 CalendarPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `CalendarPerfKernels::CalendarPerfKernelsEvaluatePoly`（方法）

```cpp
static double CalendarPerfKernelsEvaluatePoly(double x, const double* c) noexcept
```

7 次多项式求值（Estrin 树形分治，缩短关键路径，对比 Horner 链）。

- 参数 `x`：求值点。
- 参数 `c`：8 项系数数组（从常数项起）。
- 返回：多项式值。
## ASL/Time/CronExpression.h

#### `CronMaxSearchDays`（字段）

```cpp
inline constexpr Int32 CronMaxSearchDays = 1500
```

向前/向后搜索的最大天数（约 4 年，覆盖一次闰年周期）。

#### `CronToUpper`（方法）

```cpp
inline char CronToUpper(char value) noexcept
```

ASCII 字符转大写（名称匹配用，只处理 a-z）。

- 参数 `value`：输入字符。
- 返回：大写字符。
#### `CronIsSpace`（方法）

```cpp
inline bool CronIsSpace(char value) noexcept
```

是否为分段用的空白字符。

- 参数 `value`：输入字符。
- 返回：空白时为 true。
#### `CronFloorDivide`（方法）

```cpp
inline Int64 CronFloorDivide(Int64 value, Int64 divisor) noexcept
```

向下取整的整数除法。DateTime 的 ToUnixTimeSeconds 对负数向零截断， 而这里需要"秒边界"的严格语义，故单独实现（公元前/1970 前也正确）。

- 参数 `value`：被除数。
- 参数 `divisor`：除数（正数）。
- 返回：向下取整的商。
#### `CronParseNumber`（方法）

```cpp
inline bool CronParseNumber(StringView text, UInt32& value) noexcept
```

解析纯十进制数字（不接受符号、空串与溢出）。

- 参数 `text`：待解析文本。
- 参数 `value`：输出数值。
- 返回：成功时为 true。
#### `CronNameEquals`（方法）

```cpp
inline bool CronNameEquals(StringView text, const char* name) noexcept
```

名称是否等于给定三字母缩写（大小写不敏感）。

- 参数 `text`：输入 token。
- 参数 `name`：大写三字母名称。
- 返回：相等时为 true。
#### `CronParseValue`（方法）

```cpp
inline bool CronParseValue(StringView text, UInt32 minValue, UInt32 maxValue, const char* const* names, UInt32 nameCount, UInt32 nameBase, UInt32& value) noexcept
```

解析单个取值：数字或（可选）三字母名称。

- 参数 `text`：token。
- 参数 `minValue`：字段下界。
- 参数 `maxValue`：字段上界。
- 参数 `names`：名称表，可为空。
- 参数 `nameCount`：名称表长度。
- 参数 `nameBase`：名称对应的起始数值（月份为 1，星期为 0）。
- 参数 `value`：输出数值。
- 返回：成功时为 true。
#### `CronParseField`（方法）

```cpp
inline bool CronParseField(StringView field, UInt32 minValue, UInt32 maxValue, const char* const* names, UInt32 nameCount, UInt32 nameBase, bool normalizeSunday, bool allowQuestion, std::bitset<N>& values, bool& wildcard)
```

解析一个完整字段（可含逗号列表），把命中值写入位图。

- 参数 `field`：字段文本（已去掉首尾空白）。
- 参数 `minValue`：字段下界。
- 参数 `maxValue`：字段上界。
- 参数 `names`：名称表，可为空。
- 参数 `nameCount`：名称表长度。
- 参数 `nameBase`：名称对应的起始数值。
- 参数 `normalizeSunday`：是否把星期 7 归一化为 0。
- 参数 `allowQuestion`：是否接受 `?`（仅日/周字段）。
- 参数 `values`：输出位图。
- 参数 `wildcard`：字段整体是否为 `*`/`?`。
- 返回：成功时为 true。
#### `CronAppendField`（方法）

```cpp
inline void CronAppendField(StringBuilder& builder, const std::bitset<N>& values, UInt32 minValue, UInt32 maxValue)
```

把位图按"连续段压缩"写回文本（整段则写 `*`）。

- 参数 `builder`：输出构建器。
- 参数 `values`：字段位图。
- 参数 `minValue`：字段下界。
- 参数 `maxValue`：字段上界。
#### `CronExpression`（类型）

```cpp
class CronExpression final {
```

Cron 表达式（Vixie cron 语义），支持 5 段（分 时 日 月 周）与 6 段（秒 分 时 日 月 周）形式。

#### `CronExpression::CronExpression`（方法）

```cpp
CronExpression() noexcept
```

构造未解析的空表达式（TryGetNextAfter/TryGetPreviousBefore 返回 false）。

#### `CronExpression::TryParse`（方法）

```cpp
static bool TryParse(StringView text, CronExpression& result)
```

解析 5 段或 6 段 Cron 表达式。失败时不改动 。

- 参数 `text`：表达式文本，允许首尾空白。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `CronExpression::Parse`（方法）

```cpp
static CronExpression Parse(StringView text)
```

解析表达式；失败抛出 ArgumentException。

- 参数 `text`：表达式文本。
- 返回：解析结果。
#### `CronExpression::TryGetNextAfter`（方法）

```cpp
bool TryGetNextAfter(const DateTime& after, DateTime& next) const
```

从 之后（严格大于）找下一个满足表达式的时间点。

- 参数 `after`：起点（不包含）。
- 参数 `next`：输出时间点。
- 返回：找到时为 true；1500 天内无解返回 false。
#### `CronExpression::TryGetPreviousBefore`（方法）

```cpp
bool TryGetPreviousBefore(const DateTime& before, DateTime& previous) const
```

从 之前（严格小于）找上一个满足表达式的时间点。

- 参数 `before`：起点（不包含）。
- 参数 `previous`：输出时间点。
- 返回：找到时为 true；1500 天内无解返回 false。
#### `CronExpression::HasSecondsField`（方法）

```cpp
bool HasSecondsField() const noexcept
```

表达式是否带秒字段（6 段形式）。

- 返回：带秒字段时为 true。
#### `CronExpression::ToString`（方法）

```cpp
String ToString() const
```

规范化回显：整段写 `*`，其余按连续段压缩为 `a`、`a-b` 或 `a,b,c` （不还原 `*/n` 简写，但结果与原表达式等价且可再次解析）。

- 返回：规范化文本；未解析的对象返回空串。
#### `CronExpression::ApproxLog2`（方法）

```cpp
static double ApproxLog2(double x) noexcept
```

以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。

- 参数 `x`：正实数。
- 返回：log2(x)；x 非正返回 -1e300。
#### `CronExpression::ApproxExp2`（方法）

```cpp
static double ApproxExp2(double x) noexcept
```

2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。

- 参数 `x`：指数。
- 返回：2^x；溢出返回极大值，下溢返回 0。
#### `CronExpression::ApproxInvSqrt`（方法）

```cpp
static double ApproxInvSqrt(double x) noexcept
```

魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。

- 参数 `x`：正实数。
- 返回：1/sqrt(x)；x 非正返回 0。
#### `CronExpression::ApproxSqrt`（方法）

```cpp
static double ApproxSqrt(double x) noexcept
```

基于倒数平方根的平方根近似（相对误差约 2e-3）。

- 参数 `x`：非负数。
- 返回：sqrt(x)；x 非正返回 0。
#### `CronExpression::ApproxHypot`（方法）

```cpp
static double ApproxHypot(double a, double b) noexcept
```

无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。

- 参数 `a`：第一分量。
- 参数 `b`：第二分量。
- 返回：近似 sqrt(a*a + b*b)。
## ASL/Time/CronScheduler.h

#### `CronScheduler`（类型）

```cpp
class CronScheduler final {
```

复合调度器：多条 Cron 规则合并查询最近触发时刻。

#### `CronScheduler::FireHit`（类型）

```cpp
struct FireHit final {
```

命中记录（规则编号 + 触发时刻）。

#### `CronScheduler::FireHit::Index`（字段）

```cpp
SizeType Index
```

规则编号。

#### `CronScheduler::FireHit::Fire`（字段）

```cpp
DateTime Fire
```

触发时刻。

#### `CronScheduler::CronScheduler`（方法）

```cpp
CronScheduler()
```

构造空调度器。

#### `CronScheduler::CronScheduler`（方法）

```cpp
CronScheduler(const CronScheduler&)
```

构造 `CronScheduler`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const CronScheduler&`。
#### `CronScheduler::operator`（方法）

```cpp
CronScheduler& operator=(const CronScheduler&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const CronScheduler&`。
- 返回：操作结果。
#### `CronScheduler::CronScheduler`（方法）

```cpp
CronScheduler(CronScheduler&&)
```

构造 `CronScheduler`：按参数初始化实例。

- 参数 `arg1`：输入参数 `CronScheduler&&`。
#### `CronScheduler::operator`（方法）

```cpp
CronScheduler& operator=(CronScheduler&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `CronScheduler&&`。
- 返回：操作结果。
#### `CronScheduler::Add`（方法）

```cpp
SizeType Add(StringView cronText, StringView name = StringView())
```

添加规则；表达式非法直接抛异常。

- 参数 `cronText`：5 或 6 段 Cron 表达式。
- 参数 `name`：规则名（可为空）。
- 返回：规则编号（后续查询的标识）。
#### `CronScheduler::TryAdd`（方法）

```cpp
bool TryAdd(StringView cronText, SizeType& index, String* errorText = nullptr)
```

尝试添加规则（不抛异常版本）。

- 参数 `cronText`：Cron 表达式。
- 参数 `index`：输出规则编号。
- 参数 `errorText`：解析失败的诊断文本（可空）。
- 返回：成功时为 true。
#### `CronScheduler::Remove`（方法）

```cpp
bool Remove(SizeType index)
```

按编号移除规则；编号越界返回 false。

- 参数 `index`：Add/TryAdd 返回的编号。
- 返回：是否移除。移除后其余编号不变（交换式删除，尾部编号前移）。
- 说明：交换式删除：被删项与末项对调后弹出——保持其余编号稳定， 但删除后"末项编号"不再有效；需要稳定编号的场景不要 Remove。
#### `CronScheduler::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部规则。

#### `CronScheduler::Count`（方法）

```cpp
SizeType Count() const noexcept
```

规则条数。

#### `CronScheduler::NameAt`（方法）

```cpp
const String& NameAt(SizeType index) const noexcept
```

规则名。

- 参数 `index`：规则编号。
- 返回：规则名（越界返回空串）。
#### `CronScheduler::ExpressionAt`（方法）

```cpp
const CronExpression& ExpressionAt(SizeType index) const noexcept
```

规则表达式。

- 参数 `index`：规则编号。
- 返回：表达式（越界返回未解析的空表达式）。
#### `CronScheduler::TryNextFire`（方法）

```cpp
bool TryNextFire(const DateTime& after, DateTime& fire, SizeType& index) const
```

全部规则的下一次触发里最早的那个。

- 参数 `after`：起点（不含）。
- 参数 `fire`：输出触发时刻。
- 参数 `index`：输出触发规则的编号（同时刻多条取编号最小）。
- 返回：任一规则有解时为 true。
#### `CronScheduler::TryPreviousFire`（方法）

```cpp
bool TryPreviousFire(const DateTime& before, DateTime& fire, SizeType& index) const
```

全部规则的上一次触发里最晚的那个。

- 参数 `before`：终点（不含）。
- 参数 `fire`：输出触发时刻。
- 参数 `index`：输出触发规则的编号（同时刻多条取编号最小）。
- 返回：任一规则有解时为 true。
#### `CronScheduler::TryFireWithin`（方法）

```cpp
SizeType TryFireWithin(const DateTime& from, const DateTime& to, Collections::List<FireHit>& hits) const
```

列出 (from, to] 区间内每条规则的下一次触发。

- 参数 `from`：区间起点（不含）。
- 参数 `to`：区间终点（含）。
- 参数 `hits`：输出：按规则编号升序的 (编号, 触发时刻) 列表。
- 返回：命中条数。
- 说明：每条规则最多列一次（它的"下一次"），规则在区间内多次 触发不会展开——需要展开请用 TryNextFire 逐个推进或用 ExpandFires。
#### `CronScheduler::ExpandFires`（方法）

```cpp
SizeType ExpandFires(const DateTime& from, const DateTime& to, Collections::List<FireHit>& fires, SizeType maxPerEntry = 0) const
```

展开 (from, to] 区间内全部规则的**所有**触发时刻。

- 参数 `from`：区间起点（不含）。
- 参数 `to`：区间终点（含）。小于 from 时返回 0。
- 参数 `fires`：输出：按 (触发时刻, 规则编号) 升序的命中列表。
- 参数 `maxPerEntry`：单条规则最多展开的次数（0 = 无上限）。长区间 + 高频规则 （如 `* * * * *`）会产生海量命中，调用方应设上限自保。
- 返回：命中总数。
- 说明：与 `TryFireWithin` 的区别：本方法把每条规则在区间内 逐次推进展开（游标 = 上一次触发时刻），同一规则可命中多次； 两条规则同时刻触发会各自产出一条记录。展开上限只约束"单条规则 的次数"，不影响排序结果。
#### `CronScheduler::BlMin`（方法）

```cpp
static Int32 BlMin(Int32 left, Int32 right) noexcept
```

无分支最小值（算术选择，适合不可预测数据）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较小者。
#### `CronScheduler::BlMax`（方法）

```cpp
static Int32 BlMax(Int32 left, Int32 right) noexcept
```

无分支最大值（算术选择）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较大者。
#### `CronScheduler::BlClamp`（方法）

```cpp
static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
```

无分支区间钳位（lower 不大于 upper）。

- 参数 `value`：待钳位值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位结果。
#### `CronScheduler::BlAbs`（方法）

```cpp
static Int32 BlAbs(Int32 value) noexcept
```

无分支绝对值（INT32_MIN 按位返回其本身）。

- 参数 `value`：输入整数。
- 返回：绝对值。
#### `CronScheduler::BlSign`（方法）

```cpp
static Int32 BlSign(Int32 value) noexcept
```

无分支符号函数：负数 -1，零 0，正数 1。

- 参数 `value`：输入整数。
- 返回：符号值。
## ASL/Time/DateOnly.h

#### `DateTimeParseDetail`（类型）

```cpp
struct DateTimeParseDetail {
```

日期/时间解析共用的字符级助手：按索引裁剪空白、计算 C 字符串长度。

- 说明：放在这里而不是各自类里，是为了让 DateOnly 与 TimeOnly 走同一套空白口径， 也避免解析路径为了 Trim 构造临时 `String`。
#### `DateTimeParseDetail::IsSpace`（方法）

```cpp
static bool IsSpace(char value) noexcept
```

解析时视为空白的字符。

- 参数 `value`：待判断字符。
- 返回：是空白时为 true。
#### `DateTimeParseDetail::Length`（方法）

```cpp
static SizeType Length(const char* text) noexcept
```

计算 C 字符串长度。

- 参数 `text`：以 '\0' 结尾的文本。
- 返回：字符数。
#### `DateTimeParseDetail::Trim`（方法）

```cpp
static void Trim(const char* data, SizeType length, SizeType& begin, SizeType& count) noexcept
```

按索引裁剪首尾空白，返回裁剪后的区间。

- 参数 `data`：文本起始位置，至少 字节可读。
- 参数 `length`：待裁剪的字符数（不需要以 '\0' 结尾）。
- 参数 `begin`：输出：裁剪后区间在 中的起始下标。
- 参数 `count`：输出：裁剪后的字符数；全为空白时为 0。
- 说明：不做任何缓冲区拷贝，只回写两个下标，供解析器直接切片使用； 空白集合与 `IsSpace` 一致（不含垂直制表之外的其他 Unicode 空白）。
#### `DayNumberFromEpoch`（字段）

```cpp
static constexpr Int32 DayNumberFromEpoch = 719162
```

0001-01-01 的日序号

- 说明：数值 719162 即 1970-01-01 相对 0001-01-01 的天数，是本实现中 `dayNumber` 的零点：默认构造、`FromDateTime` 与 与 .NET 互转时都以它为基准，改动会破坏跨实现兼容。
#### `DateOnly`（方法）

```cpp
constexpr explicit DateOnly(Int32 number) noexcept : dayNumber(number)
```

由已算好的日序号直接构造，跳过年月日校验（内部快速路径）。

- 参数 `number`：自 0001-01-01 起的天数，合法区间为 0 ~ `3652058`；越界不会报错，但换算出的年月日无意义。
#### `DateOnly`（方法）

```cpp
constexpr DateOnly() noexcept : dayNumber(DayNumberFromEpoch) // 1970-01-01
```

默认构造为 1970-01-01（Unix 纪元）。

- 说明：与 .NET 的 `default(DateOnly)`（0001-01-01）**不同**：这里选 1970-01-01 是为了让零值在日志与 JSON 中更易识别。需要 .NET 语义请显式写 `MinValue()`。
#### `DateOnly`（方法）

```cpp
DateOnly(Int32 year, Int32 month, Int32 day) : dayNumber(static_cast<Int32>(Implementation::DaysFromCivil(year, static_cast<UInt32>(month), static_cast<UInt32>(day)) + DayNumberFromEpoch))
```

由公历年月日构造（对应 .NET 的 DateOnly(int, int, int)）。

- 参数 `year`：公历年，1 ~ 9999；超出范围不会单独报错，而是随日序号一起越界。
- 参数 `month`：公历月，1 ~ 12。
- 参数 `day`：当月第几天，1 ~ 该月实际天数（闰年 2 月为 29）。
- 说明：任一分量非法时抛 `ArgumentOutOfRangeException`，参数名固定为 `"day"` （即使错在月份），排查时以异常消息为准。
#### `FromDayNumber`（方法）

```cpp
static constexpr DateOnly FromDayNumber(Int32 number) noexcept
```

用日序号构造日期（对应 .NET 的 DateOnly.FromDayNumber）。

- 参数 `number`：自 0001-01-01 起的天数，正常区间 0 ~ `3652058`。
- 返回：对应的日期；越界值被原样接受而不抛异常。
- 说明：便于从 .NET 序列化的 DayNumber、或自算的天数差还原日期； 由于不校验，越界后 `Year()` / `Month()` 的结果没有意义， 处理外部输入时应先用 `0 <= number && number <= 3652058` 过滤。
#### `FromDateTime`（方法）

```cpp
static DateOnly FromDateTime(const DateTime& value) noexcept
```

取 `DateTime` 的日期部分，丢弃时刻。

- 参数 `value`：来源时间；其 `Kind`（Local/Utc/Unspecified）被忽略，不做时区换算。
- 返回：与 同日期的 DateOnly。
- 说明：纯截断而非四舍五入：23:59:59 仍属于当天；负数 tick 不存在，故无需处理借位。
#### `MinValue`（方法）

```cpp
static DateOnly MinValue() noexcept
```

可表示的最小日期 0001-01-01。

- 返回：日序号为 0 的日期。
#### `MaxValue`（方法）

```cpp
static DateOnly MaxValue() noexcept
```

可表示的最大日期 9999-12-31。

- 返回：日序号为 3652058 的日期。
#### `Today`（方法）

```cpp
static DateOnly Today() noexcept
```

取本机当前日期（对应 .NET 的 DateOnly.Today）。

- 返回：本地时区下的"今天"；与 `UtcNow` 的日期可能相差一天。
- 说明：依赖系统时钟与本地时区设置，不适合做跨时区一致性的判定；需要 UTC 日期请用 `FromDateTime(DateTime::UtcNow())`。
#### `DayNumber`（方法）

```cpp
constexpr Int32 DayNumber() const noexcept
```

取日序号（与 .NET 的 DayNumber 同义，可互操作）。

- 返回：自 0001-01-01 起的天数，正常范围 0 ~ 3652058；默认构造为 719162。
#### `Year`（方法）

```cpp
Int64 Year() const noexcept
```

取公历年。

- 返回：1 ~ 9999 的年份；日序号越界时结果无意义。
- 说明：由 civil 算法即时反算，无查表也无缓存；单次调用为常数时间但比直接读字段贵。
#### `Month`（方法）

```cpp
UInt32 Month() const noexcept
```

取公历月。

- 返回：1 ~ 12；日序号越界时结果无意义。
#### `Day`（方法）

```cpp
UInt32 Day() const noexcept
```

取当月第几天。

- 返回：1 ~ 31（随月份与闰年变化）；日序号越界时结果无意义。
#### `Weekday`（方法）

```cpp
DayOfWeek Weekday() const noexcept
```

与 .NET 一致：0001-01-01 是 Monday

- 返回：星期几；由 `(dayNumber + 1) % 7` 得到，与 .NET 的 `DayOfWeek` 编号一致（Sunday = 0）。
#### `DayOfYear`（方法）

```cpp
Int32 DayOfYear() const noexcept
```

取一年中的第几天。

- 返回：1 ~ 365（闰年 366）；1 月 1 日返回 1。
- 说明：为 1 基而非 0 基，与 .NET 的 DayOfYear 一致；内部会先反算年份再求年初日序号。
#### `IsLeapYear`（方法）

```cpp
bool IsLeapYear() const noexcept
```

判断本年是否为闰年。

- 返回：该日期所在年份是闰年（2 月 29 天）时为 true。
#### `AddDays`（方法）

```cpp
DateOnly AddDays(Int32 value) const noexcept
```

按天平移（对应 .NET 的 AddDays）。

- 参数 `value`：偏移天数，可为负；整数天，不含时分秒。
- 返回：平移后的日期。
- 说明：只做整数加法，**不检查溢出也不检查 1 ~ 9999 边界**，越界结果需要调用方自行约束； 与 .NET 不同（.NET 越界抛 `ArgumentOutOfRangeException`）。
#### `AddMonths`（方法）

```cpp
DateOnly AddMonths(Int32 value) const noexcept
```

按月平移，月末日自动收敛（对应 .NET 的 AddMonths）。

- 参数 `value`：偏移月数，可为负；0 返回同一天。
- 返回：平移后的日期；若原日期在该月不存在（如 1-31 加 1 个月），取该月最后一天。
- 说明：先换算成"总月序"再拆回年月，因此跨年、负向平移都正确；边界钳制只作用于"日"， 不校验结果年份是否仍在 1 ~ 9999 内。
#### `AddYears`（方法）

```cpp
DateOnly AddYears(Int32 value) const noexcept
```

按年平移（等价于 `AddMonths(value * 12)`）。

- 参数 `value`：偏移年数，可为负；闰日 2-29 落到平年会收敛为 2-28。
- 返回：平移后的日期。
- 说明：绝对值过大时 `value * 12` 可能溢出 Int32，需调用方保证范围合理。
#### `DaysSince`（方法）

```cpp
constexpr Int32 DaysSince(const DateOnly& other) const noexcept
```

与另一日期相差的天数（this - other）

- 参数 `other`：被减日期。
- 返回：正数表示 `this` 更晚，负数表示更早，0 表示同一天。
- 说明：只做日序号相减，不受时区或夏令时影响；结果范围可覆盖整个 Int32。
#### `ToDateTime`（方法）

```cpp
DateTime ToDateTime(TimeOnly time) const noexcept
```

与本日的某个时刻组合成 `DateTime`。

- 参数 `time`：当天的时刻（不含日期）。
- 返回：`Kind` 为 `Unspecified` 的 DateTime。
- 说明：不做时区换算；与 .NET 的 `DateOnly.ToDateTime(TimeOnly)` 一致。
#### `ToDateTime`（方法）

```cpp
DateTime ToDateTime(TimeOnly time, DateTimeKind kind) const noexcept
```

与本日的某个时刻组合成 `DateTime`，并显式指定 `Kind`。

- 参数 `time`：当天的时刻（不含日期）。
- 参数 `kind`：写入结果的 `DateTimeKind`，只做标注，不做偏移换算。
- 返回：日期取自本对象、时刻取自 的 DateTime。
- 说明：传入 `Local`/`Utc` 不会改变 tick 数值，仅影响后续格式化与比较语义。
#### `CompareTo`（方法）

```cpp
constexpr Int32 CompareTo(const DateOnly& other) const noexcept
```

按时间先后比较两个日期。

- 参数 `other`：对比对象。
- 返回：本对象更早为 -1，更晚为 1，同日为 0。
- 说明：直接比较日序号，等价于比较年月日；可用于排序与 `std::set` 类容器。
#### `Equals`（方法）

```cpp
constexpr bool Equals(const DateOnly& other) const noexcept
```

判断是否为同一日期。

- 参数 `other`：对比对象。
- 返回：日序号相同时为 true。
#### `GetHashCode`（方法）

```cpp
constexpr SizeType GetHashCode() const noexcept
```

取哈希值，供哈希容器使用。

- 返回：日序号按 32 位无符号重解释后的值；负数日序号会回绕成很大的数。
- 说明：与 `Equals` 自洽：同日期必同哈希；不承诺与 .NET 的 GetHashCode 相同。
#### `operator`（方法）

```cpp
constexpr bool operator==(const DateOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
constexpr bool operator!=(const DateOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
constexpr bool operator<(const DateOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
constexpr bool operator>(const DateOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
constexpr bool operator<=(const DateOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
constexpr bool operator>=(const DateOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `ToString`（方法）

```cpp
String ToString() const
```

输出固定 `yyyy-MM-dd` 形式（对应 .NET 的默认 "d" 短日期）。

- 返回：如 `2024-03-07`；年份固定补足 4 位，月日固定 2 位。
- 说明：与文化无关（等价 InvariantCulture），适合做键、日志与文件名；需要其他排布请用带格式串的重载。
#### `ToString`（方法）

```cpp
String ToString(StringView format) const
```

按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。

- 参数 `format`：格式串，例如 "d" / "D" / "O" / "yyyy-MM-dd"。
- 返回：格式化后的字符串。
- 说明：格式串非法或含时间/偏移说明符时抛 `FormatException`；实现先写入栈上缓冲，无堆分配。
#### `TryFormat`（方法）

```cpp
bool TryFormat(Collections::Span<char> destination, SizeType& written, StringView format) const noexcept
```

把格式化结果写入调用方缓冲区；空间不足或格式非法时返回 false。

- 参数 `destination`：目标字符视图。
- 参数 `written`：输出：实际写入字符数。
- 参数 `format`：格式串。
- 返回：成功时为 true。
- 说明：失败时 被置 0， 内容不保证可用； `noexcept`，因此可直接用在不可抛异常的格式化路径上。
#### `TryParseExact`（方法）

```cpp
static bool TryParseExact(StringView text, StringView format, DateOnly& out) noexcept
```

按格式串精确解析（对应 .NET 的 `DateOnly.TryParseExact`）。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串，标准单字符或自定义模式。
- 参数 `out`：输出：解析结果（失败时不修改）。
- 返回：成功时为 true。
- 说明：年月日必须全部出现（本库不读系统时钟，不做"缺项补今天"）。 出现任何时间或偏移说明符都判失败——与 `ToString(format)` 的接受集对称。
#### `ParseExact`（方法）

```cpp
static DateOnly ParseExact(StringView text, StringView format)
```

按格式串精确解析，失败抛 `Runtime::FormatException`。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串。
- 返回：解析结果。
- 说明：属于"输入不可信就用 Try 版本"的包装：任何不符合格式或日期非法都会抛异常。
#### `Parse`（方法）

```cpp
static DateOnly Parse(const String& text)
```

解析 `"YYYY-MM-DD"`（`String` 版），失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析结果。
#### `Parse`（方法）

```cpp
static DateOnly Parse(const char* text)
```

解析 "YYYY-MM-DD"（C 字符串版，不构造 `String`）。

- 参数 `text`：以 '\0' 结尾的日期文本。
- 返回：解析结果。
- 说明：为 nullptr 时抛 `FormatException`（而非崩溃）。
#### `Parse`（方法）

```cpp
static DateOnly Parse(StringView text)
```

解析 "YYYY-MM-DD"（视图版，零拷贝）。

- 参数 `text`：日期视图。
- 返回：解析结果。
#### `Parse`（方法）

```cpp
static DateOnly Parse(const char* data, SizeType length)
```

解析 "YYYY-MM-DD"（指针 + 长度版，零拷贝；失败抛 FormatException）。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 返回：解析结果。
#### `TryParse`（方法）

```cpp
static bool TryParse(const String& text, DateOnly& result)
```

解析 `"YYYY-MM-DD"`（`String` 版），失败不抛异常。

- 参数 `text`：待解析文本。
- 参数 `result`：输出：解析结果；失败时保持不变。
- 返回：成功时为 true。
#### `TryParse`（方法）

```cpp
static bool TryParse(const char* text, DateOnly& result)
```

解析 "YYYY-MM-DD"（C 字符串版）。

- 参数 `text`：以 '\0' 结尾的日期文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
- 说明：为 nullptr 时返回 false，不抛异常。
#### `TryParse`（方法）

```cpp
static bool TryParse(StringView text, DateOnly& result)
```

解析 "YYYY-MM-DD"（视图版，零拷贝）。

- 参数 `text`：日期视图。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `TryParse`（方法）

```cpp
static bool TryParse(const char* data, SizeType length, DateOnly& result)
```

指针 + 长度核心：按索引裁剪空白，不再 Trim 出临时串。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
- 说明：接受的最短长度为 8，但真正读到的位置是 0~3（年）、5~6（月）、8~9（日）， 因此长度为 8 或 9 的输入必然失败。`text[4]` 与 `text[7]` 的 分隔符**不做校验**（任意字符均可），末尾多余字符也会被忽略； 严格校验请改用 `TryParseExact(StringView, StringView, DateOnly&)`。
#### `IsParseSpace`（方法）

```cpp
static bool IsParseSpace(char value) noexcept
```

解析时视为空白的字符。

- 参数 `value`：待判断字符。
- 返回：是空白时为 true。
- 说明：转发到 `DateTimeParseDetail::IsSpace`，保证与 TimeOnly 的裁剪口径一致。
#### `StdLength`（方法）

```cpp
static SizeType StdLength(const char* text) noexcept
```

计算 C 字符串长度（避免依赖 <cstring> 的可见性）。

- 参数 `text`：以 '\0' 结尾的文本。
- 返回：字符数。
#### `ParseFixed`（方法）

```cpp
static Int32 ParseFixed(const char* text, SizeType textLength, SizeType offset, SizeType count)
```

读取固定宽度的十进制数字段。

- 参数 `text`：文本起始位置。
- 参数 `textLength`：文本总长度，用于越界检查。
- 参数 `offset`：字段起始下标。
- 参数 `count`：字段宽度（位数）。
- 返回：解析出的非负整数；越界、出现非数字字符、或 4 位年份以 '-' 开头时返回 -1。
#### `TimeOnly`（类型）

```cpp
class TimeOnly {
```

类型 `TimeOnly`：职责与用法见下列公开成员。

#### `TimeOnly::TicksPerHour`（字段）

```cpp
static constexpr Int64 TicksPerHour = TimeSpan::TicksPerHour
```

一小时的 tick 数（3600 亿），与 `TimeSpan` 共用同一常量。

#### `TimeOnly::TicksPerMinute`（字段）

```cpp
static constexpr Int64 TicksPerMinute = TimeSpan::TicksPerMinute
```

一分钟的 tick 数（60 亿）。

#### `TimeOnly::TicksPerSecond`（字段）

```cpp
static constexpr Int64 TicksPerSecond = TimeSpan::TicksPerSecond
```

一秒的 tick 数（1000 万），即 1 tick = 100 ns。

#### `TimeOnly::TicksPerMillisecond`（字段）

```cpp
static constexpr Int64 TicksPerMillisecond = TimeSpan::TicksPerMillisecond
```

一毫秒的 tick 数（1 万）。

#### `TimeOnly::TimeOnly`（方法）

```cpp
constexpr TimeOnly() noexcept : ticks(0)
```

默认构造为 00:00:00.000（午夜），与 .NET 的 `default(TimeOnly)` 一致。

#### `TimeOnly::TimeOnly`（方法）

```cpp
TimeOnly(Int32 hour, Int32 minute) : ticks(Validate(hour, minute, 0) * TicksPerHour + static_cast<Int64>(minute) * TicksPerMinute)
```

由时、分构造（对应 .NET 的 TimeOnly(int, int)），秒与毫秒为 0。

- 参数 `hour`：小时，0 ~ 23。
- 参数 `minute`：分钟，0 ~ 59。
- 说明：任一分量越界抛 `ArgumentOutOfRangeException`，参数名指向越界的那一个。
#### `TimeOnly::TimeOnly`（方法）

```cpp
TimeOnly(Int32 hour, Int32 minute, Int32 second) : TimeOnly(hour, minute, second, 0)
```

由时、分、秒构造，毫秒为 0。

- 参数 `hour`：小时，0 ~ 23。
- 参数 `minute`：分钟，0 ~ 59。
- 参数 `second`：秒，0 ~ 59（不支持闰秒 60）。
#### `TimeOnly::TimeOnly`（方法）

```cpp
TimeOnly(Int32 hour, Int32 minute, Int32 second, Int32 millisecond) : ticks(Validate(hour, minute, second) * TicksPerHour + static_cast<Int64>(minute) * TicksPerMinute + static_cast<Int64>(second) * TicksPerSecond + static_cast<Int64>(millisecond) * TicksPerMillisecond)
```

由时、分、秒、毫秒构造（最完整的显式构造）。

- 参数 `hour`：小时，0 ~ 23。
- 参数 `minute`：分钟，0 ~ 59。
- 参数 `second`：秒，0 ~ 59（不支持闰秒 60）。
- 参数 `millisecond`：毫秒，0 ~ 999；更细的精度请用 `FromTicks`。
- 说明：任一分量越界抛 `ArgumentOutOfRangeException`；构造后 ticks 必然小于一天的 tick 数。
#### `TimeOnly::FromTicks`（方法）

```cpp
static constexpr TimeOnly FromTicks(Int64 tickCount) noexcept
```

用自午夜起的 tick 数构造时刻。

- 参数 `tickCount`：tick 数（1 tick = 100 ns），正常区间 0 ~ `TicksPerDay - 1`。
- 返回：对应的时刻；越界值被原样接受而不抛异常。
- 说明：与 .NET 的 `TimeOnly.FromTimeSpan` 不同，这里不做校验，用于序列化还原等已知合法的场合； 处理外部输入请改用会校验的 `FromTimeSpan`。
#### `TimeOnly::FromTimeSpan`（方法）

```cpp
static TimeOnly FromTimeSpan(const TimeSpan& value)
```

用 `TimeSpan` 构造时刻（对应 .NET 的 TimeOnly.FromTimeSpan）。

- 参数 `value`：时长；必须落在 [0, 1 天) 内，表示自午夜起的偏移。
- 返回：对应的时刻。
- 说明：负数或 ≥ 1 天时抛 `ArgumentOutOfRangeException`（参数名 `"value"`），不做取模归一。
#### `TimeOnly::FromDateTime`（方法）

```cpp
static TimeOnly FromDateTime(const DateTime& value) noexcept
```

取 `DateTime` 的时刻部分，丢弃日期。

- 参数 `value`：来源时间；其 `Kind` 被忽略，不做时区换算。
- 返回：同一天内的时刻；毫秒以下的精度完整保留。
#### `TimeOnly::MinValue`（方法）

```cpp
static constexpr TimeOnly MinValue() noexcept
```

最小可表示时刻 00:00:00.0000000。

- 返回：tick 数为 0 的时刻。
#### `TimeOnly::MaxValue`（方法）

```cpp
static constexpr TimeOnly MaxValue() noexcept
```

最大可表示时刻 23:59:59.9999999。

- 返回：tick 数为 `TicksPerDay - 1` 的时刻（比次日零点少 1 tick）。
#### `TimeOnly::Ticks`（方法）

```cpp
constexpr Int64 Ticks() const noexcept
```

取自午夜起的 tick 数。

- 返回：0 ~ `TicksPerDay - 1`（1 tick = 100 ns）；可用于序列化或与其他时间类型互转。
#### `TimeOnly::Hour`（方法）

```cpp
constexpr Int32 Hour() const noexcept
```

取小时。

- 返回：0 ~ 23。
#### `TimeOnly::Minute`（方法）

```cpp
constexpr Int32 Minute() const noexcept
```

取分钟。

- 返回：0 ~ 59（小时内偏移）。
#### `TimeOnly::Second`（方法）

```cpp
constexpr Int32 Second() const noexcept
```

取秒。

- 返回：0 ~ 59（分钟内偏移），不含闰秒。
#### `TimeOnly::Millisecond`（方法）

```cpp
constexpr Int32 Millisecond() const noexcept
```

取毫秒。

- 返回：0 ~ 999；更细的部分（亚毫秒）被截断，需用 `Ticks` 获取。
#### `TimeOnly::ToTimeSpan`（方法）

```cpp
constexpr TimeSpan ToTimeSpan() const noexcept
```

转成表示"自午夜起时长"的 `TimeSpan`。

- 返回：tick 数与原时刻相同的 TimeSpan，取值恒为非负且小于 1 天。
#### `TimeOnly::Add`（方法）

```cpp
TimeOnly Add(const TimeSpan& value) const noexcept
```

加上或减去一段时长，结果在一天内回绕（对应 .NET 的 TimeOnly.Add）。

- 参数 `value`：偏移时长，可为负、可超过一天。
- 返回：回绕到 [00:00, 24:00) 内的时刻；23:00 加 2 小时得到 01:00。
- 说明：取模而非溢出报错，因此损失了"跨天"信息；需要保留跨天语义请用 `DateTime`。
#### `TimeOnly::AddHours`（方法）

```cpp
TimeOnly AddHours(Float64 value) const noexcept
```

按小时平移，支持小数并跨午夜回绕（对应 .NET 的 AddHours）。

- 参数 `value`：偏移小时数，可为负、可带小数（如 1.5 表示 90 分钟）。
- 返回：回绕到一天内的时刻。
- 说明：内部按 tick 换算，小数不会像 `TimeSpan::FromHours` 那样被截断成整数小时。
#### `TimeOnly::AddMinutes`（方法）

```cpp
TimeOnly AddMinutes(Float64 value) const noexcept
```

按分钟平移，支持小数并跨午夜回绕（对应 .NET 的 AddMinutes）。

- 参数 `value`：偏移分钟数，可为负、可带小数。
- 返回：回绕到一天内的时刻。
#### `TimeOnly::IsBetween`（方法）

```cpp
bool IsBetween(TimeOnly start, TimeOnly end) const noexcept
```

是否位于 [start, end]（支持跨午夜区间）

- 参数 `start`：区间起点（含）。
- 参数 `end`：区间终点（含）。
- 返回：落在区间内为 true。
- 说明：两端都是闭区间；当 晚于 时视为跨午夜区间 （如 22:00 ~ 06:00），此时判断改为"≥ start 或 ≤ end"。 端点相等时只匹配该时刻本身，而非整天。
#### `TimeOnly::CompareTo`（方法）

```cpp
constexpr Int32 CompareTo(const TimeOnly& other) const noexcept
```

按一天内的先后比较两个时刻。

- 参数 `other`：对比对象。
- 返回：本对象更早为 -1，更晚为 1，相同时刻为 0。
- 说明：比较的是 tick 而非时分秒字段，因此连亚毫秒精度一起参与排序。
#### `TimeOnly::Equals`（方法）

```cpp
constexpr bool Equals(const TimeOnly& other) const noexcept
```

判断是否为同一时刻（tick 级相等）。

- 参数 `other`：对比对象。
- 返回：tick 数相同时为 true；01:00:00.000 与 01:00:00.0001 视为不同。
#### `TimeOnly::GetHashCode`（方法）

```cpp
constexpr SizeType GetHashCode() const noexcept
```

取哈希值，供哈希容器使用。

- 返回：tick 数转成的 `SizeType`；与 `Equals` 自洽。
#### `TimeOnly::operator`（方法）

```cpp
constexpr bool operator==(const TimeOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeOnly::operator`（方法）

```cpp
constexpr bool operator!=(const TimeOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeOnly::operator`（方法）

```cpp
constexpr bool operator<(const TimeOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeOnly::operator`（方法）

```cpp
constexpr bool operator>(const TimeOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeOnly::operator`（方法）

```cpp
constexpr bool operator<=(const TimeOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeOnly::operator`（方法）

```cpp
constexpr bool operator>=(const TimeOnly& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeOnly::ToString`（方法）

```cpp
String ToString() const
```

输出可读时刻：整秒时只到秒，有亚秒部分才追加小数。

- 返回：tick 为整秒倍数时形如 `09:30:15`，否则形如 `09:30:15.5`。
- 说明：按"是否有亚秒部分"在 `format = 2` 与 `3` 之间自动选择， 因此同一类型可能产出不同长度的文本；需要稳定宽度请用带格式串的重载。 也等价于 .NET 的 `TimeOnly.ToString()`（短时间模式，InvariantCulture）。
#### `TimeOnly::ToString`（方法）

```cpp
String ToString(Int32 format) const
```

format 同 .NET：0 = hh:mm tt 语义之外，这里用段数表示 1 → HH:mm；2 → HH:mm:ss；3 → HH:mm:ss.fffffff

- 参数 `format`：段数：≤1 输出 `HH:mm`，2 输出 `HH:mm:ss`，≥3 再附加小数部分。
- 返回：按段数拼出的时刻文本。
- 说明：实际与注释略有出入：`format ≥ 3` 时小数部分会**去掉尾部零**，且恰好为零时 连小数点一起省略；因此 `format = 3` 可能输出 `09:30:00` 而非固定 7 位小数。 这不是 .NET 的 `"fffffff"` 语义，需要固定宽度请用字符串格式重载。
#### `TimeOnly::ToString`（方法）

```cpp
String ToString(StringView format) const
```

按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。

- 参数 `format`：格式串，例如 "t" / "T" / "O" / "HH:mm:ss.fff"。
- 返回：格式化后的字符串。
- 说明：格式串非法或含日期/偏移说明符时抛 `FormatException`。
#### `TimeOnly::TryFormat`（方法）

```cpp
bool TryFormat(Collections::Span<char> destination, SizeType& written, StringView format) const noexcept
```

把格式化结果写入调用方缓冲区；空间不足或格式非法时返回 false。

- 参数 `destination`：目标字符视图。
- 参数 `written`：输出：实际写入字符数。
- 参数 `format`：格式串。
- 返回：成功时为 true。
- 说明：失败时 被置 0；`noexcept`，适合热路径的免分配格式化。
#### `TimeOnly::TryParseExact`（方法）

```cpp
static bool TryParseExact(StringView text, StringView format, TimeOnly& out) noexcept
```

按格式串精确解析（对应 .NET 的 `TimeOnly.TryParseExact`）。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串，标准单字符或自定义模式。
- 参数 `out`：输出：解析结果（失败时不修改）。
- 返回：成功时为 true。
- 说明：未出现的时间分量按 0 处理（`"HH"` 解析 `"09"` 得到 09:00:00）。 出现任何日期或偏移说明符都判失败。
#### `TimeOnly::ParseExact`（方法）

```cpp
static TimeOnly ParseExact(StringView text, StringView format)
```

按格式串精确解析，失败抛 `Runtime::FormatException`。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串。
- 返回：解析结果。
#### `TimeOnly::Parse`（方法）

```cpp
static TimeOnly Parse(const char* data, SizeType length)
```

解析 "HH:MM[:SS[.fff]]"（指针 + 长度版，零拷贝；失败抛 FormatException）。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 返回：解析结果。
#### `TimeOnly::Parse`（方法）

```cpp
static TimeOnly Parse(const String& text)
```

解析 `"HH:MM[:SS[.fff]]"`（`String` 版），失败抛 `FormatException`。

- 参数 `text`：待解析文本。
- 返回：解析结果。
#### `TimeOnly::Parse`（方法）

```cpp
static TimeOnly Parse(const char* text)
```

解析 "HH:MM[:SS[.fff]]"（C 字符串版）。

- 参数 `text`：以 '\0' 结尾的时间文本。
- 返回：解析结果。
- 说明：为 nullptr 时抛 `FormatException`（而非崩溃）。
#### `TimeOnly::Parse`（方法）

```cpp
static TimeOnly Parse(StringView text)
```

解析 "HH:MM[:SS[.fff]]"（视图版，零拷贝）。

- 参数 `text`：时间视图。
- 返回：解析结果。
#### `TimeOnly::TryParse`（方法）

```cpp
static bool TryParse(const String& text, TimeOnly& result)
```

解析 `"HH:MM[:SS[.fff]]"`（`String` 版），失败不抛异常。

- 参数 `text`：待解析文本。
- 参数 `result`：输出：解析结果；失败时保持不变。
- 返回：成功时为 true。
#### `TimeOnly::TryParse`（方法）

```cpp
static bool TryParse(const char* text, TimeOnly& result)
```

解析 "HH:MM[:SS[.fff]]"（C 字符串版）。

- 参数 `text`：以 '\0' 结尾的时间文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
- 说明：为 nullptr 时返回 false。
#### `TimeOnly::TryParse`（方法）

```cpp
static bool TryParse(StringView text, TimeOnly& result)
```

解析 "HH:MM[:SS[.fff]]"（视图版，零拷贝）。

- 参数 `text`：时间视图。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `TimeOnly::TryParse`（方法）

```cpp
static bool TryParse(const char* data, SizeType length, TimeOnly& result)
```

指针 + 长度核心：按索引裁剪空白，不构造临时串。

- 参数 `data`：文本起始位置。
- 参数 `length`：字符数。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
- 说明：接受 `HH:MM`、`HH:MM:SS`、`HH:MM:SS.fff`，秒与小数可省略。 宽松之处：`text[2]`、`text[5]` 的分隔符**不校验**；小数部分要求总长至少 12 （即 `.fff` 三位），长度不足时小数被**静默忽略**；三位以后的字符（含尾部垃圾） 一律不读。需要严格校验请用 `TryParseExact(StringView, StringView, TimeOnly&)`。
#### `ToDateTime`（方法）

```cpp
inline DateTime DateOnly::ToDateTime(TimeOnly time) const noexcept
```

函数 `ToDateTime`：按参数完成对应操作。

- 参数 `time`：输入参数 `time`。
- 返回：操作结果。
#### `ToDateTime`（方法）

```cpp
inline DateTime DateOnly::ToDateTime(TimeOnly time, DateTimeKind kind) const noexcept
```

函数 `ToDateTime`：按参数完成对应操作。

- 参数 `time`：输入参数 `time`。
- 参数 `kind`：输入参数 `kind`。
- 返回：操作结果。
#### `Time::DateOnly`（别名）

```cpp
using Time::DateOnly
```

别名 `Time::DateOnly`：等价于声明中的目标类型。

#### `Time::TimeOnly`（别名）

```cpp
using Time::TimeOnly
```

别名 `Time::TimeOnly`：等价于声明中的目标类型。

## ASL/Time/DateTime.h

#### `DateTimeKind`（类型）

```cpp
enum class DateTimeKind : UInt8 {
```

时间点所属时区

#### `Unspecified`（枚举值）

```cpp
Unspecified = 0
```

枚举值 `Unspecified`。

#### `Utc`（枚举值）

```cpp
Utc = 1
```

枚举值 `Utc`。

#### `Local`（枚举值）

```cpp
Local = 2
```

枚举值 `Local`。

#### `DayOfWeek`（类型）

```cpp
enum class DayOfWeek : UInt8 {
```

星期（与 .NET 一致：星期日 = 0）

#### `Sunday`（枚举值）

```cpp
Sunday = 0
```

枚举值 `Sunday`。

#### `Monday`（枚举值）

```cpp
Monday = 1
```

枚举值 `Monday`。

#### `Tuesday`（枚举值）

```cpp
Tuesday = 2
```

枚举值 `Tuesday`。

#### `Wednesday`（枚举值）

```cpp
Wednesday = 3
```

枚举值 `Wednesday`。

#### `Thursday`（枚举值）

```cpp
Thursday = 4
```

枚举值 `Thursday`。

#### `Friday`（枚举值）

```cpp
Friday = 5
```

枚举值 `Friday`。

#### `Saturday`（枚举值）

```cpp
Saturday = 6
```

枚举值 `Saturday`。

#### `LocalOffsetTicks`（方法）

```cpp
inline Int64 LocalOffsetTicks() noexcept
```

当前本地时区相对 UTC 的偏移（以 tick 计）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime`（类型）

```cpp
class DateTime {
```

类型 `DateTime`：职责与用法见下列公开成员。

#### `DateTime::TicksPerMicrosecond`（字段）

```cpp
static constexpr Int64 TicksPerMicrosecond = TimeSpan::TicksPerMicrosecond
```

保存 `TicksPerMicrosecond` 的状态；类型与取值范围见声明。

#### `DateTime::TicksPerMillisecond`（字段）

```cpp
static constexpr Int64 TicksPerMillisecond = TimeSpan::TicksPerMillisecond
```

保存 `TicksPerMillisecond` 的状态；类型与取值范围见声明。

#### `DateTime::TicksPerSecond`（字段）

```cpp
static constexpr Int64 TicksPerSecond = TimeSpan::TicksPerSecond
```

保存 `TicksPerSecond` 的状态；类型与取值范围见声明。

#### `DateTime::TicksPerMinute`（字段）

```cpp
static constexpr Int64 TicksPerMinute = TimeSpan::TicksPerMinute
```

保存 `TicksPerMinute` 的状态；类型与取值范围见声明。

#### `DateTime::TicksPerHour`（字段）

```cpp
static constexpr Int64 TicksPerHour = TimeSpan::TicksPerHour
```

保存 `TicksPerHour` 的状态；类型与取值范围见声明。

#### `DateTime::TicksPerDay`（字段）

```cpp
static constexpr Int64 TicksPerDay = TimeSpan::TicksPerDay
```

保存 `TicksPerDay` 的状态；类型与取值范围见声明。

#### `DateTime::DateTime`（方法）

```cpp
constexpr DateTime() noexcept : ticks(0) , kind(DateTimeKind::Unspecified)
```

提供 `DateTime` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::FromTicks`（方法）

```cpp
static constexpr DateTime FromTicks(Int64 tickCount, DateTimeKind dateTimeKind = DateTimeKind::Utc) noexcept
```

函数 `FromTicks`：按参数完成对应操作。

- 参数 `tickCount`：输入参数 `tickCount`。
- 参数 `dateTimeKind`：输入参数 `dateTimeKind`。
- 返回：操作结果。
#### `DateTime::FromUnixTimeSeconds`（方法）

```cpp
static constexpr DateTime FromUnixTimeSeconds(Int64 seconds) noexcept
```

从输入构造或解析出 `FromUnixTimeSeconds` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `seconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::FromUnixTimeMilliseconds`（方法）

```cpp
static constexpr DateTime FromUnixTimeMilliseconds(Int64 milliseconds) noexcept
```

从输入构造或解析出 `FromUnixTimeMilliseconds` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `milliseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::FromUnixTimeMicroseconds`（方法）

```cpp
static constexpr DateTime FromUnixTimeMicroseconds(Int64 microseconds) noexcept
```

从输入构造或解析出 `FromUnixTimeMicroseconds` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `microseconds`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::FromComponents`（方法）

```cpp
static DateTime FromComponents(Int64 year, UInt32 month, UInt32 day, UInt32 hour = 0, UInt32 minute = 0, UInt32 second = 0, UInt32 millisecond = 0) noexcept
```

由年月日时分秒构造（超出范围的取值按进位处理）

#### `DateTime::UtcNow`（方法）

```cpp
static DateTime UtcNow() noexcept
```

提供 `UtcNow` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Now`（方法）

```cpp
static DateTime Now() noexcept
```

提供 `Now` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::UnixEpoch`（方法）

```cpp
static constexpr DateTime UnixEpoch() noexcept
```

提供 `UnixEpoch` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Ticks`（方法）

```cpp
constexpr Int64 Ticks() const noexcept
```

提供 `Ticks` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Kind`（方法）

```cpp
constexpr DateTimeKind Kind() const noexcept
```

提供 `Kind` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::ToUnixTimeSeconds`（方法）

```cpp
constexpr Int64 ToUnixTimeSeconds() const noexcept
```

提供 `ToUnixTimeSeconds` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DateTime::ToUnixTimeMilliseconds`（方法）

```cpp
constexpr Int64 ToUnixTimeMilliseconds() const noexcept
```

提供 `ToUnixTimeMilliseconds` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DateTime::ToUnixTimeMicroseconds`（方法）

```cpp
constexpr Int64 ToUnixTimeMicroseconds() const noexcept
```

提供 `ToUnixTimeMicroseconds` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DateTime::DaysSinceEpoch`（方法）

```cpp
constexpr Int64 DaysSinceEpoch() const noexcept
```

儒略日序号（自 1970-01-01 起的天数，向下取整）

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DateTime::Year`（方法）

```cpp
Int64 Year() const noexcept
```

提供 `Year` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Month`（方法）

```cpp
UInt32 Month() const noexcept
```

提供 `Month` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Day`（方法）

```cpp
UInt32 Day() const noexcept
```

提供 `Day` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Hour`（方法）

```cpp
UInt32 Hour() const noexcept
```

提供 `Hour` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Minute`（方法）

```cpp
UInt32 Minute() const noexcept
```

提供 `Minute` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Second`（方法）

```cpp
UInt32 Second() const noexcept
```

提供 `Second` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Millisecond`（方法）

```cpp
UInt32 Millisecond() const noexcept
```

提供 `Millisecond` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Microsecond`（方法）

```cpp
UInt32 Microsecond() const noexcept
```

提供 `Microsecond` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::DayOfYear`（方法）

```cpp
UInt32 DayOfYear() const noexcept
```

当年的第几天（1 起）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::Weekday`（方法）

```cpp
DayOfWeek Weekday() const noexcept
```

提供 `Weekday` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::IsLeapYear`（方法）

```cpp
bool IsLeapYear() const noexcept
```

判断 `IsLeapYear` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DateTime::Date`（方法）

```cpp
DateTime Date() const noexcept
```

当天零点

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DateTime::TimeOfDay`（方法）

```cpp
TimeSpan TimeOfDay() const noexcept
```

当天已过去的时间

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DateTime::ToUniversalTime`（方法）

```cpp
DateTime ToUniversalTime() const noexcept
```

提供 `ToUniversalTime` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DateTime::ToLocalTime`（方法）

```cpp
DateTime ToLocalTime() const noexcept
```

提供 `ToLocalTime` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DateTime::AddTicks`（方法）

```cpp
DateTime AddTicks(Int64 count) const noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddMicroseconds`（方法）

```cpp
DateTime AddMicroseconds(Int64 count) const noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddMilliseconds`（方法）

```cpp
DateTime AddMilliseconds(Int64 count) const noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddSeconds`（方法）

```cpp
DateTime AddSeconds(Int64 count) const noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddMinutes`（方法）

```cpp
DateTime AddMinutes(Int64 count) const noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddHours`（方法）

```cpp
DateTime AddHours(Int64 count) const noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddDays`（方法）

```cpp
DateTime AddDays(Int64 count) const noexcept
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddMonths`（方法）

```cpp
DateTime AddMonths(Int64 count) const noexcept
```

加月份：按日历推进，目标月天数不足时取月末

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::AddYears`（方法）

```cpp
DateTime AddYears(Int64 count) const noexcept
```

加年份：2 月 29 日在平年退到 2 月 28 日

- 参数 `count`：元素个数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::operator`（方法）

```cpp
TimeSpan operator-(const DateTime& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
DateTime operator+(const TimeSpan& span) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `span`：输入参数 `span`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
DateTime operator-(const TimeSpan& span) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `span`：输入参数 `span`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
constexpr bool operator==(const DateTime& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
constexpr bool operator!=(const DateTime& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
constexpr bool operator<(const DateTime& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
constexpr bool operator<=(const DateTime& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
constexpr bool operator>(const DateTime& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTime::operator`（方法）

```cpp
constexpr bool operator>=(const DateTime& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTime::ToString`（方法）

```cpp
String ToString() const
```

ISO 8601：yyyy-MM-ddTHH:mm:ss.fffffff（Utc 时追加 'Z'，秒以下为 0 时省略）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::ToString`（方法）

```cpp
String ToString(StringView format) const
```

按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。

- 参数 `format`：格式串，例如 "d" / "O" / "yyyy-MM-dd HH:mm:ss"。空串等价于 "G"。
- 返回：格式化后的字符串。
#### `DateTime::TryFormat`（方法）

```cpp
bool TryFormat(Collections::Span<char> destination, SizeType& written, StringView format) const noexcept
```

把格式化结果写入调用方缓冲区；空间不足或格式串非法时返回 false。

- 参数 `destination`：目标字符视图。
- 参数 `written`：输出：实际写入字符数。
- 参数 `format`：格式串。
- 返回：成功时为 true。
#### `DateTime::ToDateString`（方法）

```cpp
String ToDateString() const
```

只输出日期部分：yyyy-MM-dd

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::TryParse`（方法）

```cpp
static bool TryParse(const char* text, DateTime& out) noexcept
```

解析 ISO 8601；失败返回 false 且不修改 out

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `out`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DateTime::TryParse`（方法）

```cpp
static bool TryParse(const char* data, SizeType length, DateTime& out) noexcept
```

解析 ISO 8601（指针 + 长度：视图落在长串中间也安全）。

- 参数 `data`：字符起始位置。
- 参数 `length`：字符数。
- 参数 `out`：解析结果。
- 返回：成功时为 true。
#### `DateTime::TryParse`（方法）

```cpp
static bool TryParse(StringView text, DateTime& out) noexcept
```

解析 ISO 8601（零拷贝视图）。

- 参数 `text`：日期文本。
- 参数 `out`：解析结果。
- 返回：成功时为 true。
#### `DateTime::TryParse`（方法）

```cpp
static bool TryParse(const String& text, DateTime& out) noexcept
```

解析 ISO 8601（String）。

- 参数 `text`：日期文本。
- 参数 `out`：解析结果。
- 返回：成功时为 true。
#### `DateTime::Parse`（方法）

```cpp
static DateTime Parse(StringView text)
```

解析 ISO 8601，失败抛 `Runtime::FormatException`。

- 参数 `text`：日期文本。
- 返回：解析结果。
#### `DateTime::Parse`（方法）

```cpp
static DateTime Parse(const char* text)
```

解析 ISO 8601，失败抛 `Runtime::FormatException`。

- 参数 `text`：日期文本。
- 返回：解析结果。
#### `DateTime::Parse`（方法）

```cpp
static DateTime Parse(const String& text)
```

解析 ISO 8601，失败抛 `Runtime::FormatException`。

- 参数 `text`：日期文本。
- 返回：解析结果。
#### `DateTime::TryParseExact`（方法）

```cpp
static bool TryParseExact(StringView text, StringView format, DateTime& out) noexcept
```

按格式串精确解析（对应 .NET 的 `DateTime.TryParseExact`）。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串，标准单字符或自定义模式。
- 参数 `out`：输出：解析结果（失败时不修改）。
- 返回：成功时为 true。
- 说明：与 .NET 的差异见 DateTimeParse.h：缺省的年月日不回退到"今天"， 偏移只解析不应用（"Z" 仍会把 Kind 置为 Utc）。
#### `DateTime::ParseExact`（方法）

```cpp
static DateTime ParseExact(StringView text, StringView format)
```

按格式串精确解析，失败抛 `Runtime::FormatException`。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串。
- 返回：解析结果。
#### `UtcNow`（方法）

```cpp
inline DateTime DateTime::UtcNow() noexcept
```

函数 `UtcNow`：按参数完成对应操作。

- 返回：操作结果。
#### `Now`（方法）

```cpp
inline DateTime DateTime::Now() noexcept
```

函数 `Now`：按参数完成对应操作。

- 返回：操作结果。
#### `TryParse`（方法）

```cpp
inline bool DateTime::TryParse(const char* text, DateTime& out) noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `out`：输入参数 `out`。
- 返回：操作结果。
#### `TryParse`（方法）

```cpp
inline bool DateTime::TryParse(const char* data, SizeType length, DateTime& out) noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `data`：输入参数 `data`。
- 参数 `length`：输入参数 `length`。
- 参数 `out`：输入参数 `out`。
- 返回：操作结果。
#### `TryParse`（方法）

```cpp
inline bool DateTime::TryParse(StringView text, DateTime& out) noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `out`：输入参数 `out`。
- 返回：操作结果。
#### `TryParse`（方法）

```cpp
inline bool DateTime::TryParse(const String& text, DateTime& out) noexcept
```

函数 `TryParse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `out`：输入参数 `out`。
- 返回：操作结果。
#### `Parse`（方法）

```cpp
inline DateTime DateTime::Parse(StringView text)
```

函数 `Parse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `Parse`（方法）

```cpp
inline DateTime DateTime::Parse(const char* text)
```

函数 `Parse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `Parse`（方法）

```cpp
inline DateTime DateTime::Parse(const String& text)
```

函数 `Parse`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
#### `Time::DateTime`（别名）

```cpp
using Time::DateTime
```

别名 `Time::DateTime`：等价于声明中的目标类型。

#### `Time::DateTimeKind`（别名）

```cpp
using Time::DateTimeKind
```

别名 `Time::DateTimeKind`：等价于声明中的目标类型。

## ASL/Time/DateTimeFormat.h

#### `MonthNames`（字段）

```cpp
inline constexpr const char* MonthNames[12] = { "January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November", "December" }
```

InvariantCulture 的完整月名（下标 0 对应一月）。

#### `MonthAbbreviations`（字段）

```cpp
inline constexpr const char* MonthAbbreviations[12] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun", "Jul", "Aug", "Sep", "Oct", "Nov", "Dec" }
```

InvariantCulture 的缩写月名。

#### `DayNames`（字段）

```cpp
inline constexpr const char* DayNames[7] = { "Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday" }
```

InvariantCulture 的完整星期名（下标 0 对应星期日）。

#### `DayAbbreviations`（字段）

```cpp
inline constexpr const char* DayAbbreviations[7] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" }
```

InvariantCulture 的缩写星期名。

#### `FormatBuffer`（类型）

```cpp
class FormatBuffer {
```

格式化用的栈上字符缓冲区，避免逐段追加触发多次堆分配。

#### `FormatBuffer::FormatBuffer`（方法）

```cpp
FormatBuffer() noexcept
```

构造一个空缓冲区。

#### `FormatBuffer::Append`（方法）

```cpp
void Append(char value) noexcept
```

追加单个字符。

- 参数 `value`：待追加字符。
#### `FormatBuffer::Append`（方法）

```cpp
void Append(const char* text) noexcept
```

追加以 '\0' 结尾的 ASCII 文本。

- 参数 `text`：待追加文本。
#### `FormatBuffer::Append`（方法）

```cpp
void Append(const char* text, SizeType count) noexcept
```

追加指定长度的字符序列。

- 参数 `text`：字符序列起始位置。
- 参数 `count`：字符数。
#### `FormatBuffer::AppendNumber`（方法）

```cpp
void AppendNumber(Int64 value, Int32 minDigits) noexcept
```

按最小位数补零追加非负整数。

- 参数 `value`：非负整数。
- 参数 `minDigits`：最少输出位数。
#### `FormatBuffer::RemoveLast`（方法）

```cpp
void RemoveLast() noexcept
```

删除最后一个字符（用于 F 说明符全零时收回紧邻的小数点）。

#### `FormatBuffer::Last`（方法）

```cpp
char Last() const noexcept
```

最后一个字符；缓冲区为空时返回 '\0'。

- 返回：末尾字符。
#### `FormatBuffer::Length`（方法）

```cpp
SizeType Length() const noexcept
```

已写入的字符数。

- 返回：字符数。
#### `FormatBuffer::Data`（方法）

```cpp
const char* Data() const noexcept
```

缓冲区起始位置（不以 '\0' 结尾，取用时必须配合 Length）。

- 返回：字符序列起始位置。
#### `FormatBuffer::Overflowed`（方法）

```cpp
bool Overflowed() const noexcept
```

是否发生过缓冲区溢出。

- 返回：溢出时为 true。
#### `CountRun`（方法）

```cpp
inline SizeType CountRun(StringView format, SizeType& position) noexcept
```

把格式串中从 position 起连续相同说明符的个数返回，并推进 position。

- 参数 `format`：格式串。
- 参数 `position`：输入输出：扫描位置。
- 返回：连续相同字符的个数。
#### `AppendFraction`（方法）

```cpp
inline void AppendFraction(FormatBuffer& output, Int64 fractionTicks, SizeType width, bool trimZeros) noexcept
```

把 7 位 tick 小数按 f/F 说明符写入缓冲区。

- 参数 `output`：输出缓冲区。
- 参数 `fractionTicks`：一秒内的 tick 数（0..9,999,999）。
- 参数 `width`：说明符重复次数（1..7）。
- 参数 `trimZeros`：为 true 时按 F 语义去掉尾部零。
#### `Target`（类型）

```cpp
enum class Target : UInt8 {
```

格式化目标：决定合法说明符集合与标准格式的展开结果。

#### `DateOnly`（枚举值）

```cpp
DateOnly = 0
```

枚举值 `DateOnly`。

#### `TimeOnly`（枚举值）

```cpp
TimeOnly = 1
```

枚举值 `TimeOnly`。

#### `DateTime`（枚举值）

```cpp
DateTime = 2
```

枚举值 `DateTime`。

#### `DateTimeOffset`（枚举值）

```cpp
DateTimeOffset = 3
```

枚举值 `DateTimeOffset`。

#### `Components`（类型）

```cpp
struct Components {
```

一次格式化所需的全部字段。 刻意不用 DateTime / TimeSpan 类型做参数——DateTimeFormat.h 被 DateTime.h 包含， 传对象会形成头文件环。

#### `Components::year`（字段）

```cpp
Int64 year = 1; ///< 年（1..9999）
```

字段 `year`：保存所属类型的状态。

#### `Components::month`（字段）

```cpp
Int32 month = 1; ///< 月（1..12）
```

字段 `month`：保存所属类型的状态。

#### `Components::day`（字段）

```cpp
Int32 day = 1; ///< 日（1..31）
```

字段 `day`：保存所属类型的状态。

#### `Components::weekday`（字段）

```cpp
Int32 weekday = 0; ///< 0 = 星期日（与 .NET DayOfWeek 一致）
```

字段 `weekday`：保存所属类型的状态。

#### `Components::hour`（字段）

```cpp
Int32 hour = 0; ///< 时（0..23，24 小时制）
```

字段 `hour`：保存所属类型的状态。

#### `Components::minute`（字段）

```cpp
Int32 minute = 0; ///< 分（0..59）
```

字段 `minute`：保存所属类型的状态。

#### `Components::second`（字段）

```cpp
Int32 second = 0; ///< 秒（0..59）
```

字段 `second`：保存所属类型的状态。

#### `Components::fractionTicks`（字段）

```cpp
Int64 fractionTicks = 0; ///< 一秒内的 tick（0..9,999,999）
```

字段 `fractionTicks`：保存所属类型的状态。

#### `Components::kind`（字段）

```cpp
Int32 kind = 0; ///< 0 Unspecified / 1 Utc / 2 Local / 3 显式偏移
```

字段 `kind`：保存所属类型的状态。

#### `Components::offsetMinutes`（字段）

```cpp
Int32 offsetMinutes = 0; ///< 与 UTC 的差（Local 与显式偏移有效）
```

字段 `offsetMinutes`：保存所属类型的状态。

#### `StandardNeedsUtc`（方法）

```cpp
inline bool StandardNeedsUtc(Target target, StringView format) noexcept
```

该标准格式串是否要求以 UTC 呈现。 .NET 的口径并不统一：DateTime 只有 "U" 会转 UTC（"u" 只是把值原样当作 UTC 再追加 'Z'， "R" 也不转换）；DateTimeOffset 的 "u" / "R" / "r" 都会先转 UTC。

- 参数 `target`：格式化目标。
- 参数 `format`：格式串。
- 返回：需要 UTC 时为 true。
#### `ExpandStandard`（方法）

```cpp
inline void ExpandStandard(Target target, StringView format, const char*& pattern, SizeType& patternLength, bool& supported) noexcept
```

把单字符标准格式串展开为自定义模式；不是标准格式时原样返回。 空格式串等价于 .NET 的默认格式（DateOnly → "d"，其余 → "G"）。

- 参数 `target`：格式化目标。
- 参数 `format`：原始格式串。
- 参数 `pattern`：输出：展开后的模式（指向静态字面量或原格式串）。
- 参数 `patternLength`：输出：模式长度。
- 参数 `supported`：输出：是否为该目标支持的标准格式。
#### `FormatPattern`（方法）

```cpp
inline bool FormatPattern(FormatBuffer& output, Target target, StringView format, const Components& parts) noexcept
```

按自定义模式输出。 决定说明符的合法性与标准格式展开。

- 参数 `output`：输出缓冲区。
- 参数 `target`：格式化目标。
- 参数 `format`：格式串。
- 参数 `parts`：字段。
- 返回：格式串合法且未溢出时为 true。
#### `FormatDate`（方法）

```cpp
inline bool FormatDate(FormatBuffer& output, StringView format, Int64 year, Int32 month, Int32 day, Int32 weekday) noexcept
```

DateOnly 的格式化入口（保持既有签名不变）。

- 参数 `output`：输出缓冲区。
- 参数 `format`：格式串。
- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 参数 `day`：日（1..31）。
- 参数 `weekday`：星期（0 = 星期日）。
- 返回：格式串合法且未溢出时为 true。
#### `FormatTime`（方法）

```cpp
inline bool FormatTime(FormatBuffer& output, StringView format, Int32 hour, Int32 minute, Int32 second, Int64 fractionTicks) noexcept
```

TimeOnly 的格式化入口（保持既有签名不变）。

- 参数 `output`：输出缓冲区。
- 参数 `format`：格式串。
- 参数 `hour`：小时（0..23）。
- 参数 `minute`：分钟（0..59）。
- 参数 `second`：秒（0..59）。
- 参数 `fractionTicks`：一秒内的 tick 数（0..9,999,999）。
- 返回：格式串合法且未溢出时为 true。
#### `FormatDateTime`（方法）

```cpp
inline bool FormatDateTime(FormatBuffer& output, StringView format, const Components& parts) noexcept
```

DateTime 的格式化入口。

- 参数 `output`：输出缓冲区。
- 参数 `format`：格式串。
- 参数 `parts`：字段（`kind` 决定 K 的输出）。
- 返回：格式串合法且未溢出时为 true。
#### `FormatDateTimeOffset`（方法）

```cpp
inline bool FormatDateTimeOffset(FormatBuffer& output, StringView format, const Components& parts) noexcept
```

DateTimeOffset 的格式化入口（K / zzz 一律输出显式偏移）。

- 参数 `output`：输出缓冲区。
- 参数 `format`：格式串。
- 参数 `parts`：字段（`kind` 应为 3，`offsetMinutes` 为实际偏移）。
- 返回：格式串合法且未溢出时为 true。
#### `SpanTicksPerSecond`（字段）

```cpp
inline constexpr Int64 SpanTicksPerSecond = 10000000
```

TimeSpan 的 tick 常量（不引用 TimeSpan 本身，避免头文件环）。

#### `SpanTicksPerMinute`（字段）

```cpp
inline constexpr Int64 SpanTicksPerMinute = 60 * SpanTicksPerSecond
```

每分钟的 tick 数。

#### `SpanTicksPerHour`（字段）

```cpp
inline constexpr Int64 SpanTicksPerHour = 60 * SpanTicksPerMinute
```

每小时的 tick 数。

#### `SpanTicksPerDay`（字段）

```cpp
inline constexpr Int64 SpanTicksPerDay = 24 * SpanTicksPerHour
```

每天的 tick 数。

#### `AppendSpanFraction`（方法）

```cpp
inline void AppendSpanFraction(FormatBuffer& output, Int64 fractionTicks, SizeType width, bool trimZeros) noexcept
```

追加"一秒内的 tick"的 7 位小数中的前 位。 为 true 时去掉尾随 0（全 0 则什么都不输出）—— 与 DateTime 的 AppendFraction 不同，这里**不会**回收紧邻的小数点， 因为那个点是用户自己写的转义字面量（`ss\.FFF` 全零时要输出 "00."）。

- 参数 `output`：输出缓冲区。
- 参数 `fractionTicks`：一秒内的 tick 数（0..9,999,999）。
- 参数 `width`：说明符重复次数（1..7）。
- 参数 `trimZeros`：是否按 F 语义去掉尾部零。
#### `FormatTimeSpan`（方法）

```cpp
inline bool FormatTimeSpan(FormatBuffer& output, StringView format, Int64 ticks) noexcept
```

TimeSpan 的格式化入口。

- 参数 `output`：输出缓冲区。
- 参数 `format`：格式串（空串等价于 "c"）。
- 参数 `ticks`：总 tick 数。
- 返回：格式串合法且未溢出时为 true。
#### `TryCopyTo`（方法）

```cpp
inline bool TryCopyTo(const FormatBuffer& buffer, Collections::Span<char> destination, SizeType& written) noexcept
```

把已格式化的缓冲区写入调用方 Span；空间不足时返回 false 且不写入。

- 参数 `buffer`：已格式化的缓冲区。
- 参数 `destination`：目标字符视图。
- 参数 `written`：输出：实际写入字符数。
- 返回：成功时为 true。
## ASL/Time/DateTimeOffset.h

#### `DateTimeOffset`（类型）

```cpp
class DateTimeOffset {
```

类型 `DateTimeOffset`：职责与用法见下列公开成员。

#### `DateTimeOffset::TicksPerMicrosecond`（字段）

```cpp
static constexpr Int64 TicksPerMicrosecond = TimeSpan::TicksPerMicrosecond
```

每微秒的 tick 数（ASL 的 tick 为 100 纳秒，故为 10），取自 `TimeSpan`。

#### `DateTimeOffset::TicksPerMillisecond`（字段）

```cpp
static constexpr Int64 TicksPerMillisecond = TimeSpan::TicksPerMillisecond
```

每毫秒的 tick 数（10000），取自 `TimeSpan`。

#### `DateTimeOffset::TicksPerSecond`（字段）

```cpp
static constexpr Int64 TicksPerSecond = TimeSpan::TicksPerSecond
```

每秒的 tick 数（一千万），取自 `TimeSpan`。

#### `DateTimeOffset::TicksPerMinute`（字段）

```cpp
static constexpr Int64 TicksPerMinute = TimeSpan::TicksPerMinute
```

每分钟的 tick 数（六亿），取自 `TimeSpan`。

#### `DateTimeOffset::TicksPerHour`（字段）

```cpp
static constexpr Int64 TicksPerHour = TimeSpan::TicksPerHour
```

每小时的 tick 数（三百六十亿），取自 `TimeSpan`。

#### `DateTimeOffset::TicksPerDay`（字段）

```cpp
static constexpr Int64 TicksPerDay = TimeSpan::TicksPerDay
```

每天的 tick 数（八千六百四十亿），取自 `TimeSpan`。

#### `DateTimeOffset::MinTicks`（字段）

```cpp
static constexpr Int64 MinTicks = -621355968000000000LL
```

0001-01-01T00:00:00 相对 Unix epoch 的 tick 数（负数）

#### `DateTimeOffset::MaxTicks`（字段）

```cpp
static constexpr Int64 MaxTicks = 2534023007999999999LL
```

9999-12-31T23:59:59.9999999 相对 Unix epoch 的 tick 数

#### `DateTimeOffset::FileTimeEpochOffsetTicks`（字段）

```cpp
static constexpr Int64 FileTimeEpochOffsetTicks = 116444736000000000LL
```

1970-01-01 相对 1601-01-01（Windows FILETIME 基准）的 tick 数

#### `DateTimeOffset::DateTimeOffset`（方法）

```cpp
constexpr DateTimeOffset() noexcept
```

默认构造为 Unix epoch：1970-01-01T00:00:00+00:00（tick 为 0、偏移为 0）。

- 说明：与 .NET 默认的 0001-01-01T00:00:00+00:00 不同，因为 ASL 的 tick 以 Unix epoch 为 0。
#### `DateTimeOffset::DateTimeOffset`（方法）

```cpp
DateTimeOffset(Int64 ticks, const TimeSpan& offset) : clockTicks(ticks) , offsetMinutes(ValidateOffset(offset))
```

ticks 是本地时钟读数；offset 是它与 UTC 的差

- 参数 `ticks`：本地时钟 tick（Unix epoch 基准）；其与换算出的 UTC 时刻须在有效范围内。
- 参数 `offset`：UTC 偏移，必须为整分钟且在 ±14 小时内，否则抛异常。
#### `DateTimeOffset::DateTimeOffset`（方法）

```cpp
explicit DateTimeOffset(const DateTime& value) : clockTicks(value.Ticks()) , offsetMinutes(0)
```

.NET 语义：Utc → +00:00；Local / Unspecified → 本机偏移

- 参数 `value`：源 `DateTime`；Kind=Utc 时偏移取 0，其余取本机时区偏移。
#### `DateTimeOffset::DateTimeOffset`（方法）

```cpp
DateTimeOffset(const DateTime& value, const TimeSpan& offset) : clockTicks(value.Ticks()) , offsetMinutes(ValidateOffset(offset))
```

由 `DateTime` 与显式 UTC 偏移构造；Kind 非 Unspecified 时偏移须与之一致。

- 参数 `value`：时钟读数来源；Kind=Unspecified 时不校验偏移一致性。
- 参数 `offset`：UTC 偏移，须为整分钟、±14 小时内；Kind=Utc 时须为 0、Kind=Local 时须等于本机偏移，否则抛 `ArgumentException`。
#### `DateTimeOffset::DateTimeOffset`（方法）

```cpp
DateTimeOffset(Int64 year, UInt32 month, UInt32 day, UInt32 hour, UInt32 minute, UInt32 second, const TimeSpan& offset) : DateTimeOffset(DateTime::FromComponents(year, month, day, hour, minute, second).Ticks(), offset)
```

构造 `DateTimeOffset`：按参数初始化实例。

- 参数 `year`：输入参数 `year`。
- 参数 `month`：输入参数 `month`。
- 参数 `day`：输入参数 `day`。
- 参数 `hour`：输入参数 `hour`。
- 参数 `minute`：输入参数 `minute`。
- 参数 `second`：输入参数 `second`。
- 参数 `offset`：输入参数 `offset`。
#### `DateTimeOffset::DateTimeOffset`（方法）

```cpp
DateTimeOffset(const DateOnly& date, const TimeOnly& time, const TimeSpan& offset) : DateTimeOffset(date.ToDateTime(time).Ticks(), offset)
```

由日期、时间与 UTC 偏移组合构造，等价于以组合出的 `DateTime` 和偏移构造。

- 参数 `date`：本地日历日期。
- 参数 `time`：本地时钟时间。
- 参数 `offset`：UTC 偏移，约束同 `DateTimeOffset(DateTime, TimeSpan)`。
#### `DateTimeOffset::MinValue`（方法）

```cpp
static constexpr DateTimeOffset MinValue() noexcept
```

最小可表示时刻 `0001-01-01T00:00:00+00:00`（tick 为 `MinTicks`，偏移为 0）。

- 返回：偏移为零、本地时钟取 `MinTicks` 的实例。
#### `DateTimeOffset::MaxValue`（方法）

```cpp
static constexpr DateTimeOffset MaxValue() noexcept
```

最大可表示时刻 `9999-12-31T23:59:59.9999999+00:00`（tick 为 `MaxTicks`，偏移为 0）。

- 返回：偏移为零、本地时钟取 `MaxTicks` 的实例。
#### `DateTimeOffset::UnixEpoch`（方法）

```cpp
static constexpr DateTimeOffset UnixEpoch() noexcept
```

Unix 纪元 `1970-01-01T00:00:00+00:00`，即 tick 为 0、偏移为 0。

- 返回：与默认构造等价的实例。
#### `DateTimeOffset::UtcNow`（方法）

```cpp
static DateTimeOffset UtcNow()
```

取系统当前 UTC 时刻，偏移固定为 `+00:00`。

- 返回：以 UTC 时钟读数构造的实例，分辨率取决于 `DateTime::UtcNow`。
#### `DateTimeOffset::Now`（方法）

```cpp
static DateTimeOffset Now()
```

取系统当前时刻并按本机时区偏移表示。

- 返回：本地时钟读数加上本机时区偏移、且偏移为该时区的实例。
#### `DateTimeOffset::FromUnixTimeSeconds`（方法）

```cpp
static DateTimeOffset FromUnixTimeSeconds(Int64 seconds)
```

把 Unix 时间戳（自 1970-01-01T00:00:00Z 起的秒数）转为偏移为零的时刻。

- 参数 `seconds`：Unix 秒数，可为负数；乘以 tick 换算系数时不做溢出检查，超出有效范围会抛异常。
- 返回：偏移为 `+00:00`、时钟为对应 UTC 时刻的实例。
#### `DateTimeOffset::FromUnixTimeMilliseconds`（方法）

```cpp
static DateTimeOffset FromUnixTimeMilliseconds(Int64 milliseconds)
```

把 Unix 时间戳（自 1970-01-01T00:00:00Z 起的毫秒数）转为偏移为零的时刻。

- 参数 `milliseconds`：Unix 毫秒数，可为负数；亚毫秒精度被丢弃，乘积溢出会导致范围错误。
- 返回：偏移为 `+00:00`、时钟为对应 UTC 时刻的实例。
#### `DateTimeOffset::FromFileTime`（方法）

```cpp
static DateTimeOffset FromFileTime(Int64 fileTime)
```

把 Windows FILETIME（自 1601-01-01 起的 100 纳秒数）转为本地时区时刻。

- 参数 `fileTime`：FILETIME 值；先减去 `FileTimeEpochOffsetTicks` 换成 UTC，再叠加本机时区偏移。
- 返回：以本机时区偏移表示的实例。
#### `DateTimeOffset::Ticks`（方法）

```cpp
constexpr Int64 Ticks() const noexcept
```

本地时钟读数（Unix epoch 基准的 tick），未扣除偏移，故不同于 `UtcTicks`。

- 返回：存储的内部 tick 值，精度为 100 纳秒。
#### `DateTimeOffset::UtcTicks`（方法）

```cpp
constexpr Int64 UtcTicks() const noexcept
```

对应的 UTC 时刻 tick，即本地时钟减去 UTC 偏移。

- 返回：用于相等判断、比较与哈希的统一时间点口径。
#### `DateTimeOffset::Offset`（方法）

```cpp
TimeSpan Offset() const noexcept
```

UTC 偏移，以 `TimeSpan` 表示（整分钟）。

- 返回：取值在 ±14 小时之间且为整分钟的偏移。
#### `DateTimeOffset::OffsetMinutes`（方法）

```cpp
constexpr Int32 OffsetMinutes() const noexcept
```

UTC 偏移的整分钟数。

- 返回：范围 `[-840, 840]` 的整数；负值表示本地时钟落后于 UTC。
#### `DateTimeOffset::TotalOffsetMinutes`（方法）

```cpp
Float64 TotalOffsetMinutes() const noexcept
```

UTC 偏移的分钟数，以浮点表示以贴合 .NET 的同名属性。

- 返回：与 `OffsetMinutes` 相同的数值，因存储为整分钟故无小数部分。
#### `DateTimeOffset::DateTimeValue`（方法）

```cpp
DateTime DateTimeValue() const noexcept
```

对应 .NET 的 .DateTime 属性；C++ 里不能与 DateTime 类型同名， 所以叫 DateTimeValue()。ClockDateTime() 是同一含义的直观别名。

- 返回：以本地时钟表示、Kind 为 Unspecified 的 `DateTime`。
#### `DateTimeOffset::ClockDateTime`（方法）

```cpp
DateTime ClockDateTime() const noexcept
```

取本地时钟读数，等价于 `DateTimeValue`。

- 返回：Kind 为 Unspecified 的本地时钟 `DateTime`。
#### `DateTimeOffset::UtcDateTime`（方法）

```cpp
DateTime UtcDateTime() const noexcept
```

把当前值换算为 UTC 时刻，保持同一时间点不变。

- 返回：Kind 为 Utc、tick 为 `UtcTicks` 的 `DateTime`。
#### `DateTimeOffset::LocalDateTime`（方法）

```cpp
DateTime LocalDateTime() const noexcept
```

按本机时区偏移把 UTC 时刻换算为本地时间。

- 返回：Kind 为 Local 的 `DateTime`，tick 已叠加本机时区偏移。
#### `DateTimeOffset::Date`（方法）

```cpp
DateTime Date() const noexcept
```

取本地时钟读数中的日历日期部分。

- 返回：时间部分归零的本地日期 `DateTime`。
#### `DateTimeOffset::TimeOfDay`（方法）

```cpp
TimeSpan TimeOfDay() const noexcept
```

取本地时钟读数中自当日 00:00 起经过的时间。

- 返回：当日时间部分的 `TimeSpan`。
#### `DateTimeOffset::Year`（方法）

```cpp
Int64 Year() const noexcept
```

本地时钟读数中的年份。

- 返回：范围 `[1, 9999]` 的年份。
#### `DateTimeOffset::Month`（方法）

```cpp
UInt32 Month() const noexcept
```

本地时钟读数中的月份。

- 返回：范围 `[1, 12]` 的月份。
#### `DateTimeOffset::Day`（方法）

```cpp
UInt32 Day() const noexcept
```

本地时钟读数中的日号。

- 返回：范围 `[1, 当月天数]` 的日号。
#### `DateTimeOffset::Hour`（方法）

```cpp
UInt32 Hour() const noexcept
```

本地时钟读数中的小时分量（24 小时制）。

- 返回：范围 `[0, 23]` 的小时。
#### `DateTimeOffset::Minute`（方法）

```cpp
UInt32 Minute() const noexcept
```

本地时钟读数中的分钟分量。

- 返回：范围 `[0, 59]` 的分钟。
#### `DateTimeOffset::Second`（方法）

```cpp
UInt32 Second() const noexcept
```

本地时钟读数中的秒分量。

- 返回：范围 `[0, 59]` 的秒，不含闰秒。
#### `DateTimeOffset::Millisecond`（方法）

```cpp
UInt32 Millisecond() const noexcept
```

本地时钟读数中的毫秒分量。

- 返回：范围 `[0, 999]` 的毫秒。
#### `DateTimeOffset::Microsecond`（方法）

```cpp
UInt32 Microsecond() const noexcept
```

本地时钟读数中的微秒分量。

- 返回：微秒部分的数值，受 100 纳秒 tick 精度限制。
#### `DateTimeOffset::Nanosecond`（方法）

```cpp
UInt32 Nanosecond() const noexcept
```

本地时钟 tick 中不足 1 微秒的纳秒余数。

- 返回：`[0, 900]` 内以 100 为步长的数值，反映 100 纳秒 tick 精度。
#### `DateTimeOffset::Weekday`（方法）

```cpp
DayOfWeek Weekday() const noexcept
```

本地时钟读数对应的星期几。

- 返回：对应的 `DayOfWeek` 枚举值。
#### `DateTimeOffset::DayOfYear`（方法）

```cpp
UInt32 DayOfYear() const noexcept
```

本地时钟读数中当天在一年内的序号。

- 返回：范围 `[1, 366]`，闰年最大为 366。
#### `DateTimeOffset::ToUniversalTime`（方法）

```cpp
DateTimeOffset ToUniversalTime() const
```

把当前值换算为偏移 `+00:00` 的 UTC 时刻，时间点不变。

- 返回：偏移为 0、tick 为 `UtcTicks` 的实例。
#### `DateTimeOffset::ToLocalTime`（方法）

```cpp
DateTimeOffset ToLocalTime() const
```

把当前值换算为本机时区表示，时间点不变。

- 返回：偏移为本机时区、时钟为 UTC 时刻加上该偏移的实例。
#### `DateTimeOffset::ToOffset`（方法）

```cpp
DateTimeOffset ToOffset(const TimeSpan& offset) const
```

把当前值换算为指定 UTC 偏移表示，时间点不变。

- 参数 `offset`：目标 UTC 偏移，须为整分钟且在 ±14 小时内；若换算后本地时钟越界则抛异常。
- 返回：偏移为 `offset`、tick 为 UTC 时刻加上该偏移的实例。
#### `DateTimeOffset::ToUnixTimeSeconds`（方法）

```cpp
constexpr Int64 ToUnixTimeSeconds() const noexcept
```

取对应 UTC 时刻的 Unix 秒数。

- 返回：自 1970-01-01T00:00:00Z 起的秒数；亚秒部分按整数除法截断。
#### `DateTimeOffset::ToUnixTimeMilliseconds`（方法）

```cpp
constexpr Int64 ToUnixTimeMilliseconds() const noexcept
```

取对应 UTC 时刻的 Unix 毫秒数。

- 返回：自 1970-01-01T00:00:00Z 起的毫秒数；亚毫秒部分按整数除法截断。
#### `DateTimeOffset::ToFileTime`（方法）

```cpp
constexpr Int64 ToFileTime() const noexcept
```

把 UTC 时刻换算为 Windows FILETIME。

- 返回：自 1601-01-01 起的 100 纳秒数，即 UTC tick 加上 `FileTimeEpochOffsetTicks`。
#### `DateTimeOffset::AddTicks`（方法）

```cpp
DateTimeOffset AddTicks(Int64 value) const
```

在本地时钟上增减 tick，UTC 偏移保持不变。

- 参数 `value`：增减的 tick 数，可为负值；结果越界时抛 `ArgumentOutOfRangeException`。
- 返回：时钟为原值加 `value`、偏移不变的新实例。
#### `DateTimeOffset::Add`（方法）

```cpp
DateTimeOffset Add(const TimeSpan& value) const
```

在本地时钟上增减一个时间间隔，等价于 `AddTicks(value.Ticks())`。

- 参数 `value`：增减的时间间隔，可为负值。
- 返回：时钟已平移、偏移不变的新实例。
#### `DateTimeOffset::AddMicroseconds`（方法）

```cpp
DateTimeOffset AddMicroseconds(Float64 value) const
```

增减以浮点表示的微秒数，按 100 纳秒 tick 截断小数。

- 参数 `value`：微秒数，可为负；非整数部分会被舍去。
- 返回：时钟已平移、偏移不变的新实例。
#### `DateTimeOffset::AddMilliseconds`（方法）

```cpp
DateTimeOffset AddMilliseconds(Float64 value) const
```

增减以浮点表示的毫秒数，按 100 纳秒 tick 截断小数。

- 参数 `value`：毫秒数，可为负；非整数部分会被舍去。
- 返回：时钟已平移、偏移不变的新实例。
#### `DateTimeOffset::AddSeconds`（方法）

```cpp
DateTimeOffset AddSeconds(Float64 value) const
```

增减以浮点表示的秒数。

- 参数 `value`：秒数，可为负；不足一个 tick 的部分会被舍去。
- 返回：时钟已平移、偏移不变的新实例。
#### `DateTimeOffset::AddMinutes`（方法）

```cpp
DateTimeOffset AddMinutes(Float64 value) const
```

增减以浮点表示的分钟数。

- 参数 `value`：分钟数，可为负；不足一个 tick 的部分会被舍去。
- 返回：时钟已平移、偏移不变的新实例。
#### `DateTimeOffset::AddHours`（方法）

```cpp
DateTimeOffset AddHours(Float64 value) const
```

增减以浮点表示的小时数。

- 参数 `value`：小时数，可为负；不足一个 tick 的部分会被舍去。
- 返回：时钟已平移、偏移不变的新实例。
#### `DateTimeOffset::AddDays`（方法）

```cpp
DateTimeOffset AddDays(Float64 value) const
```

增减以浮点表示的天数。

- 参数 `value`：天数，可为负；不足一个 tick 的部分会被舍去。
- 返回：时钟已平移、偏移不变的新实例。
#### `DateTimeOffset::AddMonths`（方法）

```cpp
DateTimeOffset AddMonths(Int32 months) const
```

按本地日历增减月份，日号在原月份不存在时由 `DateTime` 归一化。

- 参数 `months`：增减的月数，可为负；结果越界时抛异常。
- 返回：偏移不变、日期已调整的新实例。
#### `DateTimeOffset::AddYears`（方法）

```cpp
DateTimeOffset AddYears(Int32 years) const
```

按本地日历增减年份，闰日会被归一化。

- 参数 `years`：增减的年数，可为负；结果越界时抛异常。
- 返回：偏移不变、日期已调整的新实例。
#### `DateTimeOffset::Subtract`（方法）

```cpp
TimeSpan Subtract(const DateTimeOffset& other) const noexcept
```

计算两个时刻的时间差，统一按 UTC 口径，忽略偏移差异。

- 参数 `other`：被减数时刻；偏移不同的两个值仍按同一时间点相减。
- 返回：本值 UTC 时刻减去 `other` UTC 时刻的 `TimeSpan`，可为正或负。
#### `DateTimeOffset::Subtract`（方法）

```cpp
DateTimeOffset Subtract(const TimeSpan& value) const
```

从本地时钟减去一个时间间隔，等价于 `AddTicks(-value.Ticks())`。

- 参数 `value`：要减去的时间间隔，可为负（此时相当于相加）。
- 返回：时钟已回退、偏移不变的新实例。
#### `DateTimeOffset::Compare`（方法）

```cpp
static int Compare(const DateTimeOffset& left, const DateTimeOffset& right) noexcept
```

函数 `Compare`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `DateTimeOffset::CompareTo`（方法）

```cpp
constexpr int CompareTo(const DateTimeOffset& other) const noexcept
```

按 UTC 时刻比较两个值，偏移差异不影响结果。

- 参数 `other`：与之比较的时刻。
- 返回：本值 UTC 时刻小于/等于/大于 `other` 时分别返回 -1/0/1。
#### `DateTimeOffset::Equals`（方法）

```cpp
constexpr bool Equals(const DateTimeOffset& other) const noexcept
```

按 UTC 时刻判等，与 .NET 一致：偏移不同但指向同一时间点视为相等。

- 参数 `other`：与之比较的时刻。
- 返回：两值 `UtcTicks` 相同时为 true，否则为 false。
#### `DateTimeOffset::Equals`（方法）

```cpp
static bool Equals(const DateTimeOffset& left, const DateTimeOffset& right) noexcept
```

函数 `Equals`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `DateTimeOffset::EqualsExact`（方法）

```cpp
constexpr bool EqualsExact(const DateTimeOffset& other) const noexcept
```

除 UTC 时刻外还要求 Offset 相同

- 参数 `other`：与之比较的时刻。
- 返回：本地时钟 tick 与 UTC 偏移分钟完全一致时为 true；用于需要区分表示形式的场合。
#### `DateTimeOffset::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

按 UTC 时刻计算哈希，保证与 `Equals` 一致的相等口径。

- 返回：由 `UtcTicks` 经 FNV 风格混合得到的哈希值；相同时间点偏移不同也得到相同哈希。
#### `DateTimeOffset::Deconstruct`（方法）

```cpp
void Deconstruct(DateOnly& date, TimeOnly& time, TimeSpan& offset) const noexcept
```

把当前值拆分为本地日历日期、本地时间与 UTC 偏移，供结构化绑定使用。

- 参数 `date`：输出：本地时钟对应的日期。
- 参数 `time`：输出：本地时钟对应的时间。
- 参数 `offset`：输出：UTC 偏移。
#### `DateTimeOffset::operator`（方法）

```cpp
constexpr bool operator==(const DateTimeOffset& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTimeOffset::operator`（方法）

```cpp
constexpr bool operator!=(const DateTimeOffset& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTimeOffset::operator`（方法）

```cpp
constexpr bool operator<(const DateTimeOffset& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTimeOffset::operator`（方法）

```cpp
constexpr bool operator>(const DateTimeOffset& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTimeOffset::operator`（方法）

```cpp
constexpr bool operator<=(const DateTimeOffset& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTimeOffset::operator`（方法）

```cpp
constexpr bool operator>=(const DateTimeOffset& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DateTimeOffset::ToString`（方法）

```cpp
String ToString(StringView format) const
```

按 .NET 标准/自定义格式串输出（InvariantCulture，详见 DateTimeFormat.h）。

- 参数 `format`：格式串，例如 "O" / "zzz" / "yyyy-MM-dd HH:mm:ss zzz"。空串等价于 "G"。
- 返回：格式化后的字符串。
#### `DateTimeOffset::TryFormat`（方法）

```cpp
bool TryFormat(Collections::Span<char> destination, SizeType& written, StringView format) const noexcept
```

把格式化结果写入调用方缓冲区；空间不足或格式串非法时返回 false。

- 参数 `destination`：目标字符视图。
- 参数 `written`：输出：实际写入字符数。
- 参数 `format`：格式串。
- 返回：成功时为 true。
#### `DateTimeOffset::TryParseExact`（方法）

```cpp
static bool TryParseExact(StringView text, StringView format, DateTimeOffset& out) noexcept
```

按格式串精确解析（对应 .NET 的 `DateTimeOffset.TryParseExact`）。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串，标准单字符或自定义模式。
- 参数 `out`：输出：解析结果（失败时不修改）。
- 返回：成功时为 true。
- 说明：格式串里没有偏移说明符时，偏移取 **0**（等价于 UTC）。 这是与 .NET 的一处有意差异：.NET 会取本机时区偏移，那样同一个字符串 在不同机器上会解析出不同结果，本库不读系统时区。带 `zzz` / `K` 的格式（以及标准格式 `"O"`）行为与 .NET 一致。
#### `DateTimeOffset::ParseExact`（方法）

```cpp
static DateTimeOffset ParseExact(StringView text, StringView format)
```

按格式串精确解析，失败抛 `Runtime::FormatException`。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串。
- 返回：解析结果。
#### `DateTimeOffset::ToString`（方法）

```cpp
String ToString() const
```

按 ISO 8601 输出本地时钟与显式偏移，形如 `yyyy-MM-ddTHH:mm:ss[.fffffff]±HH:mm`。

- 返回：格式化字符串；零偏移写作 `+00:00`，小数秒仅在非零时输出。
#### `DateTimeOffset::Parse`（方法）

```cpp
static DateTimeOffset Parse(const String& text)
```

按 ISO 8601 解析日期时间；支持 `Z`、`±hh:mm` 偏移，不带偏移时按本机时区解释。

- 参数 `text`：待解析文本，不可为空；格式为 `yyyy-MM-dd[Thh:mm[:ss[.fffffff]][Z|±hh[:mm]]]`。
- 返回：解析出的时刻；格式非法或超出有效范围时抛 `Runtime::FormatException`。
#### `DateTimeOffset::Parse`（方法）

```cpp
static DateTimeOffset Parse(const char* text)
```

按 ISO 8601 解析 C 字符串，语义与 `Parse(const String&)` 相同。

- 参数 `text`：以 NUL 结尾的待解析文本；为 null、格式非法或越界均视为失败。
- 返回：解析出的时刻；失败时抛 `Runtime::FormatException`。
#### `DateTimeOffset::TryParse`（方法）

```cpp
static bool TryParse(const char* text, DateTimeOffset& result) noexcept
```

按 ISO 8601 解析 C 字符串，失败不抛异常。

- 参数 `text`：以 NUL 结尾的文本，可为 null（返回 false）；支持 `Z` 与 `±hh[:mm]` 偏移，无偏移时按本机时区解释。
- 参数 `result`：输出：解析成功时写入结果，失败时保持不变。
- 返回：解析成功为 true；null、格式非法、日期时间越界或偏移超出 ±14 小时为 false。
- 说明：小数秒最多取 7 位，多余位舍弃，对应 100 纳秒 tick 精度。
#### `DateTimeOffset::TryParse`（方法）

```cpp
static bool TryParse(const String& text, DateTimeOffset& result) noexcept
```

把 `String` 转为 C 字符串后调用对应的 `TryParse` 重载。

- 参数 `text`：待解析文本，可为空串（解析失败）。
- 参数 `result`：输出：解析成功时写入结果，失败时保持不变。
- 返回：解析成功为 true，格式非法或越界为 false。
#### `operator`（方法）

```cpp
inline DateTimeOffset operator+(const DateTimeOffset& value, const TimeSpan& span)
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `span`：输入参数 `span`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DateTimeOffset operator-(const DateTimeOffset& value, const TimeSpan& span)
```

函数 `operator`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 参数 `span`：输入参数 `span`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline TimeSpan operator-(const DateTimeOffset& left, const DateTimeOffset& right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `Time::DateTimeOffset`（别名）

```cpp
using Time::DateTimeOffset
```

别名 `Time::DateTimeOffset`：等价于声明中的目标类型。

## ASL/Time/DateTimeParse.h

#### `DateTimeFormatDetail::CountRun`（别名）

```cpp
using DateTimeFormatDetail::CountRun
```

别名 `DateTimeFormatDetail::CountRun`：等价于声明中的目标类型。

#### `DateTimeFormatDetail::DayAbbreviations`（别名）

```cpp
using DateTimeFormatDetail::DayAbbreviations
```

别名 `DateTimeFormatDetail::DayAbbreviations`：等价于声明中的目标类型。

#### `DateTimeFormatDetail::DayNames`（别名）

```cpp
using DateTimeFormatDetail::DayNames
```

别名 `DateTimeFormatDetail::DayNames`：等价于声明中的目标类型。

#### `DateTimeFormatDetail::ExpandStandard`（别名）

```cpp
using DateTimeFormatDetail::ExpandStandard
```

别名 `DateTimeFormatDetail::ExpandStandard`：等价于声明中的目标类型。

#### `DateTimeFormatDetail::MonthAbbreviations`（别名）

```cpp
using DateTimeFormatDetail::MonthAbbreviations
```

别名 `DateTimeFormatDetail::MonthAbbreviations`：等价于声明中的目标类型。

#### `DateTimeFormatDetail::MonthNames`（别名）

```cpp
using DateTimeFormatDetail::MonthNames
```

别名 `DateTimeFormatDetail::MonthNames`：等价于声明中的目标类型。

#### `DateTimeFormatDetail::Target`（别名）

```cpp
using DateTimeFormatDetail::Target
```

别名 `DateTimeFormatDetail::Target`：等价于声明中的目标类型。

#### `ParseResult`（类型）

```cpp
struct ParseResult {
```

解析结果：只装字段，不装 tick（避免依赖 DateTime.h）。

#### `ParseResult::year`（字段）

```cpp
Int64 year = 0; ///< 年（1..9999）
```

字段 `year`：保存所属类型的状态。

#### `ParseResult::month`（字段）

```cpp
Int32 month = 0; ///< 月（1..12）
```

字段 `month`：保存所属类型的状态。

#### `ParseResult::day`（字段）

```cpp
Int32 day = 0; ///< 日（1..31）
```

字段 `day`：保存所属类型的状态。

#### `ParseResult::hour`（字段）

```cpp
Int32 hour = 0; ///< 时（0..23）
```

字段 `hour`：保存所属类型的状态。

#### `ParseResult::minute`（字段）

```cpp
Int32 minute = 0; ///< 分（0..59）
```

字段 `minute`：保存所属类型的状态。

#### `ParseResult::second`（字段）

```cpp
Int32 second = 0; ///< 秒（0..59）
```

字段 `second`：保存所属类型的状态。

#### `ParseResult::fractionTicks`（字段）

```cpp
Int64 fractionTicks = 0; ///< 一秒内的 tick（0..9,999,999）
```

字段 `fractionTicks`：保存所属类型的状态。

#### `ParseResult::offsetMinutes`（字段）

```cpp
Int32 offsetMinutes
```

解析到的时区偏移（分钟）；未出现 z/K 时为 0。

#### `ParseResult::hasOffset`（字段）

```cpp
bool hasOffset = false
```

是否出现了偏移说明符。

#### `ParseResult::utc`（字段）

```cpp
bool utc = false
```

是否出现了 'Z'（此时 Kind 应为 Utc）。

#### `MatchName`（方法）

```cpp
inline bool MatchName(StringView text, SizeType& position, const char* name) noexcept
```

ASCII 大小写无关地比较一段前缀。

- 参数 `text`：输入。
- 参数 `position`：输入输出：比较起点，成功时推进到名字之后。
- 参数 `name`：以 '\0' 结尾的候选名字。
- 返回：匹配时为 true。
#### `ReadDigits`（方法）

```cpp
inline bool ReadDigits(StringView text, SizeType& position, SizeType maxDigits, SizeType minDigits, Int32& value) noexcept
```

读 1..maxDigits 位十进制数（不检查位数下限）。

- 参数 `text`：输入。
- 参数 `position`：输入输出：读取起点。
- 参数 `maxDigits`：最多读几位。
- 参数 `minDigits`：至少读几位。
- 参数 `value`：输出：读到的数值。
- 返回：读取成功时为 true。
#### `ExpandTwoDigitYear`（方法）

```cpp
inline Int64 ExpandTwoDigitYear(Int32 twoDigits) noexcept
```

两位年份按 .NET 的枢轴规则还原：小于 50 补 2000，否则补 1900。

- 参数 `twoDigits`：两位年份。
- 返回：四位年份。
#### `ParseExact`（方法）

```cpp
inline bool ParseExact(Target target, StringView text, StringView format, ParseResult& result) noexcept
```

按格式串精确解析，目标类型决定合法说明符集合与必填字段。

- 参数 `target`：目标类型（DateOnly / TimeOnly / DateTime / DateTimeOffset）。
- 参数 `text`：待解析文本。
- 参数 `format`：格式串（标准单字符或自定义模式）。
- 参数 `result`：输出：解析结果。
- 返回：成功时为 true。
- 说明：说明符的合法性按目标收紧：DateOnly 拒绝时间与偏移说明符，TimeOnly 拒绝 日期与偏移说明符，DateTime / DateTimeOffset 接受全部（与各自 FormatPattern 的接受集对称，保证 ToString → TryParseExact 往返不会莫名失败）。
#### `ParseDateTimeExact`（方法）

```cpp
inline bool ParseDateTimeExact(StringView text, StringView format, ParseResult& result) noexcept
```

按格式串精确解析 DateTime（等价于 `ParseExact(Target::DateTime, ...)`）。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串。
- 参数 `result`：输出：解析结果。
- 返回：成功时为 true。
#### `TimeSpanParseResult`（类型）

```cpp
struct TimeSpanParseResult {
```

TimeSpan 精确解析结果（未展开成 tick，避免依赖 TimeSpan.h）。

#### `TimeSpanParseResult::days`（字段）

```cpp
Int64 days = 0; ///< 天数（非负）
```

字段 `days`：保存所属类型的状态。

#### `TimeSpanParseResult::hours`（字段）

```cpp
Int32 hours = 0; ///< 小时（0..23）
```

字段 `hours`：保存所属类型的状态。

#### `TimeSpanParseResult::minutes`（字段）

```cpp
Int32 minutes = 0; ///< 分钟（0..59）
```

字段 `minutes`：保存所属类型的状态。

#### `TimeSpanParseResult::seconds`（字段）

```cpp
Int32 seconds = 0; ///< 秒（0..59）
```

字段 `seconds`：保存所属类型的状态。

#### `TimeSpanParseResult::fractionTicks`（字段）

```cpp
Int64 fractionTicks = 0; ///< 亚秒 tick（0..9,999,999）
```

字段 `fractionTicks`：保存所属类型的状态。

#### `TimeSpanParseResult::negative`（字段）

```cpp
bool negative = false; ///< 是否为负
```

字段 `negative`：保存所属类型的状态。

#### `MaxTimeSpanDays`（字段）

```cpp
inline constexpr Int64 MaxTimeSpanDays = 10675199
```

TimeSpan.MaxValue 对应的整天数（10675199.02:48:05.4775807）。

#### `IsTimeSpanSpace`（方法）

```cpp
inline bool IsTimeSpanSpace(char value) noexcept
```

TimeSpan 解析接受的空白字符。

- 参数 `value`：字符。
- 返回：是空白时为 true。
#### `SkipTimeSpanSpaces`（方法）

```cpp
inline void SkipTimeSpanSpaces(StringView text, SizeType& position) noexcept
```

跳过一串空白。

- 参数 `text`：输入。
- 参数 `position`：输入输出：当前位置。
#### `ReadUnsignedDigits`（方法）

```cpp
inline bool ReadUnsignedDigits(StringView text, SizeType& position, SizeType maxDigits, SizeType minDigits, UInt64& value) noexcept
```

读 minDigits..maxDigits 位十进制数到 UInt64。

- 参数 `text`：输入。
- 参数 `position`：输入输出：读取起点。
- 参数 `maxDigits`：最多读几位。
- 参数 `minDigits`：至少读几位。
- 参数 `value`：输出：读到的数值。
- 返回：读取成功时为 true。
#### `ParseTimeSpanGeneral`（方法）

```cpp
inline bool ParseTimeSpanGeneral(StringView text, bool strict, TimeSpanParseResult& result) noexcept
```

解析 `g` / `G` 标准格式。

- 参数 `text`：待解析文本。
- 参数 `strict`：true 按 `G` 的严格规则，false 按 `g`。
- 参数 `result`：输出：解析结果。
- 返回：成功时为 true。
- 说明：两条实测出来的 .NET 口径： `g` 的段数决定语义：2 段 = h:m，3 段 = h:m:s，4 段 = d:h:m:s。 但 3 段时若首段 ≥ 24，.NET 会改按 d:h:m 解释（`"99:00:00"` 得到 99 天 而不是 99 小时），这是历史行为，这里照抄。 `G` 要求天段存在、时/分/秒各两位、小数段至少一位； `g` 则允许 2 段、允许省略秒与小数。
#### `ParseTimeSpanCustom`（方法）

```cpp
inline bool ParseTimeSpanCustom(StringView text, StringView pattern, TimeSpanParseResult& result) noexcept
```

按自定义模式解析 TimeSpan。

- 参数 `text`：待解析文本。
- 参数 `pattern`：已展开的自定义模式。
- 参数 `result`：输出：解析结果。
- 返回：成功时为 true。
- 说明：TimeSpan 的自定义模式与 DateTime 差异很大，以下都按 .NET 实测实现： 只认小写 `d` / `h` / `m` / `s` / `f` / `F`； 单字符必须写成 `%d`；**任何未转义的字面量都非法**（`"hh:mm"` 直接失败，必须写 `"hh\:mm"`）；同一分量出现两次非法； `d` 最多 8 位、`h`/`m`/`s` 最多 2 位、`f`/`F` 最多 7 位； 不接受前后空白，也不接受负号（负号只能出现在标准格式里）。
#### `ParseTimeSpanExact`（方法）

```cpp
inline bool ParseTimeSpanExact(StringView text, StringView format, TimeSpanParseResult& result) noexcept
```

按自定义模式精确解析 TimeSpan。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串（调用方需先排除 `c` / `t` / `T` / `g` / `G`）。
- 参数 `result`：输出：解析结果。
- 返回：成功时为 true。
## ASL/Time/DurationFormat.h

#### `DurationFormat`（类型）

```cpp
class DurationFormat final {
```

时长格式化器。

#### `DurationFormat::DurationFormat`（方法）

```cpp
DurationFormat()
```

构造 `DurationFormat`：按参数初始化实例。

#### `DurationFormat::Format`（方法）

```cpp
static String Format(Int64 milliseconds)
```

格式化毫秒时长。

- 参数 `milliseconds`：毫秒数（可为负）。
- 返回：可读时长。
#### `DurationFormat::SimdCountByte`（方法）

```cpp
static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：命中字节数。
#### `DurationFormat::SimdIndexOfByte`（方法）

```cpp
static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：首次下标；未找到返回 InvalidIndex。
#### `DurationFormat::SimdCountEq`（方法）

```cpp
static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

统计两个字节数组相同位置相等的个数（SSE2 并行比较）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：相等位置的个数。
#### `DurationFormat::SimdEqual`（方法）

```cpp
static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：全部相等返回 true。
#### `DurationFormat::SimdXorFold`（方法）

```cpp
static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
```

按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：折叠得到的 64 位摘要。
## ASL/Time/HolidayRules.h

#### `HolidayRule`（类型）

```cpp
struct HolidayRule final {
```

一条联邦节假日规则：固定日期（Day > 0）或"某月第 N 个星期几"（Nth > 0）。

#### `HolidayRule::Name`（字段）

```cpp
const char* Name
```

字段 `Name`：保存所属类型的状态。

#### `HolidayRule::Month`（字段）

```cpp
Int32 Month
```

字段 `Month`：保存所属类型的状态。

#### `HolidayRule::Day`（字段）

```cpp
Int32 Day
```

字段 `Day`：保存所属类型的状态。

#### `HolidayRule::Weekday`（字段）

```cpp
DayOfWeek Weekday
```

字段 `Weekday`：保存所属类型的状态。

#### `HolidayRule::Nth`（字段）

```cpp
UInt32 Nth
```

字段 `Nth`：保存所属类型的状态。

#### `UsFederalRules`（字段）

```cpp
inline constexpr HolidayRule UsFederalRules[11] = { {"New Year's Day", 1, 1, DayOfWeek::Sunday, 0}, {"Birthday of Martin Luther King, Jr.", 1, 0, DayOfWeek::Monday, 3}, {"Washington's Birthday", 2, 0, DayOfWeek::Monday, 3}, {"Memorial Day", 5, 0, DayOfWeek::Monday, 5}, {"Juneteenth National Indep...
```

5 U.S.C. §6103(a) 的 11 条规则，按年内时间顺序排列。

#### `HolidayLastDayOfMonth`（方法）

```cpp
inline Int32 HolidayLastDayOfMonth(Int32 year, UInt32 month)
```

某月最后一日：借"下月 1 日减一天"取得，免得另写一套闰年判断。

- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 返回：该月的最后一日（28..31）。
#### `HolidayFirstWeekdayOfMonth`（方法）

```cpp
inline DateOnly HolidayFirstWeekdayOfMonth(Int32 year, UInt32 month, DayOfWeek weekday)
```

某月第一个指定星期几；用 DateOnly::Weekday() 求与 1 日的偏移。

- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 参数 `weekday`：目标星期几（0=Sunday，与 .NET 一致）。
- 返回：该月第一个目标星期几。
#### `HolidayNthWeekdayCore`（方法）

```cpp
inline DateOnly HolidayNthWeekdayCore(Int32 year, UInt32 month, DayOfWeek weekday, UInt32 nth)
```

第 n 个星期几的公共实现；n=5 按"最后一个"处理。

- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 参数 `weekday`：目标星期几。
- 参数 `nth`：序号（1..5，5 表示最后一个）。
- 返回：目标日期。
#### `HolidayRules`（类型）

```cpp
class HolidayRules final {
```

按成文法计算节假日日期的工具类；只产出日期，不碰工作日算术。

- 说明：与 BusinessCalendar 的分工：本类的 UsFederal 生成 Holiday 列表，调用方把 ObservedDate 交给 BusinessCalendar::AddHoliday，即可参与 IsBusinessDay / AddBusinessDays 的计算。这样"哪天放假"（法律事实）与"第 N 个工作日"（日历 运算）互不污染。
#### `HolidayRules::Holiday`（类型）

```cpp
struct Holiday final {
```

一个节日的两个日期：法定实际日期与联邦观测日。

- 说明：Date 是 §6103(a) 写明的日子；ObservedDate 是 §6103(b) 真正放假的日子。 工作日为周六/周日时两者相同，否则相差一天。例如 2026 年独立日： Date = 07-04（Sat），ObservedDate = 07-03（Fri）。
#### `HolidayRules::Holiday::Name`（字段）

```cpp
String Name
```

节日名称（与 §6103(a) 的措辞一致）。

#### `HolidayRules::Holiday::Date`（字段）

```cpp
DateOnly Date
```

法定实际日期。

#### `HolidayRules::Holiday::ObservedDate`（字段）

```cpp
DateOnly ObservedDate
```

联邦观测日（周末顺延后）。

#### `HolidayRules::UsFederal`（方法）

```cpp
static Collections::List<Holiday> UsFederal(Int32 year)
```

返回指定年份的全部 11 个美国联邦节假日（5 U.S.C. §6103(a)）。

- 参数 `year`：年份。
- 返回：按年内时间顺序排列的 11 项；每项都带实际日期与观测日。
- 说明：固定日期（元旦、Juneteenth、独立日、退伍军人节、圣诞）直接由 DateOnly 构造； 第 N 个星期几（MLK、华盛顿诞辰、阵亡将士纪念日、劳动节、哥伦布日、感恩节） 走 NthWeekdayOfMonth，其中"最后一个月一"用 nth=5 表达。 所有 Date 都落在 year 内；ObservedDate 因 §6103(b) 的顺延可能跨年 （例如元旦落在周六时观测日为前一年 12 月 31 日），这是法定规则本身的结果。 清单固定为现行的 11 项，不随年份裁剪（含 2021 年才加入的 Juneteenth）。
#### `HolidayRules::NthWeekdayOfMonth`（方法）

```cpp
static DateOnly NthWeekdayOfMonth(Int32 year, UInt32 month, DayOfWeek weekday, UInt32 nth)
```

某月第 n 个星期几；n=1..5，5 表示"最后一个"。

- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 参数 `weekday`：星期几（0=Sunday）。
- 参数 `nth`：序号（1..5）；5 表示最后一个。
- 返回：目标日期。
- 说明：nth=5 的语义选择：采用"最后一个"——该星期几出现 5 次时就是第 5 个， 只出现 4 次时取第 4 个。这与 API 注释"5 表示最后一个"一致，也让 NthWeekdayOfMonth(2026, 2, Monday, 5) 得到 02-23（2026 年 2 月只有 4 个周一，最后一个即 02-23）。§6103(a) 的"最后一个周一"规则直接依赖此语义。
#### `HolidayRules::LastWeekdayOfMonth`（方法）

```cpp
static DateOnly LastWeekdayOfMonth(Int32 year, UInt32 month, DayOfWeek weekday)
```

某月最后一个指定星期几。

- 参数 `year`：年。
- 参数 `month`：月（1..12）。
- 参数 `weekday`：星期几（0=Sunday）。
- 返回：目标日期。
- 说明：等价于 NthWeekdayOfMonth(year, month, weekday, 5)，是阵亡将士纪念日等 "最后一个周一"规则的便捷入口。
#### `HolidayRules::FederalObserved`（方法）

```cpp
static DateOnly FederalObserved(const DateOnly& date)
```

联邦观测规则（5 U.S.C. §6103(b)）：周六→前一个周五，周日→后一个周一，否则不变。

- 参数 `date`：法定实际日期。
- 返回：联邦观测日。
- 说明：只按星期几判断，不改月份以外的任何日历语义；AddDays 本身是纯日序号运算。 例：2026-07-04（Sat）→ 2026-07-03；2027-07-04（Sun）→ 2027-07-05； 2022-12-25（Sun）→ 2022-12-26。工作日日期保持原值。
#### `HolidayRules::IsUsFederalObserved`（方法）

```cpp
static bool IsUsFederalObserved(Int32 year, const DateOnly& date, String& name)
```

便捷判定：date 是否为 year 年的某个联邦"观测节假日"。

- 参数 `year`：年。
- 参数 `date`：待判定日期。
- 参数 `name`：命中时写入节日名称；未命中时不修改。
- 返回：命中时 true。
- 说明：刻意只比对 ObservedDate——那是联邦雇员真正休假的日子。以 2026 年独立日 为例，07-03 命中返回 true，而 07-04（法定日期、周六）不命中；需要按实际 日期查表时请直接使用 UsFederal 返回的 Holiday::Date。
## ASL/Time/Iso8601Duration.h

#### `CalendarDuration`（类型）

```cpp
struct CalendarDuration final {
```

日历时长：年月周日按日历运算，时分秒按固定 tick 累加。

#### `CalendarDuration::Years`（字段）

```cpp
Int32 Years
```

字段 `Years`：保存所属类型的状态。

#### `CalendarDuration::Months`（字段）

```cpp
Int32 Months
```

字段 `Months`：保存所属类型的状态。

#### `CalendarDuration::Weeks`（字段）

```cpp
Int32 Weeks
```

字段 `Weeks`：保存所属类型的状态。

#### `CalendarDuration::Days`（字段）

```cpp
Int32 Days
```

字段 `Days`：保存所属类型的状态。

#### `CalendarDuration::Zero`（方法）

```cpp
TimeSpan Time = TimeSpan::Zero()
```

函数 `Zero`：按参数完成对应操作。

- 返回：操作结果。
#### `CalendarDuration::Negative`（字段）

```cpp
bool Negative = false
```

字段 `Negative`：保存所属类型的状态。

#### `CalendarDuration::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `Iso8601Duration`（类型）

```cpp
class Iso8601Duration final {
```

ISO 8601 时长文本 ↔ 日历分量 ↔ 日历加法。

#### `Iso8601Duration::TryParse`（方法）

```cpp
static bool TryParse(StringView text, CalendarDuration& out) noexcept
```

解析时长文本；失败返回 false 并复位 out。

#### `Iso8601Duration::Parse`（方法）

```cpp
static CalendarDuration Parse(StringView text)
```

解析时长文本；格式错误抛 FormatException。

#### `Iso8601Duration::ToString`（方法）

```cpp
static String ToString(const CalendarDuration& value)
```

规范化为 ISO 8601 文本。

#### `Iso8601Duration::AddTo`（方法）

```cpp
static DateTime AddTo(const DateTime& base, const CalendarDuration& value) noexcept
```

把日历时长加到 DateTime（先年月、再周日、最后固定时长）。

#### `Iso8601Duration::AddTo`（方法）

```cpp
static DateOnly AddTo(const DateOnly& base, const CalendarDuration& value) noexcept
```

把日历时长加到 DateOnly（忽略时分秒）。

#### `Iso8601Duration::FixedTime`（方法）

```cpp
static TimeSpan FixedTime(const CalendarDuration& value) noexcept
```

固定时长部分（不含年月周日）。

## ASL/Time/TimeIntervalIndex.h

#### `TimeIntervalIndex`（类型）

```cpp
class TimeIntervalIndex final {
```

类型 `TimeIntervalIndex`：职责与用法见下列公开成员。

#### `TimeIntervalIndex::TimeType`（别名）

```cpp
using TimeType = Time
```

别名 `TimeType`：等价于声明中的目标类型。

#### `TimeIntervalIndex::ValueType`（别名）

```cpp
using ValueType = Value
```

别名 `ValueType`：等价于声明中的目标类型。

#### `TimeIntervalIndex::Id`（别名）

```cpp
using Id = UInt64
```

别名 `Id`：等价于声明中的目标类型。

#### `TimeIntervalIndex::Interval`（类型）

```cpp
struct Interval {
```

类型 `Interval`：职责与用法见下列公开成员。

#### `TimeIntervalIndex::Interval::IdValue`（字段）

```cpp
Id IdValue
```

字段 `IdValue`：保存所属类型的状态。

#### `TimeIntervalIndex::Interval::ValueData`（字段）

```cpp
Value ValueData
```

字段 `ValueData`：保存所属类型的状态。

#### `TimeIntervalIndex::Interval::GetId`（方法）

```cpp
constexpr Id GetId() const noexcept
```

函数 `GetId`：按参数完成对应操作。

- 返回：操作结果。
#### `TimeIntervalIndex::Entry`（别名）

```cpp
using Entry = Interval
```

别名 `Entry`：等价于声明中的目标类型。

#### `TimeIntervalIndex::TimeIntervalIndex`（方法）

```cpp
TimeIntervalIndex()
```

构造 `TimeIntervalIndex`：按参数初始化实例。

#### `TimeIntervalIndex::TimeIntervalIndex`（方法）

```cpp
TimeIntervalIndex(const TimeIntervalIndex&)
```

构造 `TimeIntervalIndex`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TimeIntervalIndex&`。
#### `TimeIntervalIndex::operator`（方法）

```cpp
TimeIntervalIndex& operator=(const TimeIntervalIndex&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const TimeIntervalIndex&`。
- 返回：操作结果。
#### `TimeIntervalIndex::TimeIntervalIndex`（方法）

```cpp
TimeIntervalIndex(TimeIntervalIndex&&) noexcept
```

构造 `TimeIntervalIndex`：按参数初始化实例。

- 参数 `arg1`：输入参数 `TimeIntervalIndex&&`。
#### `TimeIntervalIndex::operator`（方法）

```cpp
TimeIntervalIndex& operator=(TimeIntervalIndex&&) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `TimeIntervalIndex&&`。
- 返回：操作结果。
#### `TimeIntervalIndex::Add`（方法）

```cpp
Id Add(const Time& start, const Time& end, const Value& value)
```

函数 `Add`：按参数完成对应操作。

- 参数 `start`：输入参数 `start`。
- 参数 `end`：输入参数 `end`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `TimeIntervalIndex::Add`（方法）

```cpp
Id Add(const Time& start, const Time& end, Value&& value)
```

函数 `Add`：按参数完成对应操作。

- 参数 `start`：输入参数 `start`。
- 参数 `end`：输入参数 `end`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `TimeIntervalIndex::Add`（方法）

```cpp
std::enable_if_t<std::is_default_constructible_v<V>, Id> Add(const Time& start, const Time& end)
```

插入区间并用默认构造的 Value 作为负载（仅当 Value 可默认构造）。

- 参数 `start`：区间起点（含）。
- 参数 `end`：区间终点（不含）；不满足 start < end 时返回 0。
- 返回：新区间 Id；非法区间返回 0。
#### `TimeIntervalIndex::Remove`（方法）

```cpp
bool Remove(Id id)
```

函数 `Remove`：按参数完成对应操作。

- 参数 `id`：输入参数 `id`。
- 返回：操作结果。
#### `TimeIntervalIndex::QueryPoint`（方法）

```cpp
Collections::List<Interval> QueryPoint(const Time& point) const
```

函数 `QueryPoint`：按参数完成对应操作。

- 参数 `point`：输入参数 `point`。
- 返回：操作结果。
#### `TimeIntervalIndex::QueryRange`（方法）

```cpp
Collections::List<Interval> QueryRange(const Time& start, const Time& end) const
```

函数 `QueryRange`：按参数完成对应操作。

- 参数 `start`：输入参数 `start`。
- 参数 `end`：输入参数 `end`。
- 返回：操作结果。
#### `TimeIntervalIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `TimeIntervalIndex::Count`（方法）

```cpp
SizeType Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `TimeIntervalIndex::Contains`（方法）

```cpp
bool Contains(Id id) const noexcept
```

函数 `Contains`：按参数完成对应操作。

- 参数 `id`：输入参数 `id`。
- 返回：操作结果。
## ASL/Time/TimeProvider.h

#### `TimeProvider`（类型）

```cpp
class TimeProvider {
```

类型 `TimeProvider`：职责与用法见下列公开成员。

#### `TimeProvider::TimerCallback`（别名）

```cpp
using TimerCallback = Delegate<void()>
```

回调形式与 Timers::Timer 一致

#### `TimeProvider::~TimeProvider`（方法）

```cpp
virtual ~TimeProvider()
```

提供 `~TimeProvider` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeProvider::System`（方法）

```cpp
static TimeProvider& System() noexcept
```

系统时间源（进程内单例）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeProvider::GetUtcNow`（方法）

```cpp
virtual DateTime GetUtcNow() const
```

当前 UTC 时间

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeProvider::GetTimestamp`（方法）

```cpp
virtual Int64 GetTimestamp() const
```

单调计数（单位：tick，100 ns）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeProvider::TimestampFrequency`（方法）

```cpp
virtual Int64 TimestampFrequency() const noexcept
```

每秒多少个计数单位

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeProvider::GetElapsedTime`（方法）

```cpp
TimeSpan GetElapsedTime(Int64 startingTimestamp, Int64 endingTimestamp) const noexcept
```

从时间戳算经过的时长

- 参数 `startingTimestamp`：其类型与用途由方法签名决定。
- 参数 `endingTimestamp`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeProvider::CreateTimer`（方法）

```cpp
virtual Memory::UniquePointer<Timers::ITimer> CreateTimer(TimerCallback callback, TimeSpan dueTime, TimeSpan period)
```

建一个定时器；dueTime 为负表示"永不触发"，period 为负表示"只触发一次"

#### `FakeTimeProvider`（类型）

```cpp
class FakeTimeProvider final : public TimeProvider {
```

类型 `FakeTimeProvider`：职责与用法见下列公开成员。

#### `FakeTimeProvider::FakeTimeProvider`（方法）

```cpp
FakeTimeProvider()
```

默认起点：2000-01-01T00:00:00Z（与 .NET 的 FakeTimeProvider 一致）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::FakeTimeProvider`（方法）

```cpp
explicit FakeTimeProvider(DateTime startUtc)
```

提供 `FakeTimeProvider` 相关的功能；具体语义见实现。

- 参数 `startUtc`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::GetUtcNow`（方法）

```cpp
DateTime GetUtcNow() const override
```

获取 `GetUtcNow` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `FakeTimeProvider::GetTimestamp`（方法）

```cpp
Int64 GetTimestamp() const override
```

获取 `GetTimestamp` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `FakeTimeProvider::TimestampFrequency`（方法）

```cpp
Int64 TimestampFrequency() const noexcept override
```

提供 `TimestampFrequency` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::CreateTimer`（方法）

```cpp
Memory::UniquePointer<Timers::ITimer> CreateTimer(TimerCallback callback, TimeSpan dueTime, TimeSpan period) override
```

函数 `CreateTimer`：按参数完成对应操作。

- 参数 `callback`：输入参数 `callback`。
- 参数 `dueTime`：输入参数 `dueTime`。
- 参数 `period`：输入参数 `period`。
- 返回：操作结果。
#### `FakeTimeProvider::SetUtcNow`（方法）

```cpp
void SetUtcNow(DateTime value)
```

直接改时间（不触发定时器）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::Advance`（方法）

```cpp
void Advance(TimeSpan delta)
```

推进时钟，并按到期顺序触发其间到点的定时器

- 参数 `delta`：增量；正负号表示方向。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::ActiveTimerCount`（方法）

```cpp
SizeType ActiveTimerCount() const noexcept
```

当前挂着的（未被销毁、未暂停的）定时器数量

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::RegisterTimer`（方法）

```cpp
void RegisterTimer(void* timer) noexcept
```

内部使用：定时器登记 / 注销

- 参数 `timer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::UnregisterTimer`（方法）

```cpp
void UnregisterTimer(void* timer) noexcept
```

提供 `UnregisterTimer` 相关的功能；具体语义见实现。

- 参数 `timer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimeProvider::TimerState`（类型）

```cpp
struct TimerState {
```

类型 `TimerState`：职责与用法见下列公开成员。

#### `FakeTimeProvider::TimerState::dueAt`（字段）

```cpp
Int64 dueAt = 0; ///< 绝对 tick；负表示已暂停
```

字段 `dueAt`：保存所属类型的状态。

#### `FakeTimeProvider::TimerState::period`（字段）

```cpp
Int64 period = -1; ///< 周期 tick；负表示一次性
```

字段 `period`：保存所属类型的状态。

#### `FakeTimeProvider::TimerState::active`（字段）

```cpp
bool active = false
```

保存 `active` 的状态；类型与取值范围见声明。

#### `FakeTimeProvider::AdvanceTo`（方法）

```cpp
void AdvanceTo(Int64 targetTicks)
```

唤醒所有到期时间 <= target 的定时器

- 参数 `targetTicks`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimer`（类型）

```cpp
class FakeTimer final : public Timers::ITimer {
```

类型 `FakeTimer`：职责与用法见下列公开成员。

#### `FakeTimer::FakeTimer`（方法）

```cpp
FakeTimer(FakeTimeProvider* owner, TimeProvider::TimerCallback callback, TimeSpan dueTime, TimeSpan period)
```

构造 `FakeTimer`：按参数初始化实例。

- 参数 `owner`：输入参数 `owner`。
- 参数 `callback`：输入参数 `callback`。
- 参数 `dueTime`：输入参数 `dueTime`。
- 参数 `period`：输入参数 `period`。
#### `FakeTimer::~FakeTimer`（方法）

```cpp
~FakeTimer() override
```

提供 `~FakeTimer` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimer::FakeTimer`（方法）

```cpp
FakeTimer(const FakeTimer&)
```

构造 `FakeTimer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const FakeTimer&`。
#### `FakeTimer::operator`（方法）

```cpp
FakeTimer& operator=(const FakeTimer&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `FakeTimer::Change`（方法）

```cpp
bool Change(TimeSpan dueTime, TimeSpan period) override
```

提供 `Change` 相关的功能；具体语义见实现。

- 参数 `dueTime`：其类型与用途由方法签名决定。
- 参数 `period`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimer::Dispose`（方法）

```cpp
void Dispose() override
```

释放当前对象持有的资源；释放后对象不应再被使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimer::Id`（方法）

```cpp
UInt64 Id() const noexcept override
```

提供 `Id` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimer::State`（方法）

```cpp
const FakeTimeProvider::TimerState& State() const noexcept
```

当前状态（测试里可以直接看）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FakeTimer::Fire`（方法）

```cpp
void Fire()
```

由 provider 调用：真正触发一次并重排

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `System`（方法）

```cpp
inline TimeProvider& TimeProvider::System() noexcept
```

函数 `System`：按参数完成对应操作。

- 返回：操作结果。
#### `GetUtcNow`（方法）

```cpp
inline DateTime TimeProvider::GetUtcNow() const
```

函数 `GetUtcNow`：按参数完成对应操作。

- 返回：操作结果。
#### `GetTimestamp`（方法）

```cpp
inline Int64 TimeProvider::GetTimestamp() const
```

函数 `GetTimestamp`：按参数完成对应操作。

- 返回：操作结果。
#### `TimestampFrequency`（方法）

```cpp
inline Int64 TimeProvider::TimestampFrequency() const noexcept
```

函数 `TimestampFrequency`：按参数完成对应操作。

- 返回：操作结果。
#### `CreateTimer`（方法）

```cpp
inline Memory::UniquePointer<Timers::ITimer> TimeProvider::CreateTimer(TimerCallback callback, TimeSpan dueTime, TimeSpan period)
```

函数 `CreateTimer`：按参数完成对应操作。

- 参数 `callback`：输入参数 `callback`。
- 参数 `dueTime`：输入参数 `dueTime`。
- 参数 `period`：输入参数 `period`。
- 返回：操作结果。
#### `FakeTimeProvider`（方法）

```cpp
inline FakeTimeProvider::FakeTimeProvider() : FakeTimeProvider(DateTime::FromUnixTimeSeconds(946684800LL)) // 2000-01-01T00:00:00Z
```

函数 `FakeTimeProvider`：按参数完成对应操作。

- 返回：操作结果。
#### `FakeTimeProvider`（方法）

```cpp
inline FakeTimeProvider::FakeTimeProvider(DateTime startUtc) : nowTicks(startUtc.Ticks())
```

函数 `FakeTimeProvider`：按参数完成对应操作。

- 参数 `startUtc`：输入参数 `startUtc`。
- 返回：操作结果。
#### `GetUtcNow`（方法）

```cpp
inline DateTime FakeTimeProvider::GetUtcNow() const
```

函数 `GetUtcNow`：按参数完成对应操作。

- 返回：操作结果。
#### `GetTimestamp`（方法）

```cpp
inline Int64 FakeTimeProvider::GetTimestamp() const
```

函数 `GetTimestamp`：按参数完成对应操作。

- 返回：操作结果。
#### `TimestampFrequency`（方法）

```cpp
inline Int64 FakeTimeProvider::TimestampFrequency() const noexcept
```

函数 `TimestampFrequency`：按参数完成对应操作。

- 返回：操作结果。
#### `CreateTimer`（方法）

```cpp
inline Memory::UniquePointer<Timers::ITimer> FakeTimeProvider::CreateTimer(TimerCallback callback, TimeSpan dueTime, TimeSpan period)
```

函数 `CreateTimer`：按参数完成对应操作。

- 参数 `callback`：输入参数 `callback`。
- 参数 `dueTime`：输入参数 `dueTime`。
- 参数 `period`：输入参数 `period`。
- 返回：操作结果。
#### `SetUtcNow`（方法）

```cpp
inline void FakeTimeProvider::SetUtcNow(DateTime value)
```

函数 `SetUtcNow`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `Advance`（方法）

```cpp
inline void FakeTimeProvider::Advance(TimeSpan delta)
```

函数 `Advance`：按参数完成对应操作。

- 参数 `delta`：输入参数 `delta`。
- 返回：操作结果。
#### `AdvanceTo`（方法）

```cpp
inline void FakeTimeProvider::AdvanceTo(Int64 targetTicks)
```

函数 `AdvanceTo`：按参数完成对应操作。

- 参数 `targetTicks`：输入参数 `targetTicks`。
- 返回：操作结果。
#### `ActiveTimerCount`（方法）

```cpp
inline SizeType FakeTimeProvider::ActiveTimerCount() const noexcept
```

函数 `ActiveTimerCount`：按参数完成对应操作。

- 返回：操作结果。
#### `RegisterTimer`（方法）

```cpp
inline void FakeTimeProvider::RegisterTimer(void* timer) noexcept
```

函数 `RegisterTimer`：按参数完成对应操作。

- 参数 `timer`：输入参数 `timer`。
- 返回：操作结果。
#### `UnregisterTimer`（方法）

```cpp
inline void FakeTimeProvider::UnregisterTimer(void* timer) noexcept
```

函数 `UnregisterTimer`：按参数完成对应操作。

- 参数 `timer`：输入参数 `timer`。
- 返回：操作结果。
#### `FireDueTimers`（方法）

```cpp
inline void FakeTimeProvider::FireDueTimers(Int64 targetTicks)
```

函数 `FireDueTimers`：按参数完成对应操作。

- 参数 `targetTicks`：输入参数 `targetTicks`。
- 返回：操作结果。
#### `FakeTimer`（方法）

```cpp
inline FakeTimer::FakeTimer(FakeTimeProvider* owner, TimeProvider::TimerCallback timerCallback, TimeSpan dueTime, TimeSpan period) : provider(owner) , callback(std::move(timerCallback))
```

函数 `FakeTimer`：按参数完成对应操作。

- 参数 `owner`：输入参数 `owner`。
- 参数 `timerCallback`：输入参数 `timerCallback`。
- 参数 `dueTime`：输入参数 `dueTime`。
- 参数 `period`：输入参数 `period`。
- 返回：操作结果。
#### `~FakeTimer`（方法）

```cpp
inline FakeTimer::~FakeTimer()
```

函数 `~FakeTimer`：按参数完成对应操作。

- 返回：操作结果。
#### `Change`（方法）

```cpp
inline bool FakeTimer::Change(TimeSpan dueTime, TimeSpan period)
```

函数 `Change`：按参数完成对应操作。

- 参数 `dueTime`：输入参数 `dueTime`。
- 参数 `period`：输入参数 `period`。
- 返回：操作结果。
#### `Dispose`（方法）

```cpp
inline void FakeTimer::Dispose()
```

函数 `Dispose`：按参数完成对应操作。

- 返回：操作结果。
#### `Fire`（方法）

```cpp
inline void FakeTimer::Fire()
```

函数 `Fire`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Time/TimeSpan.h

#### `TimeSpan`（类型）

```cpp
class TimeSpan {
```

类型 `TimeSpan`：职责与用法见下列公开成员。

#### `TimeSpan::TicksPerMicrosecond`（字段）

```cpp
static constexpr Int64 TicksPerMicrosecond = 10
```

1 tick = 100 ns

#### `TimeSpan::TicksPerMillisecond`（字段）

```cpp
static constexpr Int64 TicksPerMillisecond = 10000
```

保存 `TicksPerMillisecond` 的状态；类型与取值范围见声明。

#### `TimeSpan::TicksPerSecond`（字段）

```cpp
static constexpr Int64 TicksPerSecond = 10000000
```

保存 `TicksPerSecond` 的状态；类型与取值范围见声明。

#### `TimeSpan::TicksPerMinute`（字段）

```cpp
static constexpr Int64 TicksPerMinute = 60 * TicksPerSecond
```

保存 `TicksPerMinute` 的状态；类型与取值范围见声明。

#### `TimeSpan::TicksPerHour`（字段）

```cpp
static constexpr Int64 TicksPerHour = 60 * TicksPerMinute
```

保存 `TicksPerHour` 的状态；类型与取值范围见声明。

#### `TimeSpan::TicksPerDay`（字段）

```cpp
static constexpr Int64 TicksPerDay = 24 * TicksPerHour
```

保存 `TicksPerDay` 的状态；类型与取值范围见声明。

#### `TimeSpan::TimeSpan`（方法）

```cpp
constexpr TimeSpan() noexcept : ticks(0)
```

提供 `TimeSpan` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::TimeSpan`（方法）

```cpp
explicit constexpr TimeSpan(Int64 tickCount) noexcept : ticks(tickCount)
```

提供 `TimeSpan` 相关的功能；具体语义见实现。

- 参数 `tickCount`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::FromTicks`（方法）

```cpp
static constexpr TimeSpan FromTicks(Int64 value) noexcept
```

从输入构造或解析出 `FromTicks` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::FromMicroseconds`（方法）

```cpp
static constexpr TimeSpan FromMicroseconds(Int64 value) noexcept
```

从输入构造或解析出 `FromMicroseconds` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::FromMilliseconds`（方法）

```cpp
static constexpr TimeSpan FromMilliseconds(Int64 value) noexcept
```

从输入构造或解析出 `FromMilliseconds` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::FromSeconds`（方法）

```cpp
static constexpr TimeSpan FromSeconds(Int64 value) noexcept
```

从输入构造或解析出 `FromSeconds` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::FromMinutes`（方法）

```cpp
static constexpr TimeSpan FromMinutes(Int64 value) noexcept
```

从输入构造或解析出 `FromMinutes` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::FromHours`（方法）

```cpp
static constexpr TimeSpan FromHours(Int64 value) noexcept
```

从输入构造或解析出 `FromHours` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::FromDays`（方法）

```cpp
static constexpr TimeSpan FromDays(Int64 value) noexcept
```

从输入构造或解析出 `FromDays` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Zero`（方法）

```cpp
static constexpr TimeSpan Zero() noexcept
```

提供 `Zero` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::MaxValue`（方法）

```cpp
static constexpr TimeSpan MaxValue() noexcept
```

提供 `MaxValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::MinValue`（方法）

```cpp
static constexpr TimeSpan MinValue() noexcept
```

提供 `MinValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Ticks`（方法）

```cpp
constexpr Int64 Ticks() const noexcept
```

提供 `Ticks` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::TotalDays`（方法）

```cpp
constexpr double TotalDays() const noexcept
```

提供 `TotalDays` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TimeSpan::TotalHours`（方法）

```cpp
constexpr double TotalHours() const noexcept
```

提供 `TotalHours` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TimeSpan::TotalMinutes`（方法）

```cpp
constexpr double TotalMinutes() const noexcept
```

提供 `TotalMinutes` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TimeSpan::TotalSeconds`（方法）

```cpp
constexpr double TotalSeconds() const noexcept
```

提供 `TotalSeconds` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TimeSpan::TotalMilliseconds`（方法）

```cpp
constexpr double TotalMilliseconds() const noexcept
```

提供 `TotalMilliseconds` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TimeSpan::TotalMicroseconds`（方法）

```cpp
constexpr double TotalMicroseconds() const noexcept
```

提供 `TotalMicroseconds` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TimeSpan::Days`（方法）

```cpp
constexpr int Days() const noexcept
```

提供 `Days` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Hours`（方法）

```cpp
constexpr int Hours() const noexcept
```

提供 `Hours` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Minutes`（方法）

```cpp
constexpr int Minutes() const noexcept
```

提供 `Minutes` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Seconds`（方法）

```cpp
constexpr int Seconds() const noexcept
```

提供 `Seconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Milliseconds`（方法）

```cpp
constexpr int Milliseconds() const noexcept
```

提供 `Milliseconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Microseconds`（方法）

```cpp
constexpr int Microseconds() const noexcept
```

提供 `Microseconds` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::IsZero`（方法）

```cpp
constexpr bool IsZero() const noexcept
```

判断 `IsZero` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TimeSpan::IsNegative`（方法）

```cpp
constexpr bool IsNegative() const noexcept
```

判断 `IsNegative` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TimeSpan::Duration`（方法）

```cpp
constexpr TimeSpan Duration() const noexcept
```

提供 `Duration` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::Negate`（方法）

```cpp
constexpr TimeSpan Negate() const noexcept
```

提供 `Negate` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TimeSpan::operator`（方法）

```cpp
constexpr TimeSpan operator+(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr TimeSpan operator-(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr TimeSpan operator-() const noexcept
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr TimeSpan& operator+=(const TimeSpan& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr TimeSpan& operator-=(const TimeSpan& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr TimeSpan operator*(Int64 factor) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `factor`：输入参数 `factor`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr TimeSpan operator/(Int64 divisor) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `divisor`：输入参数 `divisor`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr bool operator==(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr bool operator!=(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr bool operator<(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr bool operator<=(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr bool operator>(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::operator`（方法）

```cpp
constexpr bool operator>=(const TimeSpan& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `TimeSpan::Add`（方法）

```cpp
constexpr TimeSpan Add(const TimeSpan& other) const noexcept
```

相加（对应 `TimeSpan.Add`）。

- 参数 `other`：要加的时间间隔。
- 返回：和。
#### `TimeSpan::Subtract`（方法）

```cpp
constexpr TimeSpan Subtract(const TimeSpan& other) const noexcept
```

相减（对应 `TimeSpan.Subtract`）。

- 参数 `other`：要减的时间间隔。
- 返回：差。
#### `TimeSpan::Compare`（方法）

```cpp
static constexpr Int32 Compare(const TimeSpan& left, const TimeSpan& right) noexcept
```

比较（对应 `TimeSpan.Compare`）：-1 / 0 / 1。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 返回：比较结果。
#### `TimeSpan::CompareTo`（方法）

```cpp
constexpr Int32 CompareTo(const TimeSpan& other) const noexcept
```

与另一实例比较（对应 `TimeSpan.CompareTo`）。

- 参数 `other`：另一实例。
- 返回：-1 / 0 / 1。
#### `TimeSpan::Equals`（方法）

```cpp
constexpr bool Equals(const TimeSpan& other) const noexcept
```

值相等（对应 `TimeSpan.Equals`）。

- 参数 `other`：另一实例。
- 返回：相等时为 true。
#### `TimeSpan::GetHashCode`（方法）

```cpp
constexpr SizeType GetHashCode() const noexcept
```

哈希值（参与 Dictionary / HashSet 的键）。

- 返回：哈希值。
#### `TimeSpan::Multiply`（方法）

```cpp
constexpr TimeSpan Multiply(double factor) const noexcept
```

乘以系数（对应 `TimeSpan.Multiply`）。

- 参数 `factor`：系数。
- 返回：乘积。
#### `TimeSpan::Divide`（方法）

```cpp
constexpr TimeSpan Divide(double divisor) const noexcept
```

除以系数（对应 `TimeSpan.Divide`）。

- 参数 `divisor`：除数。
- 返回：商。
#### `TimeSpan::Divide`（方法）

```cpp
constexpr double Divide(const TimeSpan& other) const noexcept
```

两个时间间隔相除得到比值（对应 `TimeSpan.Divide(TimeSpan)`）。

- 参数 `other`：除数。
- 返回：比值。
#### `TimeSpan::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TimeSpan::TryParse`（方法）

```cpp
static bool TryParse(const char* data, SizeType length, TimeSpan& result) noexcept
```

解析时间间隔文本（指针 + 长度，零分配）。

- 参数 `data`：字符起始位置。
- 参数 `length`：字符数。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `TimeSpan::TryParse`（方法）

```cpp
static bool TryParse(StringView text, TimeSpan& result) noexcept
```

解析时间间隔文本（视图版，零拷贝）。

- 参数 `text`：时间间隔文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `TimeSpan::TryParse`（方法）

```cpp
static bool TryParse(const char* text, TimeSpan& result) noexcept
```

解析时间间隔文本（C 字符串版）。

- 参数 `text`：时间间隔文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `TimeSpan::TryParse`（方法）

```cpp
static bool TryParse(const String& text, TimeSpan& result) noexcept
```

解析时间间隔文本（String 版）。

- 参数 `text`：时间间隔文本。
- 参数 `result`：解析结果。
- 返回：成功时为 true。
#### `TimeSpan::Parse`（方法）

```cpp
static TimeSpan Parse(StringView text)
```

解析时间间隔文本，失败抛 `Runtime::FormatException`。

- 参数 `text`：时间间隔文本。
- 返回：解析结果。
#### `TimeSpan::Parse`（方法）

```cpp
static TimeSpan Parse(const char* text)
```

解析时间间隔文本，失败抛 `Runtime::FormatException`。

- 参数 `text`：时间间隔文本。
- 返回：解析结果。
#### `TimeSpan::Parse`（方法）

```cpp
static TimeSpan Parse(const String& text)
```

解析时间间隔文本，失败抛 `Runtime::FormatException`。

- 参数 `text`：时间间隔文本。
- 返回：解析结果。
#### `TimeSpan::ToString`（方法）

```cpp
String ToString(StringView format) const
```

按 .NET 标准/自定义格式串输出（详见 DateTimeFormat.h）。

- 参数 `format`：格式串："c" / "g" / "G"（标准），或 "d\\:hh\\:mm" 这类自定义模式。 空串等价于 "c"。
- 返回：格式化后的字符串。
#### `TimeSpan::TryFormat`（方法）

```cpp
bool TryFormat(Collections::Span<char> destination, SizeType& written, StringView format) const noexcept
```

把格式化结果写入调用方缓冲区；空间不足或格式串非法时返回 false。

- 参数 `destination`：目标字符视图。
- 参数 `written`：输出：实际写入字符数。
- 参数 `format`：格式串。
- 返回：成功时为 true。
#### `TimeSpan::TryParseExact`（方法）

```cpp
static bool TryParseExact(StringView text, StringView format, TimeSpan& out) noexcept
```

按格式串精确解析（对应 .NET 的 `TimeSpan.TryParseExact`）。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串，标准（c/t/T/g/G）或自定义模式。
- 参数 `out`：输出：解析结果（失败时不修改）。
- 返回：成功时为 true。
- 说明：`c` / `t` / `T` / 空串走宽松解析——.NET 的实现本身就是复用 `TimeSpan.Parse`，所以这里直接委托给 `TryParse(StringView, TimeSpan&)`， 两者的接受集天然一致（例如 `"05:04"` 也算合法，秒按 0 处理）。 `g` / `G` 与自定义模式则严格按格式串逐位匹配， 细节见 DateTimeParse.h 的 `ParseTimeSpanGeneral` / `ParseTimeSpanCustom`。
#### `TimeSpan::ParseExact`（方法）

```cpp
static TimeSpan ParseExact(StringView text, StringView format)
```

按格式串精确解析，失败抛 `Runtime::FormatException`。

- 参数 `text`：待解析文本。
- 参数 `format`：格式串。
- 返回：解析结果。
#### `Time::TimeSpan`（别名）

```cpp
using Time::TimeSpan
```

别名 `Time::TimeSpan`：等价于声明中的目标类型。

## Extension/Time/CronSchedule.h

#### `CronTime`（类型）

```cpp
struct CronTime {
```

一个本地时间点（不含秒、不含时区）。

#### `CronTime::Year`（字段）

```cpp
Int32 Year = 1970
```

年份（公历）。

#### `CronTime::Month`（字段）

```cpp
UInt32 Month = 1
```

月份 1..12。

#### `CronTime::Day`（字段）

```cpp
UInt32 Day = 1
```

日 1..31。

#### `CronTime::Hour`（字段）

```cpp
UInt32 Hour
```

小时 0..23。

#### `CronTime::Minute`（字段）

```cpp
UInt32 Minute
```

分钟 0..59。

#### `CronSchedule`（类型）

```cpp
class CronSchedule final {
```

标准 5 字段 cron 调度表达式。

#### `CronSchedule::CronSchedule`（方法）

```cpp
CronSchedule()
```

构造未初始化的调度（字段全空，Matches 恒为 false）。

#### `CronSchedule::TryParse`（方法）

```cpp
static bool TryParse(StringView expression, CronSchedule& result)
```

解析 5 字段 cron 表达式。

- 参数 `expression`：表达式文本。
- 参数 `result`：解析结果（成功时覆写）。
- 返回：合法时 true。
#### `CronSchedule::Matches`（方法）

```cpp
bool Matches(const CronTime& time) const noexcept
```

判断某个时间点是否符合调度。

- 参数 `time`：时间点（星期由本函数计算）。
- 返回：匹配时 true。
#### `CronSchedule::Next`（方法）

```cpp
bool Next(const CronTime& after, CronTime& result) const noexcept
```

求 after 之后（严格大于）的第一个匹配时间点。

- 参数 `after`：起点。
- 参数 `result`：下一个匹配时间点。
- 返回：找到时 true；表达式永不可能满足或超出上限时 false。
#### `CronSchedule::Weekday`（方法）

```cpp
static UInt32 Weekday(const CronTime& time) noexcept
```

查询某个日期的星期（0 = 周日）。

- 参数 `time`：时间点（只用年月日）。
- 返回：0..6。
#### `CronSchedule::Expression`（方法）

```cpp
const String& Expression() const noexcept
```

原始表达式文本。

- 返回：表达式。
## Extension/Time/RecurrenceRule.h

#### `RecurrenceFrequency`（类型）

```cpp
enum class RecurrenceFrequency : UInt8 {
```

重复频率。

#### `Daily`（枚举值）

```cpp
Daily
```

每天。

#### `Weekly`（枚举值）

```cpp
Weekly
```

每周。

#### `Monthly`（枚举值）

```cpp
Monthly
```

每月。

#### `Yearly`（枚举值）

```cpp
Yearly
```

每年。

#### `RecurrenceRule`（类型）

```cpp
class RecurrenceRule final {
```

iCalendar 重复规则（日期子集）。

#### `RecurrenceRule::RecurrenceRule`（方法）

```cpp
RecurrenceRule()
```

构造默认的每日规则。

#### `RecurrenceRule::TryParse`（方法）

```cpp
static bool TryParse(const String& text, RecurrenceRule& result)
```

解析 RRULE 文本。

- 参数 `text`：规则文本，可带 RRULE: 前缀。
- 参数 `result`：解析成功时写入规则。
- 返回：全部字段合法时 true；失败时不改动 result。
#### `RecurrenceRule::Occurrences`（方法）

```cpp
Collections::List<DateOnly> Occurrences( const DateOnly& start, SizeType maxResults = 1000) const
```

生成从 start 开始的发生日期。

- 参数 `start`：DTSTART（本身也是一个候选发生日）。
- 参数 `maxResults`：最多返回多少个结果。
- 返回：按日期升序的结果列表。
#### `RecurrenceRule::NextAfter`（方法）

```cpp
bool NextAfter(const DateOnly& after, DateOnly& next) const
```

求严格晚于 after 的下一个发生日。

- 参数 `after`：基准日期。
- 参数 `next`：找到时写入下一个发生日。
- 返回：存在时 true。
#### `RecurrenceRule::Frequency`（方法）

```cpp
RecurrenceFrequency Frequency() const noexcept
```

频率。

- 返回：频率。
#### `RecurrenceRule::Interval`（方法）

```cpp
UInt32 Interval() const noexcept
```

周期步长。

- 返回：步长。
#### `RecurrenceRule::Count`（方法）

```cpp
UInt32 Count() const noexcept
```

发生次数上限；0 表示不限。

- 返回：次数上限。
#### `RecurrenceRule::HasUntil`（方法）

```cpp
bool HasUntil() const noexcept
```

是否设置了 UNTIL。

- 返回：是时 true。
#### `RecurrenceRule::Until`（方法）

```cpp
DateOnly Until() const noexcept
```

UNTIL 日期。

- 返回：日期。
#### `RecurrenceRule::WeekStart`（方法）

```cpp
UInt8 WeekStart() const noexcept
```

周起始日（0=星期日）。

- 返回：星期索引。
#### `RecurrenceRule::ByDayCount`（方法）

```cpp
SizeType ByDayCount() const noexcept
```

BYDAY 条目数。

- 返回：数量。
#### `RecurrenceRule::ByMonthDayCount`（方法）

```cpp
SizeType ByMonthDayCount() const noexcept
```

BYMONTHDAY 条目数。

- 返回：数量。
#### `RecurrenceRule::ByMonthCount`（方法）

```cpp
SizeType ByMonthCount() const noexcept
```

BYMONTH 条目数。

- 返回：数量。
#### `RecurrenceRule::BySetPosCount`（方法）

```cpp
SizeType BySetPosCount() const noexcept
```

BYSETPOS 条目数。

- 返回：数量。
#### `RecurrenceRule::ExcludedDateCount`（方法）

```cpp
SizeType ExcludedDateCount() const noexcept
```

EXDATE 条目数。

- 返回：数量。
#### `RecurrenceRule::ToString`（方法）

```cpp
String ToString() const
```

规范化回写（固定字段顺序）。

- 返回：规则文本。