# ASL API 参考 · Data

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 51 |
| 类型 / 别名 | 132 |
| 方法 / 函数 | 813 |
| 字段 | 70 |
| 枚举值 | 78 |
| 符号总数 | 1093 |
| 已文档化 | 1093 |

## 头文件

- `ASL/Data/BinKernels.h`
- `ASL/Data/BucketStatsKernels.h`
- `ASL/Data/ChiSquareStats.h`
- `ASL/Data/ColumnAvgLite.h`
- `ASL/Data/ColumnFilter.h`
- `ASL/Data/ColumnMean.h`
- `ASL/Data/ColumnMinMax.h`
- `ASL/Data/ColumnPerfKernels.h`
- `ASL/Data/ColumnRankLite.h`
- `ASL/Data/ColumnScanKernels.h`
- `ASL/Data/ColumnStats.h`
- `ASL/Data/ColumnSumLite.h`
- `ASL/Data/ColumnVarLite.h`
- `ASL/Data/ContentDefinedChunking.h`
- `ASL/Data/CrossTabCount.h`
- `ASL/Data/Data.h`
- `ASL/Data/DataTable.h`
- `ASL/Data/DataValue.h`
- `ASL/Data/DatasetSplit.h`
- `ASL/Data/DeterministicShuffle.h`
- `ASL/Data/GroupIndices.h`
- `ASL/Data/HistogramBins.h`
- `ASL/Data/MaskRows.h`
- `ASL/Data/MaskText.h`
- `ASL/Data/MatrixStatsKernels.h`
- `ASL/Data/MatrixTransposeKernels.h`
- `ASL/Data/MostFrequent.h`
- `ASL/Data/MovingStats.h`
- `ASL/Data/OneHotEncoder.h`
- `ASL/Data/OutlierFilter.h`
- `ASL/Data/PropertyGraph.h`
- `ASL/Data/QueryBuilder.h`
- `ASL/Data/RankStats.h`
- `ASL/Data/RankTransform.h`
- `ASL/Data/ReservoirSampleKernels.h`
- `ASL/Data/RowCodecsKernels.h`
- `ASL/Data/RowMaskApply.h`
- `ASL/Data/RowMean.h`
- `ASL/Data/RowSum.h`
- `ASL/Data/RowWindow.h`
- `ASL/Data/SparseVectorOps.h`
- `ASL/Data/SqlParser.h`
- `ASL/Data/SqlTypes.h`
- `ASL/Data/TableColumnCount.h`
- `ASL/Data/TableDedup.h`
- `ASL/Data/TableFilterKernels.h`
- `ASL/Data/TableJoinOps.h`
- `ASL/Data/TableTranspose.h`
- `ASL/Data/VectorOpsKernels.h`
- `ASL/Data/ZScoreNorm.h`
- `ASL/Data/Common/DbCommon.h`

## ASL/Data/BinKernels.h

#### `BinKernels`（类型）

```cpp
class BinKernels final {
```

等宽分箱统计内核工具。

#### `BinKernels::BinKernels`（方法）

```cpp
BinKernels()
```

静态类，禁止实例化。

#### `BinKernels::EqualWidthBinIndex`（方法）

```cpp
static SizeType EqualWidthBinIndex(Int32 value, Int32 minimum, Int32 maximum, SizeType bins) noexcept
```

计算值所在的等宽桶下标。

- 参数 `value`：输入值。
- 参数 `minimum`：区间下界（含）。
- 参数 `maximum`：区间上界（含）。
- 参数 `bins`：桶数量。
- 返回：桶下标；越界或参数非法返回 InvalidIndex。
#### `BinKernels::Histogram`（方法）

```cpp
static SizeType Histogram(const Int32* data, SizeType count, Int32 minimum, Int32 maximum, SizeType bins, SizeType* output) noexcept
```

按等宽桶统计频数（越界值忽略）。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `minimum`：区间下界。
- 参数 `maximum`：区间上界。
- 参数 `bins`：桶数量。
- 参数 `output`：输出缓冲，长度至少 bins（先清零）。
- 返回：落入区间内的元素个数。
#### `BinKernels::Cumulative`（方法）

```cpp
static SizeType Cumulative(const SizeType* counts, SizeType bins, SizeType* output) noexcept
```

计算包含式前缀累计频数。

- 参数 `counts`：桶计数。
- 参数 `bins`：桶数量。
- 参数 `output`：输出前缀数组。
- 返回：输出桶数量。
#### `BinKernels::MostPopulated`（方法）

```cpp
static bool MostPopulated(const SizeType* counts, SizeType bins, SizeType& index) noexcept
```

找出计数最大的桶（并列取最小下标）。

- 参数 `counts`：桶计数。
- 参数 `bins`：桶数量。
- 参数 `index`：输出桶下标。
- 返回：存在非零计数返回 true。
#### `BinKernels::ZeroBins`（方法）

```cpp
static SizeType ZeroBins(SizeType* counts, SizeType bins) noexcept
```

清零桶计数数组。

- 参数 `counts`：计数数组。
- 参数 `bins`：桶数量。
- 返回：清零元素个数。
#### `BinKernels::BlMin`（方法）

```cpp
static Int32 BlMin(Int32 left, Int32 right) noexcept
```

无分支最小值（算术选择，适合不可预测数据）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较小者。
#### `BinKernels::BlMax`（方法）

```cpp
static Int32 BlMax(Int32 left, Int32 right) noexcept
```

无分支最大值（算术选择）。

- 参数 `left`：第一个整数。
- 参数 `right`：第二个整数。
- 返回：较大者。
#### `BinKernels::BlClamp`（方法）

```cpp
static Int32 BlClamp(Int32 value, Int32 lower, Int32 upper) noexcept
```

无分支区间钳位（lower 不大于 upper）。

- 参数 `value`：待钳位值。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：钳位结果。
#### `BinKernels::BlAbs`（方法）

```cpp
static Int32 BlAbs(Int32 value) noexcept
```

无分支绝对值（INT32_MIN 按位返回其本身）。

- 参数 `value`：输入整数。
- 返回：绝对值。
#### `BinKernels::BlSign`（方法）

```cpp
static Int32 BlSign(Int32 value) noexcept
```

无分支符号函数：负数 -1，零 0，正数 1。

- 参数 `value`：输入整数。
- 返回：符号值。
## ASL/Data/BucketStatsKernels.h

#### `BucketStatsKernels`（类型）

```cpp
class BucketStatsKernels final {
```

等宽分箱直方图与桶统计内核内核。

#### `BucketStatsKernels::BucketStatsKernels`（方法）

```cpp
BucketStatsKernels()
```

静态类，禁止实例化。

#### `BucketStatsKernels::Histogram`（方法）

```cpp
static bool Histogram(const Int32* data, SizeType length, Int32 low, Int32 high, SizeType* counts, SizeType bins)
```

按 [low,high) 等宽分箱统计。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `low`：下界（含）。
- 参数 `high`：上界（不含）。
- 参数 `counts`：输出计数数组。
- 参数 `bins`：桶数。
- 返回：参数合法返回 true，越界值被忽略。
#### `BucketStatsKernels::TopBucket`（方法）

```cpp
static SizeType TopBucket(const SizeType* counts, SizeType bins) noexcept
```

返回计数最大的桶下标（并列取靠前）。

- 参数 `counts`：计数数组。
- 参数 `bins`：桶数。
- 返回：桶下标，空数组返回 0。
#### `BucketStatsKernels::BucketMean`（方法）

```cpp
static double BucketMean(const SizeType* counts, SizeType bins, SizeType bin) noexcept
```

计算指定桶计数占全部样本的比例。

- 参数 `counts`：计数数组。
- 参数 `bins`：桶数。
- 参数 `bin`：目标桶。
- 返回：占比，总数或下标非法返回 0。
#### `BucketStatsKernels::LoHexDigit`（方法）

```cpp
static char LoHexDigit(UInt8 value) noexcept
```

查表取 4 位值的十六进制小写字符。

- 参数 `value`：低 4 位有效的值。
- 返回：对应十六进制字符。
#### `BucketStatsKernels::FromHexDigit`（方法）

```cpp
static UInt8 FromHexDigit(char value) noexcept
```

十六进制字符转 4 位值；非法字符返回 255。

- 参数 `value`：十六进制字符。
- 返回：0 到 15 的值或 255。
#### `BucketStatsKernels::DecimalDigits`（方法）

```cpp
static SizeType DecimalDigits(UInt64 value) noexcept
```

分支友好的十进制位数计算（按 10 的幂二分）。

- 参数 `value`：无符号整数。
- 返回：十进制位数，0 返回 1。
#### `BucketStatsKernels::WriteDecimal`（方法）

```cpp
static SizeType WriteDecimal(UInt64 value, char* output, SizeType capacity) noexcept
```

把无符号整数写成十进制字节序列（不写结尾空字符）。

- 参数 `value`：无符号整数。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：缓冲区容量。
- 返回：实际写入字符数；容量不足返回 0。
#### `BucketStatsKernels::ParseDecimalPrefix`（方法）

```cpp
static SizeType ParseDecimalPrefix(const char* text, SizeType length, UInt64& value) noexcept
```

解析十进制数字前缀，遇到非数字停止。

- 参数 `text`：输入文本。
- 参数 `length`：输入长度。
- 参数 `value`：输出数值。
- 返回：消费的字符数。
## ASL/Data/ChiSquareStats.h

#### `ChiSquareStats`（类型）

```cpp
class ChiSquareStats final {
```

卡方拟合优度统计量工具内核。

#### `ChiSquareStats::ChiSquareStats`（方法）

```cpp
ChiSquareStats()
```

静态类，禁止实例化。

#### `ChiSquareStats::Statistic`（方法）

```cpp
static bool Statistic(const SizeType* observed, const double* expected, SizeType count, double& chi2)
```

计算 Σ(O-E)²/E。

- 参数 `observed`：观测频数数组。
- 参数 `expected`：期望频数数组。
- 参数 `count`：类别数。
- 参数 `chi2`：输出卡方统计量。
- 返回：期望值全为正返回 true。
#### `ChiSquareStats::UniformExpected`（方法）

```cpp
static double UniformExpected(const SizeType* observed, SizeType count) noexcept
```

计算均匀分布下的期望频数（总和为 0 时返回 0）。

- 参数 `observed`：观测频数。
- 参数 `count`：类别数。
- 返回：期望频数。
#### `ChiSquareStats::DegreesOfFreedom`（方法）

```cpp
static SizeType DegreesOfFreedom(SizeType count) noexcept
```

计算卡方自由度（count-1）。

- 参数 `count`：类别数。
- 返回：自由度。
## ASL/Data/ColumnAvgLite.h

#### `ColumnAvgLite`（类型）

```cpp
class ColumnAvgLite final {
```

列均值工具。

#### `ColumnAvgLite::ColumnAvgLite`（方法）

```cpp
ColumnAvgLite()
```

静态类，禁止实例化。

#### `ColumnAvgLite::Compute`（方法）

```cpp
static double Compute(const double* values, SizeType length) noexcept
```

在一维列上计算列均值（单遍或两遍扫描）。

- 参数 `values`：输入列数组。
- 参数 `length`：元素个数。
- 返回：计算结果；空列返回 0。
#### `ColumnAvgLite::ComputeStrided`（方法）

```cpp
static double ComputeStrided(const double* values, SizeType length, SizeType stride) noexcept
```

按给定步长抽取列元素后计算列均值。

- 参数 `values`：矩阵首地址。
- 参数 `length`：行数。
- 参数 `stride`：行步长，须大于 0。
- 返回：计算结果。
#### `ColumnAvgLite::MaxIndex`（方法）

```cpp
static Int32 MaxIndex(const double* values, SizeType length) noexcept
```

返回最大值下标；空列返回 -1。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 返回：最大值下标。
#### `ColumnAvgLite::ApplyClamp`（方法）

```cpp
static void ApplyClamp(double* values, SizeType length, double lower, double upper) noexcept
```

原地钳位列值到指定区间。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：无返回值。
## ASL/Data/ColumnFilter.h

#### `ColumnFilter`（类型）

```cpp
class ColumnFilter final {
```

定界行指定列提取工具。

#### `ColumnFilter::ColumnFilter`（方法）

```cpp
ColumnFilter()
```

静态类，禁止实例化。

#### `ColumnFilter::Apply`（方法）

```cpp
static bool Apply(StringView line, char delimiter, SizeType column, String& output)
```

从单行定界文本中提取 0 起算的第 column 列。

- 参数 `line`：输入行文本。
- 参数 `delimiter`：列分隔符。
- 参数 `column`：列下标（从 0 开始）。
- 参数 `output`：输出列文本（先清空）。
- 返回：列存在返回 true。
## ASL/Data/ColumnMean.h

#### `ColumnMean`（类型）

```cpp
class ColumnMean final {
```

矩阵列均值工具。

#### `ColumnMean::ColumnMean`（方法）

```cpp
ColumnMean()
```

静态类，禁止实例化。

#### `ColumnMean::Compute`（方法）

```cpp
static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* means)
```

计算行主序矩阵每一列的整数均值（向零截断）。

- 参数 `matrix`：行主序矩阵数据。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `means`：输出每列均值数组，长度至少为 cols。
- 返回：输出的列数；rows 为 0 时返回 0。
#### `ColumnMean::ExtractBits`（方法）

```cpp
static UInt64 ExtractBits(UInt64 value, SizeType offset, SizeType width) noexcept
```

从 64 位字中提取任意位段；width 为 0 返回 0。

- 参数 `value`：源字。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：提取的位段值。
#### `ColumnMean::InsertBits`（方法）

```cpp
static UInt64 InsertBits(UInt64 target, UInt64 field, SizeType offset, SizeType width) noexcept
```

把位段写入目标字的指定位置（先清零再写入）。

- 参数 `target`：目标字。
- 参数 `field`：待写入位段。
- 参数 `offset`：起始位。
- 参数 `width`：位宽。
- 返回：更新后的字。
#### `ColumnMean::BitLength`（方法）

```cpp
static SizeType BitLength(UInt64 value) noexcept
```

整数最高置位位置加一（0 返回 0）。

- 参数 `value`：输入无符号整数。
- 返回：有效二进制位数。
#### `ColumnMean::RoundUpPow2`（方法）

```cpp
static UInt64 RoundUpPow2(UInt64 value) noexcept
```

向上取整到 2 的幂（不超过 2 的 63 次方）。

- 参数 `value`：输入整数。
- 返回：不小于输入的最小 2 的幂。
#### `ColumnMean::AlignDown`（方法）

```cpp
static UInt64 AlignDown(UInt64 value, UInt64 alignment) noexcept
```

按 2 的幂对齐向下取整；alignment 非 2 的幂时退化为加法取模。

- 参数 `value`：输入值。
- 参数 `alignment`：对齐粒度。
- 返回：对齐后的值。
## ASL/Data/ColumnMinMax.h

#### `ColumnMinMax`（类型）

```cpp
class ColumnMinMax final {
```

矩阵列极值工具。

#### `ColumnMinMax::ColumnMinMax`（方法）

```cpp
ColumnMinMax()
```

静态类，禁止实例化。

#### `ColumnMinMax::Compute`（方法）

```cpp
static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* mins, Int32* maxs)
```

计算行主序矩阵每一列的最小值与最大值。

- 参数 `matrix`：行主序矩阵数据。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `mins`：输出每列最小值数组。
- 参数 `maxs`：输出每列最大值数组。
- 返回：输出的列数；行数或列数为 0 返回 0。
#### `ColumnMinMax::HammingDistance`（方法）

```cpp
static SizeType HammingDistance(UInt64 left, UInt64 right) noexcept
```

两个 64 位字的汉明距离（SWAR 位计数）。

- 参数 `left`：左侧字。
- 参数 `right`：右侧字。
- 返回：不同位的个数。
#### `ColumnMinMax::JaccardBits`（方法）

```cpp
static double JaccardBits(UInt64 left, UInt64 right) noexcept
```

两个位集的 Jaccard 相似度（交集除以并集）。

- 参数 `left`：左侧位集。
- 参数 `right`：右侧位集。
- 返回：0 到 1 的相似度。
#### `ColumnMinMax::BoundedLevenshteinLite`（方法）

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
#### `ColumnMinMax::ApproxSimilarity`（方法）

```cpp
static double ApproxSimilarity(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

基于字节直方图的近似相似度（允许精度损失，线性时间）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：0 到 1 的相似度。
#### `ColumnMinMax::CommonPrefixLength`（方法）

```cpp
static SizeType CommonPrefixLength(const char* first, SizeType firstLength, const char* second, SizeType secondLength) noexcept
```

公共前缀长度（每次比较 8 字节块的快速路径）。

- 参数 `first`：第一串。
- 参数 `firstLength`：第一串长度。
- 参数 `second`：第二串。
- 参数 `secondLength`：第二串长度。
- 返回：公共前缀字符数。
## ASL/Data/ColumnPerfKernels.h

#### `ColumnPerfKernels`（类型）

```cpp
class ColumnPerfKernels final {
```

列统计与窗口聚合内核。

#### `ColumnPerfKernels::ColumnPerfKernels`（方法）

```cpp
ColumnPerfKernels()
```

静态类，禁止实例化。

#### `ColumnPerfKernels::ColumnPerfKernelsSlidingSum`（方法）

```cpp
static void ColumnPerfKernelsSlidingSum(const double* src, SizeType length, SizeType window, double* dst) noexcept
```

定长滑动窗口和（运行累加器 O(n)，对比逐窗重算 O(n·w)）。

- 参数 `src`：输入数组。
- 参数 `length`：数组长度。
- 参数 `window`：窗口宽度。
- 参数 `dst`：输出数组。
- 返回：无。
#### `ColumnPerfKernels::ColumnPerfKernelsCountAsciiClasses`（方法）

```cpp
static void ColumnPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
#### `ColumnPerfKernels::ColumnPerfKernelsHash64`（方法）

```cpp
static UInt64 ColumnPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/Data/ColumnRankLite.h

#### `ColumnRankLite`（类型）

```cpp
class ColumnRankLite final {
```

列秩变换工具。

#### `ColumnRankLite::ColumnRankLite`（方法）

```cpp
ColumnRankLite()
```

静态类，禁止实例化。

#### `ColumnRankLite::Compute`（方法）

```cpp
static double Compute(const double* values, SizeType length) noexcept
```

在一维列上计算列秩变换（单遍或两遍扫描）。

- 参数 `values`：输入列数组。
- 参数 `length`：元素个数。
- 返回：计算结果；空列返回 0。
#### `ColumnRankLite::ComputeStrided`（方法）

```cpp
static double ComputeStrided(const double* values, SizeType length, SizeType stride) noexcept
```

按给定步长抽取列元素后计算列秩变换。

- 参数 `values`：矩阵首地址。
- 参数 `length`：行数。
- 参数 `stride`：行步长，须大于 0。
- 返回：计算结果。
#### `ColumnRankLite::MaxIndex`（方法）

```cpp
static Int32 MaxIndex(const double* values, SizeType length) noexcept
```

返回最大值下标；空列返回 -1。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 返回：最大值下标。
#### `ColumnRankLite::ApplyClamp`（方法）

```cpp
static void ApplyClamp(double* values, SizeType length, double lower, double upper) noexcept
```

原地钳位列值到指定区间。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：无返回值。
## ASL/Data/ColumnScanKernels.h

#### `ColumnScanKernels`（类型）

```cpp
class ColumnScanKernels final {
```

行优先表格列扫描统计内核内核。

#### `ColumnScanKernels::ColumnScanKernels`（方法）

```cpp
ColumnScanKernels()
```

静态类，禁止实例化。

#### `ColumnScanKernels::SumColumn`（方法）

```cpp
static Int64 SumColumn(const Int32* table, SizeType rows, SizeType cols, SizeType column) noexcept
```

对指定列求和。

- 参数 `table`：行优先矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `column`：目标列。
- 返回：列和，列越界返回 0。
#### `ColumnScanKernels::MinMaxColumn`（方法）

```cpp
static bool MinMaxColumn(const Int32* table, SizeType rows, SizeType cols, SizeType column, Int32& minValue, Int32& maxValue) noexcept
```

求指定列最小与最大值。

- 参数 `table`：行优先矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `column`：目标列。
- 参数 `minValue`：输出最小值。
- 参数 `maxValue`：输出最大值。
- 返回：列有效且非空返回 true。
#### `ColumnScanKernels::CountEqual`（方法）

```cpp
static SizeType CountEqual(const Int32* table, SizeType rows, SizeType cols, SizeType column, Int32 target) noexcept
```

统计指定列等于目标值的行数。

- 参数 `table`：行优先矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `column`：目标列。
- 参数 `target`：目标值。
- 返回：命中行数。
## ASL/Data/ColumnStats.h

#### `ColumnStatsSummary`（类型）

```cpp
struct ColumnStatsSummary {
```

整数列统计摘要。

#### `ColumnStatsSummary::Count`（字段）

```cpp
SizeType Count
```

有效样本数。

#### `ColumnStatsSummary::Min`（字段）

```cpp
Int64 Min
```

最小值。

#### `ColumnStatsSummary::Max`（字段）

```cpp
Int64 Max
```

最大值。

#### `ColumnStatsSummary::Sum`（字段）

```cpp
Int64 Sum
```

总和。

#### `ColumnStatsSummary::Mean`（字段）

```cpp
Float64 Mean = 0.0
```

算术平均。

#### `ColumnStats`（类型）

```cpp
class ColumnStats final {
```

整数列统计计算工具。

#### `ColumnStats::ColumnStats`（方法）

```cpp
ColumnStats()
```

静态类，禁止实例化。

#### `ColumnStats::Compute`（方法）

```cpp
static ColumnStatsSummary Compute(const Int64* data, SizeType count) noexcept
```

计算整数列统计摘要。

- 参数 `data`：整数数组。
- 参数 `count`：元素个数。
- 返回：统计摘要；空输入各字段为 0。
#### `ColumnStats::Mix64`（方法）

```cpp
static UInt64 Mix64(UInt64 value) noexcept
```

Murmur3 64 位雪崩混合（无分支、无随机访问）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `ColumnStats::Mix32`（方法）

```cpp
static UInt64 Mix32(UInt32 value) noexcept
```

32 位整数扩位混合（低位分辨率友好）。

- 参数 `value`：输入整数。
- 返回：混合后的 64 位值。
#### `ColumnStats::CombineHash`（方法）

```cpp
static UInt64 CombineHash(UInt64 seed, UInt64 value) noexcept
```

顺序敏感哈希组合（黄金比例混合）。

- 参数 `seed`：已有哈希。
- 参数 `value`：待混入的值。
- 返回：组合后的哈希。
#### `ColumnStats::HashBytesLite`（方法）

```cpp
static UInt64 HashBytesLite(const UInt8* data, SizeType length, UInt64 seed = 0) noexcept
```

短字节序列快速非密码学指纹（FNV-1a + 末尾雪崩）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `seed`：可选种子。
- 返回：64 位指纹；空输入返回种子混合值。
#### `ColumnStats::HashStringLite`（方法）

```cpp
static UInt64 HashStringLite(const char* text) noexcept
```

以空字符结尾字符串的快速指纹。

- 参数 `text`：输入 C 字符串，可为 nullptr。
- 返回：64 位指纹。
## ASL/Data/ColumnSumLite.h

#### `ColumnSumLite`（类型）

```cpp
class ColumnSumLite final {
```

列求和工具。

#### `ColumnSumLite::ColumnSumLite`（方法）

```cpp
ColumnSumLite()
```

静态类，禁止实例化。

#### `ColumnSumLite::Compute`（方法）

```cpp
static double Compute(const double* values, SizeType length) noexcept
```

在一维列上计算列求和（单遍或两遍扫描）。

- 参数 `values`：输入列数组。
- 参数 `length`：元素个数。
- 返回：计算结果；空列返回 0。
#### `ColumnSumLite::ComputeStrided`（方法）

```cpp
static double ComputeStrided(const double* values, SizeType length, SizeType stride) noexcept
```

按给定步长抽取列元素后计算列求和。

- 参数 `values`：矩阵首地址。
- 参数 `length`：行数。
- 参数 `stride`：行步长，须大于 0。
- 返回：计算结果。
#### `ColumnSumLite::MaxIndex`（方法）

```cpp
static Int32 MaxIndex(const double* values, SizeType length) noexcept
```

返回最大值下标；空列返回 -1。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 返回：最大值下标。
#### `ColumnSumLite::ApplyClamp`（方法）

```cpp
static void ApplyClamp(double* values, SizeType length, double lower, double upper) noexcept
```

原地钳位列值到指定区间。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：无返回值。
## ASL/Data/ColumnVarLite.h

#### `ColumnVarLite`（类型）

```cpp
class ColumnVarLite final {
```

列方差工具。

#### `ColumnVarLite::ColumnVarLite`（方法）

```cpp
ColumnVarLite()
```

静态类，禁止实例化。

#### `ColumnVarLite::Compute`（方法）

```cpp
static double Compute(const double* values, SizeType length) noexcept
```

在一维列上计算列方差（单遍或两遍扫描）。

- 参数 `values`：输入列数组。
- 参数 `length`：元素个数。
- 返回：计算结果；空列返回 0。
#### `ColumnVarLite::ComputeStrided`（方法）

```cpp
static double ComputeStrided(const double* values, SizeType length, SizeType stride) noexcept
```

按给定步长抽取列元素后计算列方差。

- 参数 `values`：矩阵首地址。
- 参数 `length`：行数。
- 参数 `stride`：行步长，须大于 0。
- 返回：计算结果。
#### `ColumnVarLite::MaxIndex`（方法）

```cpp
static Int32 MaxIndex(const double* values, SizeType length) noexcept
```

返回最大值下标；空列返回 -1。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 返回：最大值下标。
#### `ColumnVarLite::ApplyClamp`（方法）

```cpp
static void ApplyClamp(double* values, SizeType length, double lower, double upper) noexcept
```

原地钳位列值到指定区间。

- 参数 `values`：输入列。
- 参数 `length`：元素个数。
- 参数 `lower`：下界。
- 参数 `upper`：上界。
- 返回：无返回值。
## ASL/Data/ContentDefinedChunking.h

#### `ContentDefinedChunk`（类型）

```cpp
struct ContentDefinedChunk final {
```

一个内容定义块。

#### `ContentDefinedChunk::Offset`（字段）

```cpp
SizeType Offset
```

相对输入起点的偏移。

#### `ContentDefinedChunk::Size`（字段）

```cpp
SizeType Size
```

块长度。

#### `ContentDefinedChunker`（类型）

```cpp
class ContentDefinedChunker final {
```

内容定义分块器。

#### `ContentDefinedChunker::Options`（类型）

```cpp
struct Options final {
```

分块参数。

#### `ContentDefinedChunker::Options::MinimumSize`（字段）

```cpp
SizeType MinimumSize = 2048
```

最小块长（会被夹取到至少 64）。

#### `ContentDefinedChunker::Options::AverageSize`（字段）

```cpp
SizeType AverageSize = 8192
```

平均块长（会被夹取到不小于最小块长）。

#### `ContentDefinedChunker::Options::MaximumSize`（字段）

```cpp
SizeType MaximumSize = 65536
```

最大块长（会被夹取到不小于平均块长）。

#### `ContentDefinedChunker::ContentDefinedChunker`（方法）

```cpp
ContentDefinedChunker() noexcept : ContentDefinedChunker(Options{})
```

用默认参数构造。

#### `ContentDefinedChunker::ContentDefinedChunker`（方法）

```cpp
explicit ContentDefinedChunker(const Options& options) noexcept : options_(options)
```

用参数构造；越界值会被夹取。

- 参数 `options`：分块参数。
#### `ContentDefinedChunker::Configuration`（方法）

```cpp
const Options& Configuration() const noexcept
```

实际生效的参数。

- 返回：夹取后的参数副本。
#### `ContentDefinedChunker::Gear`（方法）

```cpp
static UInt64 Gear(UInt8 byte) noexcept
```

Gear 表项。

- 参数 `byte`：字节值。
- 返回：对应的 64 位表项。
#### `ContentDefinedChunker::Chunk`（方法）

```cpp
void Chunk(const UInt8* data, SizeType size, std::vector<ContentDefinedChunk>& chunks) const
```

把数据切分为内容定义块。

- 参数 `data`：输入字节；空指针视为空输入。
- 参数 `size`：字节数。
- 参数 `chunks`：输出块列表（覆盖旧内容）。
## ASL/Data/CrossTabCount.h

#### `CrossTabCount`（类型）

```cpp
class CrossTabCount final {
```

双类别交叉频数统计工具内核。

#### `CrossTabCount::CrossTabCount`（方法）

```cpp
CrossTabCount()
```

静态类，禁止实例化。

#### `CrossTabCount::Count`（方法）

```cpp
static bool Count(const Int32* a, const Int32* b, SizeType length, SizeType rows, SizeType cols, SizeType* table)
```

统计 (a,b) 组合在二维表中的频数。

- 参数 `a`：第一类数组。
- 参数 `b`：第二类数组。
- 参数 `length`：样本数。
- 参数 `rows`：第一类类别数。
- 参数 `cols`：第二类类别数。
- 参数 `table`：输出行优先计数表（先清零）。
- 返回：类别数合法返回 true。
#### `CrossTabCount::RowTotal`（方法）

```cpp
static SizeType RowTotal(const SizeType* table, SizeType rows, SizeType cols, SizeType row) noexcept
```

求交叉表某行合计。

- 参数 `table`：计数表。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `row`：目标行。
- 返回：行合计。
#### `CrossTabCount::ColumnTotal`（方法）

```cpp
static SizeType ColumnTotal(const SizeType* table, SizeType rows, SizeType cols, SizeType column) noexcept
```

求交叉表某列合计。

- 参数 `table`：计数表。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `column`：目标列。
- 返回：列合计。
## ASL/Data/Data.h

#### `BoolParse`（类型）

```cpp
class BoolParse final {
```

布尔文本解析与格式化工具。

#### `BoolParse::BoolParse`（方法）

```cpp
BoolParse()
```

静态类，禁止实例化。

#### `BoolParse::TryParse`（方法）

```cpp
static bool TryParse(StringView text, bool& value) noexcept
```

解析常见真假词（ASCII 忽略大小写）。

- 参数 `text`：输入文本，不含首尾空白。
- 参数 `value`：成功时写入解析结果；失败保持不变。
- 返回：识别成功返回 true；未知文本返回 false。
#### `BoolParse::ParseOrDefault`（方法）

```cpp
static bool ParseOrDefault(StringView text, bool defaultValue) noexcept
```

解析布尔文本，无法识别时返回默认值。

- 参数 `text`：输入文本。
- 参数 `defaultValue`：无法识别时返回的值。
- 返回：识别出的布尔值或默认值。
#### `BoolParse::Format`（方法）

```cpp
static SizeType Format(bool value, String& output)
```

把布尔值格式化为 "true" 或 "false"。

- 参数 `value`：布尔值。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `BoolParse::FormatYesNo`（方法）

```cpp
static SizeType FormatYesNo(bool value, String& output)
```

把布尔值格式化为 "yes" 或 "no"。

- 参数 `value`：布尔值。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `CellAddress`（类型）

```cpp
class CellAddress final {
```

电子表格单元格地址解析与格式化（行列均从 1 开始）。

#### `CellAddress::CellAddress`（方法）

```cpp
CellAddress()
```

静态类，禁止实例化。

#### `CellAddress::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt32& row, UInt32& column) noexcept
```

解析 A1 风格地址（允许 $ 绝对引用标记）。

- 参数 `text`：地址文本，如 "A1"、"$AB$12"。
- 参数 `row`：输出行号（1 起）。
- 参数 `column`：输出列号（1 起，A=1）。
- 返回：格式合法返回 true；失败时输出为 0。
#### `CellAddress::Format`（方法）

```cpp
static bool Format(UInt32 row, UInt32 column, String& output, bool absolute = false)
```

格式化行列号为 A1 风格地址。

- 参数 `row`：行号（1 起）。
- 参数 `column`：列号（1 起）。
- 参数 `output`：输出字符串（先清空）。
- 参数 `absolute`：是否给行列都加 $ 绝对引用标记。
- 返回：参数合法返回 true。
#### `CellAddress::ColumnName`（方法）

```cpp
static String ColumnName(UInt32 column)
```

把列号转换为列名（1 -> A，26 -> Z，27 -> AA）。

- 参数 `column`：列号（1 起）。
- 返回：列名；0 返回空串。
#### `CsvEscape`（类型）

```cpp
class CsvEscape final {
```

CSV 字段与行转义写出工具。

#### `CsvEscape::CsvEscape`（方法）

```cpp
CsvEscape()
```

静态类，禁止实例化。

#### `CsvEscape::NeedsQuotes`（方法）

```cpp
static bool NeedsQuotes(StringView field, char delimiter = ',', char quote = '"') noexcept
```

判断字段是否必须加引号。

- 参数 `field`：原始字段文本。
- 参数 `delimiter`：字段分隔符，默认逗号。
- 参数 `quote`：引号字符，默认双引号。
- 返回：含分隔符、引号、CR 或 LF 时返回 true。
#### `CsvEscape::AppendField`（方法）

```cpp
static void AppendField(StringView field, String& output, char delimiter = ',', char quote = '"')
```

按 RFC 4180 写出单个字段到目标字符串。

- 参数 `field`：原始字段文本。
- 参数 `output`：追加目标。
- 参数 `delimiter`：字段分隔符。
- 参数 `quote`：引号字符。
#### `CsvEscape::AppendRow`（方法）

```cpp
static void AppendRow(const StringView* fields, SizeType count, String& output, char delimiter = ',', char quote = '"', StringView lineEnding = StringView("\r\n"))
```

写出完整一行 CSV 记录（字段间以分隔符连接，末尾追加 CRLF）。

- 参数 `fields`：字段视图数组。
- 参数 `count`：字段个数。
- 参数 `output`：追加目标。
- 参数 `delimiter`：字段分隔符。
- 参数 `quote`：引号字符。
- 参数 `lineEnding`：行尾字节，默认 "\r\n"。
#### `CsvEscape::Escape`（方法）

```cpp
static String Escape(StringView field, char delimiter = ',', char quote = '"')
```

转义单字段为独立字符串。

- 参数 `field`：原始字段。
- 参数 `delimiter`：分隔符。
- 参数 `quote`：引号字符。
- 返回：转义结果。
#### `CsvScan`（类型）

```cpp
class CsvScan final {
```

CSV 零拷贝流式扫描器。

#### `CsvScan::Cursor`（类型）

```cpp
struct Cursor {
```

扫描游标：记录源视图与当前字节偏移。

#### `CsvScan::Cursor::Source`（字段）

```cpp
StringView Source
```

完整 CSV 文本。

#### `CsvScan::Cursor::Offset`（字段）

```cpp
SizeType Offset
```

下一个待读取字节偏移。

#### `CsvScan::CsvScan`（方法）

```cpp
CsvScan()
```

静态类，禁止实例化。

#### `CsvScan::Begin`（方法）

```cpp
static Cursor Begin(StringView text) noexcept
```

创建指向文本起点的游标（跳过 UTF-8 BOM）。

- 参数 `text`：CSV 文本。
- 返回：初始游标。
#### `CsvScan::NextRow`（方法）

```cpp
static bool NextRow(Cursor& cursor, Collections::List<StringView>& fields, String* error = nullptr, char delimiter = ',', char quote = '"')
```

读取下一非空行的字段视图。

- 参数 `cursor`：读写游标，失败或结束时保持在行首。
- 参数 `fields`：输出的字段视图列表（调用前清空）。
- 参数 `error`：可选错误输出；成功时清空。
- 参数 `delimiter`：字段分隔符，默认逗号。
- 参数 `quote`：引号字符，默认双引号。
- 返回：读到非空行返回 true；到达末尾返回 false；格式错误亦返回 false 并写入 error。
#### `CsvScan::UnescapeQuoted`（方法）

```cpp
static void UnescapeQuoted(StringView inner, String& output, char quote = '"')
```

把引号字段的内部原始视图还原为单个引号字符（双写引号 → 引号）。

- 参数 `inner`：去掉首尾引号后的字段视图。
- 参数 `output`：还原结果（调用前清空）。
- 参数 `quote`：引号字符，默认双引号。
#### `CsvScan::ReadAll`（方法）

```cpp
static bool ReadAll(StringView text, Collections::List<Collections::List<StringView>>& rows, String* error = nullptr)
```

一次性扫描全部非空行。

- 参数 `text`：CSV 文本。
- 参数 `rows`：输出行列表；失败时保持原状。
- 参数 `error`：可选错误输出。
- 返回：全部解析成功返回 true。
#### `DecimalFormat`（类型）

```cpp
class DecimalFormat final {
```

整数千分位分组格式化工具。

#### `DecimalFormat::DecimalFormat`（方法）

```cpp
DecimalFormat()
```

静态类，禁止实例化。

#### `DecimalFormat::AppendUnsigned`（方法）

```cpp
static void AppendUnsigned(UInt64 value, char separator, String& output)
```

把无符号整数分组追加到目标字符串。

- 参数 `value`：非负整数。
- 参数 `separator`：千分位分隔符；0 表示不插入分隔符。
- 参数 `output`：追加目标。
#### `DecimalFormat::AppendSigned`（方法）

```cpp
static void AppendSigned(Int64 value, char separator, String& output)
```

把有符号整数分组追加到目标字符串。

- 参数 `value`：有符号整数。
- 参数 `separator`：千分位分隔符；0 表示不插入分隔符。
- 参数 `output`：追加目标。
#### `DecimalFormat::FormatUnsigned`（方法）

```cpp
static String FormatUnsigned(UInt64 value, char separator = ',')
```

格式化无符号整数为分组字符串。

- 参数 `value`：非负整数。
- 参数 `separator`：千分位分隔符。
- 返回：分组后的十进制文本。
#### `DecimalFormat::Format`（方法）

```cpp
static String Format(Int64 value, char separator = ',')
```

格式化有符号整数为分组字符串。

- 参数 `value`：有符号整数。
- 参数 `separator`：千分位分隔符。
- 返回：分组后的十进制文本。
#### `FixedWidth`（类型）

```cpp
class FixedWidth final {
```

定宽文本记录的字段切分与格式化。

#### `FixedWidth::FixedWidth`（方法）

```cpp
FixedWidth()
```

静态类，禁止实例化。

#### `FixedWidth::Parse`（方法）

```cpp
static bool Parse(StringView line, const SizeType* widths, SizeType fieldCount, Collections::List<StringView>& fields, bool trim = true)
```

按列宽切分一行定宽文本。

- 参数 `line`：输入行。
- 参数 `widths`：各字段列宽数组。
- 参数 `fieldCount`：字段数量。
- 参数 `fields`：输出视图列表（指向 line，先清空）。
- 参数 `trim`：是否裁剪字段首尾空格与制表符。
- 返回：参数合法返回 true；行短于列宽时缺失字段为空视图。
#### `FixedWidth::Format`（方法）

```cpp
static SizeType Format(const StringView* fields, const SizeType* widths, SizeType count, String& output, char pad = ' ')
```

按列宽格式化字段数组，不足补 pad，超出截断。

- 参数 `fields`：字段视图数组。
- 参数 `widths`：各字段列宽。
- 参数 `count`：字段数量。
- 参数 `output`：输出字符串（先清空）。
- 参数 `pad`：填充字符，默认空格。
- 返回：输出字节数；参数非法返回 0。
#### `ScaledDecimal`（类型）

```cpp
class ScaledDecimal final {
```

Int64 定点十进制解析、格式化与比例缩放工具。

#### `ScaledDecimal::ScaledDecimal`（方法）

```cpp
ScaledDecimal()
```

静态类，禁止实例化。

#### `ScaledDecimal::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt32 scale, Int64& output) noexcept
```

把十进制文本解析为放大 10^scale 的定点整数。

- 参数 `text`：可带正负号与小数点的十进制文本，不接受空白。
- 参数 `scale`：小数位数，范围 0..9。
- 参数 `output`：成功时写入定点值；失败保持不变。
- 返回：解析成功返回 true；格式非法、小数位过多或溢出返回 false。
#### `ScaledDecimal::Format`（方法）

```cpp
static bool Format(Int64 value, UInt32 scale, String& output)
```

把定点整数格式化为带指定小数位的十进制文本。

- 参数 `value`：定点整数。
- 参数 `scale`：小数位数，范围 0..9。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：成功返回 true；scale 超范围返回 false 且不修改输出。
#### `ScaledDecimal::Rescale`（方法）

```cpp
static bool Rescale(Int64 value, UInt32 fromScale, UInt32 toScale, Int64& output) noexcept
```

把定点值从一种小数位缩放到另一种小数位。

- 参数 `value`：原始定点值。
- 参数 `fromScale`：原始小数位数，范围 0..9。
- 参数 `toScale`：目标小数位数，范围 0..9。
- 参数 `output`：成功时写入缩放结果；失败保持不变。
- 返回：成功返回 true；小数位非法或放大溢出返回 false。
#### `SliceSpec`（类型）

```cpp
struct SliceSpec {
```

切片说明（step 仅支持正数）。

#### `SliceSpec::HasStart`（字段）

```cpp
bool HasStart = false
```

是否显式给出起点。

#### `SliceSpec::HasStop`（字段）

```cpp
bool HasStop = false
```

是否显式给出终点。

#### `SliceSpec::HasStep`（字段）

```cpp
bool HasStep = false
```

是否显式给出步长。

#### `SliceSpec::Start`（字段）

```cpp
Int64 Start
```

起点原始值（负数从末尾计）。

#### `SliceSpec::Stop`（字段）

```cpp
Int64 Stop
```

终点原始值（负数从末尾计）。

#### `SliceSpec::Step`（字段）

```cpp
Int64 Step = 1
```

步长（正数，默认 1）。

#### `SliceSpecOps`（类型）

```cpp
class SliceSpecOps final {
```

切片表达式解析与区间计算。

#### `SliceSpecOps::SliceSpecOps`（方法）

```cpp
SliceSpecOps()
```

静态类，禁止实例化。

#### `SliceSpecOps::Parse`（方法）

```cpp
static bool Parse(StringView text, SliceSpec& spec)
```

解析 start:stop[:step] 形式的切片说明。

- 参数 `text`：切片文本，如 "1:5"、":3"、"::2"、"-3:"。
- 参数 `spec`：输出切片说明（失败时重置为默认）。
- 返回：格式合法且步长为正返回 true。
#### `SliceSpecOps::Resolve`（方法）

```cpp
static void Resolve(const SliceSpec& spec, SizeType length, SizeType& begin, SizeType& end, SizeType& step, SizeType& count) noexcept
```

把切片说明归一化为 [begin, end) 区间、步长与元素个数。

- 参数 `spec`：切片说明。
- 参数 `length`：序列长度。
- 参数 `begin`：输出起始下标（0..length）。
- 参数 `end`：输出结束下标（0..length）。
- 参数 `step`：输出步长。
- 参数 `count`：输出选中元素个数。
#### `TableColumnOps`（类型）

```cpp
class TableColumnOps final {
```

数值列统计计算器。

#### `TableColumnOps::Stats`（类型）

```cpp
struct Stats {
```

整列描述统计结果。

#### `TableColumnOps::Stats::Count`（字段）

```cpp
SizeType Count
```

样本元素个数。

#### `TableColumnOps::Stats::Min`（字段）

```cpp
Int64 Min
```

最小值（空列为 0）。

#### `TableColumnOps::Stats::Max`（字段）

```cpp
Int64 Max
```

最大值（空列为 0）。

#### `TableColumnOps::Stats::Sum`（字段）

```cpp
Int64 Sum
```

元素总和（模 2^64 环绕语义，Int64 精确累加可能溢出）。

#### `TableColumnOps::Stats::Mean`（字段）

```cpp
double Mean = 0.0
```

算术均值（空列为 0）。

#### `TableColumnOps::Stats::Variance`（字段）

```cpp
double Variance = 0.0
```

总体方差（除以 Count；空列/单元素为 0）。

#### `TableColumnOps::TableColumnOps`（方法）

```cpp
TableColumnOps()
```

静态类，禁止实例化。

#### `TableColumnOps::Analyze`（方法）

```cpp
static void Analyze(const Int64* data, SizeType count, Stats& output)
```

计算列的基础统计信息。

- 参数 `data`：Int64 数据数组（count 为 0 时可为空）。
- 参数 `count`：元素个数。
- 参数 `output`：统计结果（覆盖写入）。
#### `TableColumnOps::Sum`（方法）

```cpp
static Int64 Sum(const Int64* data, SizeType count) noexcept
```

计算数组元素总和。

- 参数 `data`：数据数组。
- 参数 `count`：元素个数。
- 返回：总和；空数组返回 0。
#### `TableColumnOps::Mean`（方法）

```cpp
static double Mean(const Int64* data, SizeType count) noexcept
```

计算数组算术均值。

- 参数 `data`：数据数组。
- 参数 `count`：元素个数。
- 返回：均值；空数组返回 0。
#### `TableSort`（类型）

```cpp
class TableSort final {
```

单列值的行索引排序与稠密排名工具。

#### `TableSort::TableSort`（方法）

```cpp
TableSort()
```

静态类，禁止实例化。

#### `TableSort::SortByInt64`（方法）

```cpp
static bool SortByInt64(const Int64* values, SizeType rowCount, SizeType* order, SizeType* scratch) noexcept
```

按 Int64 列值升序稳定排序行索引。

- 参数 `values`：列值数组。
- 参数 `rowCount`：行数。
- 参数 `order`：输出行索引数组，长度 rowCount。
- 参数 `scratch`：归并工作区，长度 rowCount。
- 返回：成功返回 true；行数大于 0 且空指针返回 false。
#### `TableSort::SortByString`（方法）

```cpp
static bool SortByString(const StringView* values, SizeType rowCount, SizeType* order, SizeType* scratch) noexcept
```

按字符串视图列值字典序升序稳定排序行索引。

- 参数 `values`：列值视图数组。
- 参数 `rowCount`：行数。
- 参数 `order`：输出行索引数组，长度 rowCount。
- 参数 `scratch`：归并工作区，长度 rowCount。
- 返回：成功返回 true；行数大于 0 且空指针返回 false。
#### `TableSort::RankInt64`（方法）

```cpp
static SizeType RankInt64(const Int64* values, SizeType rowCount, SizeType* order, SizeType* scratch, UInt32* ranks) noexcept
```

按 Int64 列值计算每行的 0 基稠密排名。

- 参数 `values`：列值数组。
- 参数 `rowCount`：行数。
- 参数 `order`：排序输出索引数组，长度 rowCount。
- 参数 `scratch`：归并工作区，长度 rowCount。
- 参数 `ranks`：输出排名数组，长度 rowCount。
- 返回：不同值组数；参数非法返回 0。
## ASL/Data/DataTable.h

#### `DataTable`（字段）

```cpp
friend class DataTable
```

字段 `DataTable`：保存所属类型的状态。

#### `DataColumnCollection`（字段）

```cpp
friend class DataColumnCollection
```

字段 `DataColumnCollection`：保存所属类型的状态。

#### `DataColumn`（方法）

```cpp
DataColumn()
```

默认构造一个未归属任何表的列：类型为 Text、允许 DBNull、不唯一、非只读、非自增。

- 说明：此时 `Table()` 为 null、`Ordinal()` 为 `InvalidIndex`；需经 `DataColumnCollection.Add` 加入表后才绑定。
#### `DataColumn`（方法）

```cpp
DataColumn(const String& name, DataType type = DataType::Text) : columnName(name) , dataType(type)
```

按列名与类型构造列，用于向表中添加声明了具体数据类型的列。

- 参数 `name`：列名；加入表后在表内应唯一，重复会抛 `DuplicateNameException`。
- 参数 `type`：列的数据类型，决定赋值的转换规则与取值范围；默认 `DataType::Text`。
- 说明：未指定默认值时，新行该单元格取 `DefaultForType(type)`：数值为零、文本为空串、Object 为 DBNull。
#### `DataColumn`（方法）

```cpp
DataColumn(const String& name, DataType type, const DataValue& value) : columnName(name) , dataType(type) , defaultValue(value)
```

构造带显式默认值的列；新增行以该值初始化单元格，而非按类型推导的零值。

- 参数 `name`：列名；加入表后在表内应唯一。
- 参数 `type`：列的数据类型；默认值会按此类型经 `Coerce` 规整。
- 参数 `value`：新增行该列的初始值；传空 `DataValue` 等价于 DBNull。
#### `ColumnName`（方法）

```cpp
const String& ColumnName() const noexcept
```

获取列名，它在所属表内作为列的查找键。

- 返回：列名字符串；查找时是否区分大小写由所属表的 `CaseSensitive` 决定。
#### `SetColumnName`（方法）

```cpp
void SetColumnName(const String& name)
```

重命名列；若列已在表中，改名后旧名称查找将失效。

- 参数 `name`：新列名，可为空串；重复名称由 `DataColumnCollection.Add` 校验。
#### `Type`（方法）

```cpp
DataType Type() const noexcept
```

获取列的数据类型，决定赋值时的强制转换与目标范围。

- 返回：列的 `DataType` 枚举值。
#### `SetDataType`（方法）

```cpp
void SetDataType(DataType type)
```

设置列的数据类型；已有单元格不会自动转换，调用方需保证值兼容。

- 参数 `type`：目标类型，取自 `DataType` 枚举。
#### `AllowDBNull`（方法）

```cpp
bool AllowDBNull() const noexcept
```

获取是否允许单元格为 DBNull；关闭后写入空值会抛 `NoNullAllowedException`。

- 返回：true 表示允许空值（默认）；false 表示该列非空。
#### `SetAllowDBNull`（方法）

```cpp
void SetAllowDBNull(bool value) noexcept
```

设置是否允许 DBNull 约束，通常在加入表前配置。

- 参数 `value`：true 允许空值，false 禁止空值。
#### `Unique`（方法）

```cpp
bool Unique() const noexcept
```

获取是否施加唯一约束；开启后非 DBNull 的列值在表内不得重复。

- 返回：true 表示启用唯一约束（默认 false）。
#### `SetUnique`（方法）

```cpp
void SetUnique(bool value) noexcept
```

设置唯一约束；开启时应确保现有数据无重复，否则后续校验抛 `ConstraintException`。

- 参数 `value`：true 启用唯一约束，false 关闭。
#### `ReadOnly`（方法）

```cpp
bool ReadOnly() const noexcept
```

获取是否只读；已附加行的只读列不能通过 `SetValue` 修改，但 Detached 行仍可赋值。

- 返回：true 表示只读（默认 false）。
#### `SetReadOnly`（方法）

```cpp
void SetReadOnly(bool value) noexcept
```

设置只读标志，用于保护诸如主键或计算列不被写入。

- 参数 `value`：true 禁止改写已入表行的该列，false 允许。
#### `DefaultValue`（方法）

```cpp
const DataValue& DefaultValue() const noexcept
```

获取新增行时该列的初始值；默认构造下为 DBNull，除非由构造函数显式指定。

- 返回：对列的默认 `DataValue` 的常量引用。
#### `SetDefaultValue`（方法）

```cpp
void SetDefaultValue(const DataValue& value)
```

设置新增行的初始值；`NewRow` 会拷贝它，但不回溯修改已有行。

- 参数 `value`：新的默认值；注：仅在该列 DBNull 时用于新行填充。
#### `AutoIncrement`（方法）

```cpp
bool AutoIncrement() const noexcept
```

获取是否启用自增；开启后插入行时为空的自增列会自动填号。

- 返回：true 表示启用自增（默认 false）。
#### `SetAutoIncrement`（方法）

```cpp
void SetAutoIncrement(bool value) noexcept
```

设置自增开关，通常配合 `AutoIncrementSeed` 与 `AutoIncrementStep` 使用。

- 参数 `value`：true 启用，false 关闭。
#### `AutoIncrementSeed`（方法）

```cpp
Int64 AutoIncrementSeed() const noexcept
```

获取自增列的起始种子（下界），插入时填号从该值开始。

- 返回：起始种子，默认 0。
#### `SetAutoIncrementSeed`（方法）

```cpp
void SetAutoIncrementSeed(Int64 value) noexcept
```

设置自增种子；仅影响后续插入，已有行不变。

- 参数 `value`：新的起始值，可为负数。
#### `AutoIncrementStep`（方法）

```cpp
Int64 AutoIncrementStep() const noexcept
```

获取自增列相邻两行的增量步长。

- 返回：步长，默认 1。
#### `SetAutoIncrementStep`（方法）

```cpp
void SetAutoIncrementStep(Int64 value) noexcept
```

设置自增步长；填号时实际取当前最大值加该步长。

- 参数 `value`：步长，可为负数以实现递减。
#### `MaxLength`（方法）

```cpp
SizeType MaxLength() const noexcept
```

获取文本列允许的字符数上限；0 表示不限制长度。

- 返回：最大字符数，默认 0。
#### `SetMaxLength`（方法）

```cpp
void SetMaxLength(SizeType value) noexcept
```

设置文本列长度上限；`Coerce` 在超长时抛 `ConstraintException`。

- 参数 `value`：最大字符数；0 表示不限制，仅对 Text 列生效。
#### `Table`（方法）

```cpp
DataTable* Table() const noexcept
```

获取该列所属的表；加入表前为 null。

- 返回：所属 `DataTable` 指针，或 null。
#### `Ordinal`（方法）

```cpp
SizeType Ordinal() const noexcept
```

列在表中的序号（不在表中返回 InvalidIndex）

- 返回：从 0 开始的列序号；列未加入任何表时返回 `InvalidIndex`。
#### `DefaultForType`（方法）

```cpp
static DataValue DefaultForType(DataType type)
```

返回与数据类型对应的零值，用于 `NewRow` 填充未指定默认值的单元格。

- 参数 `type`：目标数据类型，取自 `DataType` 枚举。
- 返回：对应类型的默认值：数值为 0、文本为空串、DateTime 为默认时刻、Object 为 DBNull。
#### `columnName`（字段）

```cpp
String columnName
```

列名，在所属表内作为查找键；由 `SetColumnName` 修改。

#### `dataType`（字段）

```cpp
DataType dataType = DataType::Text
```

列的数据类型，决定 `Coerce` 的转换规则；默认 Text。

#### `allowNull`（字段）

```cpp
bool allowNull = true
```

非空约束开关；为 false 时写入 DBNull 抛异常，默认 true（允许）。

#### `unique`（字段）

```cpp
bool unique = false
```

唯一约束开关；为 true 时列值在表内不得重复。

#### `readOnly`（字段）

```cpp
bool readOnly = false
```

只读开关；为 true 时已入表行不能改写该列。

#### `autoIncrement`（字段）

```cpp
bool autoIncrement = false
```

自增开关；为 true 时插入行自动为 DBNull 单元格填号。

#### `autoIncrementSeed`（字段）

```cpp
Int64 autoIncrementSeed
```

自增起始种子。

#### `autoIncrementStep`（字段）

```cpp
Int64 autoIncrementStep = 1
```

自增步长，可为负。

#### `maxLength`（字段）

```cpp
SizeType maxLength
```

文本列最大字符数；0 表示不限。

#### `defaultValue`（字段）

```cpp
DataValue defaultValue
```

新增行该列的初始值。

#### `table`（字段）

```cpp
DataTable* table = nullptr
```

所属表的回指，未入表时为 null；由 `DataColumnCollection.Add` 设置。

#### `DataRow`（类型）

```cpp
class DataRow {
```

类型 `DataRow`：职责与用法见下列公开成员。

#### `DataRow::DataRow`（方法）

```cpp
DataRow()
```

禁止默认构造：行必须由 `DataTable.NewRow` 创建并绑定到表。

#### `DataRow::DataRow`（方法）

```cpp
DataRow(const DataRow&)
```

构造 `DataRow`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DataRow&`。
#### `DataRow::operator`（方法）

```cpp
DataRow& operator=(const DataRow&)
```

禁止赋值：行由表独占管理，只可通过 `ImportRow` 复制其数据。

#### `DataRow::Table`（方法）

```cpp
DataTable* Table() const noexcept
```

获取拥有本行的表。

- 返回：所属 `DataTable` 指针；Detached 行在归属被清除后可能为 null。
#### `DataRow::RowState`（方法）

```cpp
DataRowState RowState() const noexcept
```

获取行的状态机当前状态，决定可见性与可写性。

- 返回：Detached / Added / Unchanged / Modified / Deleted 之一。
#### `DataRow::HasErrors`（方法）

```cpp
bool HasErrors() const noexcept
```

本实现不设行级错误集合，恒为无错误。

- 返回：恒为 false。
#### `DataRow::ColumnCount`（方法）

```cpp
SizeType ColumnCount() const noexcept
```

获取行的单元格数目，等于所属表的列数。

- 返回：列（单元格）数量。
#### `DataRow::operator`（方法）

```cpp
DataValue& operator[](SizeType index)
```

非 const 访问会标记行为 Modified（对应 .NET 的下标赋值语义）

#### `DataRow::operator`（方法）

```cpp
DataValue& operator[](const String& name)
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `DataRow::operator`（方法）

```cpp
const DataValue& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataRow::operator`（方法）

```cpp
const DataValue& operator[](const String& name) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `DataRow::SetValue`（方法）

```cpp
void SetValue(SizeType index, const DataValue& value)
```

按列序号写入单元格：先做类型转换与约束校验，校验失败则回滚并把行标记为 Modified。

- 参数 `index`：列序号，须小于 `ColumnCount()`，否则抛越界异常。
- 参数 `value`：新值；DBNull 能否写入取决于该列的 `AllowDBNull`。
- 说明：只读列在行已入表时抛 `ReadOnlyException`；越界抛参数越界异常。
#### `DataRow::SetValue`（方法）

```cpp
void SetValue(const String& name, const DataValue& value)
```

按列名写入单元格，等价于 `SetValue(IndexOfColumn(name), value)`。

- 参数 `name`：列名，按表的 `CaseSensitive` 规则匹配；找不到抛 `DataException`。
- 参数 `value`：新值，转换与约束规则同序号重载。
#### `DataRow::IsNull`（方法）

```cpp
bool IsNull(SizeType index) const
```

判断指定列的单元格是否为 DBNull。

- 参数 `index`：列序号，须在有效范围内。
- 返回：为 DBNull 返回 true，否则 false。
#### `DataRow::IsNull`（方法）

```cpp
bool IsNull(const String& name) const
```

按列名判断单元格是否为 DBNull。

- 参数 `name`：列名，按表的大小写规则匹配。
- 返回：为 DBNull 返回 true。
#### `DataRow::AcceptChanges`（方法）

```cpp
void AcceptChanges()
```

把当前值写回"原始值"并把状态置为 Unchanged

#### `DataRow::RejectChanges`（方法）

```cpp
void RejectChanges()
```

丢弃自上次 AcceptChanges 以来的修改

#### `DataRow::Delete`（方法）

```cpp
void Delete()
```

标记删除；Added 行会被立刻移除

#### `DataRow::IsAttached`（方法）

```cpp
bool IsAttached() const noexcept
```

该行是否属于某个表（Detached 之外的状态都算）

- 返回：非 Detached 返回 true。
#### `DataRow::Values`（方法）

```cpp
Collections::List<DataValue> Values() const
```

获取整行单元格值的副本，顺序与表的列顺序一致。

- 返回：当前值的 `List` 拷贝，修改它不影响本行。
#### `DataRowCollection`（类型）

```cpp
class DataRowCollection {
```

类型 `DataRowCollection`：职责与用法见下列公开成员。

#### `DataRowCollection::DataRowCollection`（方法）

```cpp
explicit DataRowCollection(DataTable* table) noexcept : owner(table)
```

构造绑定到指定表的行集合；由 `DataTable.Rows()` 返回，调用方一般不自行创建。

- 参数 `table`：所属表指针，不能为空；所有增删操作作用于该表。
#### `DataRowCollection::DataRowCollection`（方法）

```cpp
DataRowCollection(const DataRowCollection&)
```

拷贝构造（禁止）：行集合是所属表的视图，不能脱离表复制。

- 参数 `arg1`：被禁止的源对象。
#### `DataRowCollection::operator`（方法）

```cpp
DataRowCollection& operator=(const DataRowCollection&)
```

禁止赋值：行集合是表的视图，不允许整体替换。

#### `DataRowCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

获取集合中当前的行数，含 Added / Modified / Deleted 行。

- 返回：行指针的数量。
#### `DataRowCollection::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断集合是否没有任何行。

- 返回：行数为 0 返回 true。
#### `DataRowCollection::operator`（方法）

```cpp
DataRow& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataRowCollection::operator`（方法）

```cpp
const DataRow& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataRowCollection::Add`（方法）

```cpp
DataRow& Add(std::initializer_list<DataValue> values)
```

Rows.Add(1, "Ada") —— 按列顺序给出值

- 参数 `values`：按表列顺序排列的初始值；不足的列取默认值，多余的被忽略；DBNull 项保留为默认值。
- 返回：新建行的引用，状态为 Added，由表拥有其生命周期。
#### `DataRowCollection::Add`（方法）

```cpp
DataRow& Add(const Collections::List<DataValue>& values)
```

用列表中的值按列顺序新建并加入一行。

- 参数 `values`：逐列初始值，长度超过列数时截断，不足时补默认值。
- 返回：新增行的引用。
#### `DataRowCollection::Add`（方法）

```cpp
DataRow& Add()
```

新建一行全为默认值（或自增填充）并加入表。

- 返回：新增行的引用，状态为 Added。
#### `DataRowCollection::Add`（方法）

```cpp
void Add(DataRow& row)
```

把已存在的行（通常来自另一个表）导入本表

- 参数 `row`：来源行；其内容被复制，源行不受影响。
#### `DataRowCollection::ImportRow`（方法）

```cpp
void ImportRow(const DataRow& row)
```

按值复制一行到本表；源行保持原状，新行状态为 Added。

- 参数 `row`：要复制的行，可来自其它表。
#### `DataRowCollection::Remove`（方法）

```cpp
void Remove(DataRow& row)
```

按指针从集合中移除并释放一行。

- 参数 `row`：目标行的指针；不属于本表时抛 `RowNotInTableException`。
#### `DataRowCollection::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

按下标移除并释放一行，同时同步集合下标。

- 参数 `index`：行下标，越界抛异常。
#### `DataRowCollection::Clear`（方法）

```cpp
void Clear()
```

移除并释放全部行，表结构（列定义）保持不变。

#### `DataRowCollection::Contains`（方法）

```cpp
bool Contains(DataRow* row) const
```

按指针判断某行是否属于本集合，使用地址相等比较。

- 参数 `row`：待查行指针，可为 null（此时返回 false）。
- 返回：找到返回 true。
#### `DataRowCollection::Find`（方法）

```cpp
DataRow* Find(const DataValue& key)
```

按主键首列的值查找行；未定义主键时直接返回 null。

- 参数 `key`：要匹配的主键值；使用 `DataValue` 的相等语义。
- 返回：首个匹配且未删除的行指针，找不到返回 null。
#### `DataRowCollection::Begin`（方法）

```cpp
Collections::List<DataRow*>::Iterator Begin() noexcept
```

返回指向首行的可变迭代器。

- 返回：行指针列表的迭代器；空集合时等于 `End()`。
#### `DataRowCollection::End`（方法）

```cpp
Collections::List<DataRow*>::Iterator End() noexcept
```

返回指向末行之后的迭代器。

- 返回：用于与 `Begin()` 配对的结束迭代器。
#### `DataRowCollection::Begin`（方法）

```cpp
Collections::List<DataRow*>::ConstIterator Begin() const noexcept
```

返回指向首行的只读迭代器。

- 返回：常量迭代器，不可通过该迭代器改行。
#### `DataRowCollection::End`（方法）

```cpp
Collections::List<DataRow*>::ConstIterator End() const noexcept
```

返回只读的结束迭代器。

- 返回：与 const `Begin()` 配对的结束位置。
#### `DataColumnCollection`（类型）

```cpp
class DataColumnCollection {
```

类型 `DataColumnCollection`：职责与用法见下列公开成员。

#### `DataColumnCollection::DataColumnCollection`（方法）

```cpp
explicit DataColumnCollection(DataTable* table) noexcept : owner(table)
```

构造绑定到指定表的列集合；由 `DataTable.Columns()` 返回。

- 参数 `table`：所属表指针，不能为空；增删列会同时影响该表的行结构。
#### `DataColumnCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

获取表中列的数目。

- 返回：列定义的数量。
#### `DataColumnCollection::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断表是否没有定义任何列。

- 返回：列数为 0 返回 true。
#### `DataColumnCollection::operator`（方法）

```cpp
DataColumn& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataColumnCollection::operator`（方法）

```cpp
const DataColumn& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataColumnCollection::operator`（方法）

```cpp
DataColumn& operator[](const String& name)
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `DataColumnCollection::operator`（方法）

```cpp
const DataColumn& operator[](const String& name) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `DataColumnCollection::Add`（方法）

```cpp
DataColumn& Add(const String& name, DataType type = DataType::Text)
```

新增一列定义；重复列名抛 `DuplicateNameException`。

- 参数 `name`：列名，默认类型 Text。
- 参数 `type`：列的数据类型，默认 Text。
- 返回：新增列的引用，已绑定到本表。
#### `DataColumnCollection::Add`（方法）

```cpp
DataColumn& Add(const DataColumn& column)
```

拷贝一个列定义加入集合；同名抛 `DuplicateNameException`。

- 参数 `column`：列模板，其约束、默认值等属性被逐一复制。
- 返回：新增列的引用。
#### `DataColumnCollection::Add`（方法）

```cpp
DataColumn& Add(const String& name, DataType type, const DataValue& defaultValue)
```

新增带默认值的列，用于需要固定初始值的列（如时间戳）。

- 参数 `name`：列名。
- 参数 `type`：列的数据类型。
- 参数 `defaultValue`：新增行的初始值。
- 返回：新增列的引用。
#### `DataColumnCollection::Contains`（方法）

```cpp
bool Contains(const String& name) const
```

判断是否存在指定名称的列。

- 参数 `name`：列名，按表的 `CaseSensitive` 规则匹配。
- 返回：存在返回 true。
#### `DataColumnCollection::Find`（方法）

```cpp
DataColumn* Find(const String& name) const
```

按列名查找列定义。

- 参数 `name`：列名，按表的大小写规则匹配。
- 返回：列指针，找不到返回 null。
#### `DataColumnCollection::IndexOf`（方法）

```cpp
SizeType IndexOf(const String& name) const
```

返回列名对应的从 0 开始的序号。

- 参数 `name`：列名。
- 返回：列序号，找不到返回 `InvalidIndex`。
#### `DataColumnCollection::Remove`（方法）

```cpp
void Remove(const String& name)
```

按列名删除列，并同步每行的单元格与主键定义。

- 参数 `name`：列名，找不到抛 `DataException`。
#### `DataColumnCollection::RemoveAt`（方法）

```cpp
void RemoveAt(SizeType index)
```

按下标删除列，同时调整主键序号与各行的单元格。

- 参数 `index`：列序号，越界抛异常。
#### `DataColumnCollection::Clear`（方法）

```cpp
void Clear()
```

清空所有列定义及主键，行数据不会被保留。

#### `DataColumnCollection::Begin`（方法）

```cpp
Collections::List<DataColumn>::Iterator Begin()
```

返回指向首列的可变迭代器。

- 返回：列列表的迭代器。
#### `DataColumnCollection::End`（方法）

```cpp
Collections::List<DataColumn>::Iterator End()
```

返回结束迭代器。

- 返回：与 `Begin()` 配对。
#### `DataColumnCollection::Begin`（方法）

```cpp
Collections::List<DataColumn>::ConstIterator Begin() const
```

返回指向首列的只读迭代器。

- 返回：常量迭代器。
#### `DataColumnCollection::End`（方法）

```cpp
Collections::List<DataColumn>::ConstIterator End() const
```

返回只读结束迭代器。

- 返回：与 const `Begin()` 配对。
#### `RowFilterParser`（类型）

```cpp
class RowFilterParser {
```

类型 `RowFilterParser`：职责与用法见下列公开成员。

#### `RowFilterParser::Predicate`（别名）

```cpp
using Predicate = Delegate<bool(const DataRow&)>
```

别名 `Predicate`：等价于声明中的目标类型。

#### `RowFilterParser::RowFilterParser`（方法）

```cpp
RowFilterParser(const String& expression, const DataTable& table, bool caseSensitive) : source(expression) , owner(table) , ignoreCase(!caseSensitive)
```

构造筛选表达式解析器，并预读第一个词法记号。

- 参数 `expression`：筛选表达式字符串，支持比较、AND/OR/NOT、IS NULL、LIKE；空串表示全通过。
- 参数 `table`：提供列定义的表，用于把列名解析为序号。
- 参数 `caseSensitive`：决定关键字与列名比较是否区分大小写。
#### `RowFilterParser::Parse`（方法）

```cpp
Predicate Parse()
```

解析并返回谓词；表达式为空时返回"全部通过"

- 返回：可对 `DataRow` 求值的谓词；残留记号或语法错误抛 `DataException`。
#### `DataTable`（类型）

```cpp
class DataTable {
```

类型 `DataTable`：职责与用法见下列公开成员。

#### `DataTable::DataTable`（方法）

```cpp
DataTable()
```

构造没有名称、没有列的内存表。

- 说明：新增数据时需先用 `Columns()` 定义列。
#### `DataTable::DataTable`（方法）

```cpp
explicit DataTable(const String& tableName) : name(tableName)
```

构造带名称的表；名称用于 `DataSet` 内查找和报错信息。

- 参数 `tableName`：表名，可为空串；在 DataSet 内应唯一。
#### `DataTable::~DataTable`（方法）

```cpp
~DataTable()
```

析构时释放所有行，列的默认值等资源一并销毁。

#### `DataTable::DataTable`（方法）

```cpp
DataTable(const DataTable&)
```

构造 `DataTable`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DataTable&`。
#### `DataTable::operator`（方法）

```cpp
DataTable& operator=(const DataTable&)
```

禁止拷贝赋值：行含指向表的回指，拷贝需重建绑定，故只提供移动语义。

#### `DataTable::DataTable`（方法）

```cpp
DataTable(DataTable&& other) noexcept
```

移动构造，转移列与行的所有权并重置各回指指向新表。

- 参数 `other`：被移动的表；移动后其行集合为空，不应再使用其数据。
#### `DataTable::operator`（方法）

```cpp
DataTable& operator=(DataTable&& other) noexcept
```

移动赋值，先释放本表已有行再接管来源表的行与列。

- 参数 `other`：被移动的表，自赋值时不做任何操作。
#### `DataTable::TableName`（方法）

```cpp
const String& TableName() const noexcept
```

获取表名。

- 返回：表名字符串，默认空串。
#### `DataTable::SetTableName`（方法）

```cpp
void SetTableName(const String& value)
```

设置表名；不影响其在 DataSet 中的登记。

- 参数 `value`：新表名，可为空串。
#### `DataTable::Namespace`（方法）

```cpp
const String& Namespace() const noexcept
```

获取表的 XML 命名空间。

- 返回：命名空间字符串，默认空串。
#### `DataTable::SetNamespace`（方法）

```cpp
void SetNamespace(const String& value)
```

设置表的 XML 命名空间。

- 参数 `value`：命名空间 URI，可为空串。
#### `DataTable::CaseSensitive`（方法）

```cpp
bool CaseSensitive() const noexcept
```

获取列名匹配与表达式求值是否区分大小写。

- 返回：true 表示区分大小写，默认 false。
#### `DataTable::SetCaseSensitive`（方法）

```cpp
void SetCaseSensitive(bool value) noexcept
```

设置大小写敏感性；影响列查找、筛选与排序中的标识符比较。

- 参数 `value`：true 区分大小写，false 忽略大小写。
#### `DataTable::Columns`（方法）

```cpp
DataColumnCollection Columns() noexcept
```

返回列定义的集合视图，用于增删列。

- 返回：绑定到本表的 `DataColumnCollection`。
#### `DataTable::Columns`（方法）

```cpp
const DataColumnCollection Columns() const noexcept
```

返回只读的列集合视图。

- 返回：常量 `DataColumnCollection`。
#### `DataTable::Rows`（方法）

```cpp
DataRowCollection& Rows() noexcept
```

返回本表的行集合，用于增删与遍历行。

- 返回：行集合引用，其生命周期与表一致。
#### `DataTable::Rows`（方法）

```cpp
const DataRowCollection& Rows() const noexcept
```

返回只读的行集合视图。

- 返回：常量行集合引用。
#### `DataTable::GetDataSet`（方法）

```cpp
DataSet* GetDataSet() const noexcept
```

对应 DataTable.DataSet 属性

- 返回：所属 `DataSet` 指针，独立表返回 null。
#### `DataTable::IndexOfColumn`（方法）

```cpp
SizeType IndexOfColumn(const String& columnName) const
```

按列名解析列序号。

- 参数 `columnName`：列名，匹配规则由 `CaseSensitive` 决定。
- 返回：从 0 开始的列序号，找不到返回 `InvalidIndex`。
#### `DataTable::SetPrimaryKey`（方法）

```cpp
void SetPrimaryKey(std::initializer_list<SizeType> columnIndices)
```

主键（列序号集合）；空表示没有主键

- 参数 `columnIndices`：构成主键的列序号，须都在有效范围内，否则抛越界异常；空集合清除主键。
#### `DataTable::SetPrimaryKey`（方法）

```cpp
void SetPrimaryKey(std::initializer_list<const char*> columnNames)
```

按列名设置主键，是序号重载的便捷形式。

- 参数 `columnNames`：列名序列，找不到的列抛 `DataException`；空集合清除主键。
#### `DataTable::PrimaryKey`（方法）

```cpp
const Collections::List<SizeType>& PrimaryKey() const noexcept
```

获取当前主键的列序号列表。

- 返回：主键列序号的常量引用；空列表表示无主键。
#### `DataTable::NewRow`（方法）

```cpp
DataRow* NewRow()
```

创建一条 Detached 行（不加入表）

- 返回：新行指针，各列已按默认值初始化，需由 `Rows` 加入表或自行释放。
#### `DataTable::HasChanges`（方法）

```cpp
bool HasChanges() const
```

判断表中是否有处于非 Unchanged 状态的行。

- 返回：存在 Added / Modified / Deleted 行返回 true。
#### `DataTable::AcceptChanges`（方法）

```cpp
void AcceptChanges()
```

提交所有行改动：删除 Deleted 行、把其余行状态置为 Unchanged。

#### `DataTable::RejectChanges`（方法）

```cpp
void RejectChanges()
```

回滚所有行改动：移除 Added 行、恢复 Modified 行、复活 Deleted 行。

#### `DataTable::Clear`（方法）

```cpp
void Clear()
```

移除并释放所有行，保留列定义。

#### `DataTable::Merge`（方法）

```cpp
void Merge(const DataTable& other)
```

把另一张表的行按值合并进本表，新增行状态为 Added。

- 参数 `other`：来源表，其 Deleted 行被跳过；两表列数应一致。
#### `DataTable::Clone`（方法）

```cpp
DataTable Clone() const
```

复制表结构（列名、类型、约束、主键）但不复制数据行。

- 返回：仅含架构的空表。
#### `DataTable::Copy`（方法）

```cpp
DataTable Copy() const
```

复制表结构和全部数据行，所有行以 Unchanged 状态加入。

- 返回：结构与数据均相同的独立副本。
#### `DataTable::GetChanges`（方法）

```cpp
DataTable GetChanges() const
```

仅复制发生改动的行到一张同架构表中。

- 返回：只含 Added / Modified / Deleted 行的表；无改动时返回空架构表。
#### `DataTable::Select`（方法）

```cpp
Collections::List<DataRow*> Select() const
```

返回所有未删除的行。

- 返回：行指针列表，Deleting 状态的行被排除。
#### `DataTable::Select`（方法）

```cpp
Collections::List<DataRow*> Select(const String& filter, const String& sort = String()) const
```

按筛选表达式与排序规则查询行，语法见文件头部说明。

- 参数 `filter`：SQL 风格筛选表达式，如 `Age >= 18`；空串表示不过滤。
- 参数 `sort`：排序子句，如 `Name ASC, Age DESC`；空串表示不排序。
- 返回：满足条件的行指针列表；表达式非法时抛 `DataException`。
#### `DataTable::SelectWhere`（方法）

```cpp
Collections::List<DataRow*> SelectWhere(TPredicate predicate) const
```

用自定义谓词筛选未删除的行，比字符串表达式更灵活。

- 参数 `predicate`：可调用对象，接受 `const DataRow&` 返回 bool。
- 返回：使谓词为 true 的行指针列表。
#### `DataTable::Compute`（方法）

```cpp
DataValue Compute(const String& expression, const String& filter) const
```

Compute("SUM(Price)", "Price > 0") —— 支持 COUNT / SUM / AVG / MIN / MAX

- 参数 `expression`：聚合表达式，如 `COUNT(*)`、`AVG(Age)`；函数名不区分大小写。
- 参数 `filter`：先筛选再聚合，语法同 `Select`；空串表示对所有行聚合。
- 返回：聚合值；COUNT 返回 Int64 计数，SUM 在整数列上保持整数；无有效输入时返回 DBNull。
- 说明：不支持的函数名或列名抛 `DataException`。
#### `DataTable::DefaultView`（方法）

```cpp
DataView DefaultView() const
```

返回一个绑定到本表、无筛选无排序的默认视图。

- 返回：新的 `DataView`，不影响表本身。
#### `DataTable::CreateDataReader`（方法）

```cpp
DataTableReader CreateDataReader() const
```

创建基于当前行快照的只进只读读取器。

- 返回：`DataTableReader`，其行集在构造时固定。
#### `DataTable::InsertRow`（方法）

```cpp
void InsertRow(DataRow* row, bool acceptChanges)
```

把一行加入表并检查约束

- 参数 `row`：要插入的行，须绑定到本表且列数匹配；take ownership，失败时会被释放。
- 参数 `acceptChanges`：true 使新行状态为 Unchanged 并写入原始值，false 为 Added。
- 说明：会先填充自增列再校验约束；违反约束时行被删除并抛异常。
#### `DataTable::RemoveDetachedRow`（方法）

```cpp
void RemoveDetachedRow(DataRow* row)
```

从表中摘除并释放一行（供 DataRow::Delete 处理 Added 行）

- 参数 `row`：要移除的 Added 行指针。
#### `DataTable::ValidateRow`（方法）

```cpp
void ValidateRow(const DataRow& row, const DataRow* ignore) const
```

检查一行是否满足非空 / 唯一 / 主键约束；ignore 为自身（更新时跳过）

- 参数 `row`：待校验的行。
- 参数 `ignore`：更新时跳过的行（通常是该行自身），可为 null。
- 说明：违反约束时分别抛 `NoNullAllowedException` 或 `ConstraintException`。
#### `DataTable::Coerce`（方法）

```cpp
DataValue Coerce(SizeType columnIndex, const DataValue& value) const
```

按列声明的类型转换值

- 参数 `columnIndex`：目标列序号。
- 参数 `value`：待转换的值；DBNull 原样返回。
- 返回：符合该列类型的 `DataValue`；越界或超长抛异常。
#### `DataTableReader`（类型）

```cpp
class DataTableReader : public Common::DbDataReader {
```

把 DataTable 当作只进只读结果集（对应 DataTableReader : DbDataReader）

#### `DataTableReader::DataTableReader`（方法）

```cpp
explicit DataTableReader(const DataTable& table) : source(&table)
```

构造读取器，并对源表取一次行快照。

- 参数 `table`：要读取的表；构造后表的变化不反映到读取器。
#### `DataTableReader::Read`（方法）

```cpp
bool Read() override
```

前进到下一行；首次调用定位到第一行。

- 返回：还有可读行返回 true，到达末尾返回 false。
#### `DataTableReader::Close`（方法）

```cpp
void Close() noexcept override
```

标记读取器已关闭；本实现不改变已有数据。

#### `DataTableReader::FieldCount`（方法）

```cpp
SizeType FieldCount() const override
```

获取当前行的列数。

- 返回：源表的列数。
#### `DataTableReader::GetName`（方法）

```cpp
String GetName(SizeType index) const override
```

按序号取列名。

- 参数 `index`：列序号。
- 返回：对应列名；越界行为未定义。
#### `DataTableReader::GetOrdinal`（方法）

```cpp
SizeType GetOrdinal(const String& columnName) const override
```

按列名取列序号。

- 参数 `columnName`：列名，匹配规则同 `DataTable.IndexOfColumn`。
- 返回：列序号，找不到返回 `InvalidIndex`。
#### `DataTableReader::GetValue`（方法）

```cpp
DataValue GetValue(SizeType index) const override
```

取当前行指定列的值。

- 参数 `index`：列序号，须在 `FieldCount()` 范围内且已 `Read` 到有效行。
- 返回：该单元格的 `DataValue`。
#### `DataTableReader::IsDBNull`（方法）

```cpp
bool IsDBNull(SizeType index) const override
```

判断当前行某列是否为 DBNull。

- 参数 `index`：列序号。
- 返回：为 DBNull 返回 true。
#### `DataTableReader::Depth`（方法）

```cpp
SizeType Depth() const noexcept override
```

本读取器不支持嵌套结果集。

- 返回：恒为 0。
#### `DataTableReader::HasRows`（方法）

```cpp
bool HasRows() const noexcept override
```

判断快照中是否至少有一行。

- 返回：行集非空返回 true。
#### `DataView`（类型）

```cpp
class DataView {
```

类型 `DataView`：职责与用法见下列公开成员。

#### `DataView::DataView`（方法）

```cpp
DataView()
```

构造未绑定表的空视图。

#### `DataView::DataView`（方法）

```cpp
explicit DataView(DataTable& table) : source(&table)
```

构造绑定到指定表的视图。

- 参数 `table`：底层数据表；视图通过筛选与排序展现其行的子集。
#### `DataView::Table`（方法）

```cpp
DataTable* Table() const noexcept
```

获取视图绑定的表。

- 返回：源表指针，未绑定时为 null。
#### `DataView::SetTable`（方法）

```cpp
void SetTable(DataTable* table)
```

重新绑定到底层表并使缓存失效。

- 参数 `table`：新的源表，可为 null 表示清空视图。
#### `DataView::Sort`（方法）

```cpp
const String& Sort() const noexcept
```

获取当前排序表达式。

- 返回：排序子句，如 `Name ASC, Age DESC`；空串表示不排序。
#### `DataView::SetSort`（方法）

```cpp
void SetSort(const String& value)
```

设置排序表达式并使缓存失效，下次访问时重算。

- 参数 `value`：排序子句；空串取消排序。
#### `DataView::RowFilter`（方法）

```cpp
const String& RowFilter() const noexcept
```

获取当前行筛选表达式。

- 返回：筛选表达式，空串表示不过滤。
#### `DataView::SetRowFilter`（方法）

```cpp
void SetRowFilter(const String& value)
```

设置筛选表达式并使缓存失效。

- 参数 `value`：SQL 风格筛选表达式；空串取消过滤。
#### `DataView::Count`（方法）

```cpp
SizeType Count()
```

获取当前视图中的行数，必要时先刷新缓存。

- 返回：经筛选后可见的行数。
#### `DataView::operator`（方法）

```cpp
DataRow& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataView::Refresh`（方法）

```cpp
void Refresh()
```

按当前筛选与排序重新生成可见行缓存；缓存未失效时不重复计算。

#### `DataView::Invalidate`（方法）

```cpp
void Invalidate() noexcept
```

标记缓存已失效，使下次访问时强制刷新。

#### `DataView::ToTable`（方法）

```cpp
DataTable ToTable(const String& tableName = String("Table")) const
```

把当前可见行导出为独立的新表（含架构）。

- 参数 `tableName`：新表名，默认 `"Table"`。
- 返回：包含视图行且状态均为 Unchanged 的表。
#### `DataRelation`（类型）

```cpp
class DataRelation {
```

类型 `DataRelation`：职责与用法见下列公开成员。

#### `DataRelation::DataRelation`（方法）

```cpp
DataRelation()
```

默认构造一个未关联任何表的空关系；使用前需由 `DataSet.AddRelation` 初始化。

#### `DataRelation::DataRelation`（方法）

```cpp
DataRelation(const String& relationName, DataTable& parentTable, const String& parentColumn, DataTable& childTable, const String& childColumn) : name(relationName) , parent(&parentTable) , child(&childTable) , parentColumnIndex(parentTable.IndexOfColumn(parentColumn)) , childColumnIndex(childTabl...
```

构造 `DataRelation`：按参数初始化实例。

- 参数 `relationName`：输入参数 `relationName`。
- 参数 `parentTable`：输入参数 `parentTable`。
- 参数 `parentColumn`：输入参数 `parentColumn`。
- 参数 `childTable`：输入参数 `childTable`。
- 参数 `childColumn`：输入参数 `childColumn`。
#### `DataRelation::RelationName`（方法）

```cpp
const String& RelationName() const noexcept
```

获取关系名称。

- 返回：构造时传入的关系名。
#### `DataRelation::ParentTable`（方法）

```cpp
DataTable* ParentTable() const noexcept
```

获取关系中的父表。

- 返回：父表指针。
#### `DataRelation::ChildTable`（方法）

```cpp
DataTable* ChildTable() const noexcept
```

获取关系中的子表。

- 返回：子表指针。
#### `DataRelation::ParentColumnIndex`（方法）

```cpp
SizeType ParentColumnIndex() const noexcept
```

获取父表关联列的序号。

- 返回：父列序号；默认构造时为 `InvalidIndex`。
#### `DataRelation::ChildColumnIndex`（方法）

```cpp
SizeType ChildColumnIndex() const noexcept
```

获取子表关联列的序号。

- 返回：子列序号；默认构造时为 `InvalidIndex`。
#### `DataRelation::ParentColumnName`（方法）

```cpp
String ParentColumnName() const
```

获取父表关联列的名称。

- 返回：父列名字符串。
#### `DataRelation::ChildColumnName`（方法）

```cpp
String ChildColumnName() const
```

获取子表关联列的名称。

- 返回：子列名字符串。
#### `DataRelation::GetChildRows`（方法）

```cpp
Collections::List<DataRow*> GetChildRows(const DataRow& parentRow) const
```

取父行对应的全部子行（不含已删除行）

- 参数 `parentRow`：父表中的行，其父列值作为匹配键。
- 返回：子表中关联列值相等的行列表；按 `DataValue` 相等比较。
#### `DataRelation::GetParentRow`（方法）

```cpp
DataRow* GetParentRow(const DataRow& childRow) const
```

取子行对应的父行（找不到返回 nullptr）

- 参数 `childRow`：子表中的行，其子列值作为匹配键。
- 返回：首个关联列值相等的父行，未找到返回 null。
#### `DataTableCollection`（类型）

```cpp
class DataTableCollection {
```

类型 `DataTableCollection`：职责与用法见下列公开成员。

#### `DataTableCollection::DataTableCollection`（方法）

```cpp
explicit DataTableCollection(DataSet* ownerSet) noexcept : owner(ownerSet)
```

构造绑定到指定数据集的表集合；由 `DataSet.Tables()` 返回。

- 参数 `ownerSet`：所属数据集指针，不能为空。
#### `DataTableCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

获取数据集中表的数目。

- 返回：表数量。
#### `DataTableCollection::operator`（方法）

```cpp
DataTable& operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataTableCollection::operator`（方法）

```cpp
const DataTable& operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `DataTableCollection::operator`（方法）

```cpp
DataTable& operator[](const String& tableName)
```

函数 `operator`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `DataTableCollection::operator`（方法）

```cpp
const DataTable& operator[](const String& tableName) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `DataTableCollection::Add`（方法）

```cpp
DataTable& Add(const String& tableName = String("Table"))
```

按名称新建并加入一张空表；重名抛 `DuplicateNameException`。

- 参数 `tableName`：表名，默认 `"Table"`。
- 返回：新表的引用。
#### `DataTableCollection::Add`（方法）

```cpp
DataTable& Add(DataTable&& table)
```

移动加入一张已构造的表；重名抛 `DuplicateNameException`。

- 参数 `table`：要接管的表，移动后原对象不再持有数据。
- 返回：加入后表的引用。
#### `DataTableCollection::Contains`（方法）

```cpp
bool Contains(const String& tableName) const
```

判断是否存在指定名称的表。

- 参数 `tableName`：表名，区分大小写比较。
- 返回：存在返回 true。
#### `DataTableCollection::Find`（方法）

```cpp
DataTable* Find(const String& tableName) const
```

按名称查找表。

- 参数 `tableName`：表名。
- 返回：表指针，找不到返回 null。
#### `DataTableCollection::Remove`（方法）

```cpp
void Remove(const String& tableName)
```

按名称移除并释放一张表。

- 参数 `tableName`：表名，不存在时不做任何操作。
#### `DataTableCollection::Clear`（方法）

```cpp
void Clear()
```

移除并释放所有表。

#### `DataSet`（类型）

```cpp
class DataSet {
```

类型 `DataSet`：职责与用法见下列公开成员。

#### `DataSet::DataSet`（方法）

```cpp
DataSet()
```

构造没有名称、没有表的数据集。

#### `DataSet::DataSet`（方法）

```cpp
explicit DataSet(const String& dataSetName) : name(dataSetName)
```

构造带名称的数据集。

- 参数 `dataSetName`：数据集名称，可为空串。
#### `DataSet::~DataSet`（方法）

```cpp
~DataSet()
```

析构时释放其中所有表。

#### `DataSet::DataSet`（方法）

```cpp
DataSet(const DataSet&)
```

构造 `DataSet`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DataSet&`。
#### `DataSet::operator`（方法）

```cpp
DataSet& operator=(const DataSet&)
```

禁止拷贝赋值：表含指回数据集的指针，只提供移动语义。

#### `DataSet::DataSet`（方法）

```cpp
DataSet(DataSet&& other) noexcept
```

移动构造，接管来源的表与关系并重设其归属。

- 参数 `other`：被移动的数据集，移动后不再持有表。
#### `DataSet::operator`（方法）

```cpp
DataSet& operator=(DataSet&& other) noexcept
```

移动赋值，先释放本数据集的表再接管来源表。

- 参数 `other`：被移动的数据集，自赋值时无操作。
#### `DataSet::DataSetName`（方法）

```cpp
const String& DataSetName() const noexcept
```

获取数据集名称。

- 返回：名称字符串，默认空串。
#### `DataSet::SetDataSetName`（方法）

```cpp
void SetDataSetName(const String& value)
```

设置数据集名称。

- 参数 `value`：新名称，可为空串。
#### `DataSet::Tables`（方法）

```cpp
DataTableCollection Tables() noexcept
```

返回表集合视图，用于增删表。

- 返回：绑定到本数据集的 `DataTableCollection`。
#### `DataSet::Tables`（方法）

```cpp
const DataTableCollection Tables() const noexcept
```

返回只读的表集合视图。

- 返回：常量 `DataTableCollection`。
#### `DataSet::Relations`（方法）

```cpp
Collections::List<DataRelation>& Relations() noexcept
```

获取父子关系列表，由 `AddRelation` 添加。

- 返回：关系列表的可变引用。
#### `DataSet::Relations`（方法）

```cpp
const Collections::List<DataRelation>& Relations() const noexcept
```

获取关系列表的只读引用。

- 返回：常量关系列表。
#### `DataSet::AddRelation`（方法）

```cpp
DataRelation& AddRelation(const String& relationName, const String& parentTableName, const String& parentColumnName, const String& childTableName, const String& childColumnName)
```

函数 `AddRelation`：按参数完成对应操作。

- 参数 `relationName`：输入参数 `relationName`。
- 参数 `parentTableName`：输入参数 `parentTableName`。
- 参数 `parentColumnName`：输入参数 `parentColumnName`。
- 参数 `childTableName`：输入参数 `childTableName`。
- 参数 `childColumnName`：输入参数 `childColumnName`。
- 返回：操作结果。
#### `DataSet::AcceptChanges`（方法）

```cpp
void AcceptChanges()
```

对数据集中所有表提交改动。

#### `DataSet::RejectChanges`（方法）

```cpp
void RejectChanges()
```

回滚数据集中所有表的改动。

#### `DataSet::Clear`（方法）

```cpp
void Clear()
```

清空数据集中所有表的数据行，保留表结构。

#### `DataSet::HasChanges`（方法）

```cpp
bool HasChanges() const
```

判断数据集中是否有任何表存在未提交改动。

- 返回：任一表 `HasChanges()` 为真返回 true。
#### `DataSet::Clone`（方法）

```cpp
DataSet Clone() const
```

复制数据集结构（各表架构与名称），不复制行数据。

- 返回：仅含架构的数据集副本。
#### `DataSet::Copy`（方法）

```cpp
DataSet Copy() const
```

复制数据集结构及所有表数据。

- 返回：结构与数据均相同的独立副本。
#### `Ordinal`（方法）

```cpp
inline SizeType DataColumn::Ordinal() const noexcept
```

函数 `Ordinal`：按参数完成对应操作。

- 返回：操作结果。
#### `RequireColumn`（方法）

```cpp
inline SizeType DataRow::RequireColumn(const String& columnName) const
```

函数 `RequireColumn`：按参数完成对应操作。

- 参数 `columnName`：输入参数 `columnName`。
- 返回：操作结果。
#### `SetValue`（方法）

```cpp
inline void DataRow::SetValue(SizeType index, const DataValue& value)
```

函数 `SetValue`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `AcceptChanges`（方法）

```cpp
inline void DataRow::AcceptChanges()
```

函数 `AcceptChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `RejectChanges`（方法）

```cpp
inline void DataRow::RejectChanges()
```

函数 `RejectChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `Delete`（方法）

```cpp
inline void DataRow::Delete()
```

函数 `Delete`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DataRow& DataRowCollection::operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline const DataRow& DataRowCollection::operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataRow& DataRowCollection::Add(std::initializer_list<DataValue> values)
```

函数 `Add`：按参数完成对应操作。

- 参数 `values`：输入参数 `values`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataRow& DataRowCollection::Add(const Collections::List<DataValue>& values)
```

函数 `Add`：按参数完成对应操作。

- 参数 `values`：输入参数 `values`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataRow& DataRowCollection::Add()
```

函数 `Add`：按参数完成对应操作。

- 返回：操作结果。
#### `Add`（方法）

```cpp
inline void DataRowCollection::Add(DataRow& row)
```

函数 `Add`：按参数完成对应操作。

- 参数 `row`：输入参数 `row`。
- 返回：操作结果。
#### `ImportRow`（方法）

```cpp
inline void DataRowCollection::ImportRow(const DataRow& row)
```

函数 `ImportRow`：按参数完成对应操作。

- 参数 `row`：输入参数 `row`。
- 返回：操作结果。
#### `Remove`（方法）

```cpp
inline void DataRowCollection::Remove(DataRow& row)
```

函数 `Remove`：按参数完成对应操作。

- 参数 `row`：输入参数 `row`。
- 返回：操作结果。
#### `RemoveAt`（方法）

```cpp
inline void DataRowCollection::RemoveAt(SizeType index)
```

函数 `RemoveAt`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void DataRowCollection::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `Contains`（方法）

```cpp
inline bool DataRowCollection::Contains(DataRow* row) const
```

函数 `Contains`：按参数完成对应操作。

- 参数 `row`：输入参数 `row`。
- 返回：操作结果。
#### `Find`（方法）

```cpp
inline DataRow* DataRowCollection::Find(const DataValue& key)
```

函数 `Find`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `Count`（方法）

```cpp
inline SizeType DataColumnCollection::Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `IsEmpty`（方法）

```cpp
inline bool DataColumnCollection::IsEmpty() const noexcept
```

函数 `IsEmpty`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DataColumn& DataColumnCollection::operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline const DataColumn& DataColumnCollection::operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DataColumn& DataColumnCollection::operator[](const String& name)
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline const DataColumn& DataColumnCollection::operator[](const String& name) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataColumn& DataColumnCollection::Add(const String& name, DataType type)
```

函数 `Add`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `type`：输入参数 `type`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataColumn& DataColumnCollection::Add(const String& name, DataType type, const DataValue& defaultValue)
```

函数 `Add`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 参数 `type`：输入参数 `type`。
- 参数 `defaultValue`：输入参数 `defaultValue`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataColumn& DataColumnCollection::Add(const DataColumn& column)
```

函数 `Add`：按参数完成对应操作。

- 参数 `column`：输入参数 `column`。
- 返回：操作结果。
#### `Contains`（方法）

```cpp
inline bool DataColumnCollection::Contains(const String& name) const
```

函数 `Contains`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `Find`（方法）

```cpp
inline DataColumn* DataColumnCollection::Find(const String& name) const
```

函数 `Find`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `IndexOf`（方法）

```cpp
inline SizeType DataColumnCollection::IndexOf(const String& name) const
```

函数 `IndexOf`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void DataColumnCollection::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `RemoveAt`（方法）

```cpp
inline void DataColumnCollection::RemoveAt(SizeType index)
```

函数 `RemoveAt`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `Remove`（方法）

```cpp
inline void DataColumnCollection::Remove(const String& name)
```

函数 `Remove`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `Begin`（方法）

```cpp
inline Collections::List<DataColumn>::Iterator DataColumnCollection::Begin()
```

函数 `Begin`：按参数完成对应操作。

- 返回：操作结果。
#### `End`（方法）

```cpp
inline Collections::List<DataColumn>::Iterator DataColumnCollection::End()
```

函数 `End`：按参数完成对应操作。

- 返回：操作结果。
#### `Begin`（方法）

```cpp
inline Collections::List<DataColumn>::ConstIterator DataColumnCollection::Begin() const
```

函数 `Begin`：按参数完成对应操作。

- 返回：操作结果。
#### `End`（方法）

```cpp
inline Collections::List<DataColumn>::ConstIterator DataColumnCollection::End() const
```

函数 `End`：按参数完成对应操作。

- 返回：操作结果。
#### `~DataTable`（方法）

```cpp
inline DataTable::~DataTable()
```

函数 `~DataTable`：按参数完成对应操作。

- 返回：操作结果。
#### `DisposeRows`（方法）

```cpp
inline void DataTable::DisposeRows() noexcept
```

函数 `DisposeRows`：按参数完成对应操作。

- 返回：操作结果。
#### `DataTable`（方法）

```cpp
inline DataTable::DataTable(DataTable&& other) noexcept : name(std::move(other.name)) , nameSpace(std::move(other.nameSpace)) , caseSensitive(other.caseSensitive) , columns(std::move(other.columns)) , rowCollection(this) , primaryKey(std::move(other.primaryKey)) , dataSet(nullptr)
```

函数 `DataTable`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DataTable& DataTable::operator=(DataTable&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `IndexOfColumn`（方法）

```cpp
inline SizeType DataTable::IndexOfColumn(const String& columnName) const
```

函数 `IndexOfColumn`：按参数完成对应操作。

- 参数 `columnName`：输入参数 `columnName`。
- 返回：操作结果。
#### `ColumnName`（方法）

```cpp
inline const String& DataTable::ColumnName(SizeType index) const
```

函数 `ColumnName`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `SetPrimaryKey`（方法）

```cpp
inline void DataTable::SetPrimaryKey(std::initializer_list<SizeType> columnIndices)
```

函数 `SetPrimaryKey`：按参数完成对应操作。

- 参数 `columnIndices`：输入参数 `columnIndices`。
- 返回：操作结果。
#### `SetPrimaryKey`（方法）

```cpp
inline void DataTable::SetPrimaryKey(std::initializer_list<const char*> columnNames)
```

函数 `SetPrimaryKey`：按参数完成对应操作。

- 参数 `columnNames`：输入参数 `columnNames`。
- 返回：操作结果。
#### `NewRow`（方法）

```cpp
inline DataRow* DataTable::NewRow()
```

函数 `NewRow`：按参数完成对应操作。

- 返回：操作结果。
#### `ValidateRow`（方法）

```cpp
inline void DataTable::ValidateRow(const DataRow& row, const DataRow* ignore) const
```

函数 `ValidateRow`：按参数完成对应操作。

- 参数 `row`：输入参数 `row`。
- 参数 `ignore`：输入参数 `ignore`。
- 返回：操作结果。
#### `Coerce`（方法）

```cpp
inline DataValue DataTable::Coerce(SizeType columnIndex, const DataValue& value) const
```

函数 `Coerce`：按参数完成对应操作。

- 参数 `columnIndex`：输入参数 `columnIndex`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `RemoveDetachedRow`（方法）

```cpp
inline void DataTable::RemoveDetachedRow(DataRow* row)
```

函数 `RemoveDetachedRow`：按参数完成对应操作。

- 参数 `row`：输入参数 `row`。
- 返回：操作结果。
#### `InsertRow`（方法）

```cpp
inline void DataTable::InsertRow(DataRow* row, bool acceptChanges)
```

函数 `InsertRow`：按参数完成对应操作。

- 参数 `row`：输入参数 `row`。
- 参数 `acceptChanges`：输入参数 `acceptChanges`。
- 返回：操作结果。
#### `HasChanges`（方法）

```cpp
inline bool DataTable::HasChanges() const
```

函数 `HasChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `AcceptChanges`（方法）

```cpp
inline void DataTable::AcceptChanges()
```

函数 `AcceptChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `RejectChanges`（方法）

```cpp
inline void DataTable::RejectChanges()
```

函数 `RejectChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void DataTable::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `CopySchemaInto`（方法）

```cpp
inline void DataTable::CopySchemaInto(DataTable& target) const
```

函数 `CopySchemaInto`：按参数完成对应操作。

- 参数 `target`：输入参数 `target`。
- 返回：操作结果。
#### `Clone`（方法）

```cpp
inline DataTable DataTable::Clone() const
```

函数 `Clone`：按参数完成对应操作。

- 返回：操作结果。
#### `CloneRow`（方法）

```cpp
inline DataRow* DataTable::CloneRow(const DataRow& source) const
```

函数 `CloneRow`：按参数完成对应操作。

- 参数 `source`：输入参数 `source`。
- 返回：操作结果。
#### `Copy`（方法）

```cpp
inline DataTable DataTable::Copy() const
```

函数 `Copy`：按参数完成对应操作。

- 返回：操作结果。
#### `GetChanges`（方法）

```cpp
inline DataTable DataTable::GetChanges() const
```

函数 `GetChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `Merge`（方法）

```cpp
inline void DataTable::Merge(const DataTable& other)
```

函数 `Merge`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Select`（方法）

```cpp
inline Collections::List<DataRow*> DataTable::Select() const
```

函数 `Select`：按参数完成对应操作。

- 返回：操作结果。
#### `Select`（方法）

```cpp
inline Collections::List<DataRow*> DataTable::Select(const String& filter, const String& sort) const
```

函数 `Select`：按参数完成对应操作。

- 参数 `filter`：输入参数 `filter`。
- 参数 `sort`：输入参数 `sort`。
- 返回：操作结果。
#### `Compute`（方法）

```cpp
inline DataValue DataTable::Compute(const String& expression, const String& filter) const
```

函数 `Compute`：按参数完成对应操作。

- 参数 `expression`：输入参数 `expression`。
- 参数 `filter`：输入参数 `filter`。
- 返回：操作结果。
#### `DefaultView`（方法）

```cpp
inline DataView DataTable::DefaultView() const
```

函数 `DefaultView`：按参数完成对应操作。

- 返回：操作结果。
#### `CreateDataReader`（方法）

```cpp
inline DataTableReader DataTable::CreateDataReader() const
```

函数 `CreateDataReader`：按参数完成对应操作。

- 返回：操作结果。
#### `Refresh`（方法）

```cpp
inline void DataView::Refresh()
```

函数 `Refresh`：按参数完成对应操作。

- 返回：操作结果。
#### `ToTable`（方法）

```cpp
inline DataTable DataView::ToTable(const String& tableName) const
```

函数 `ToTable`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `Advance`（方法）

```cpp
inline void Implementation::RowFilterParser::Advance()
```

函数 `Advance`：按参数完成对应操作。

- 返回：操作结果。
#### `ResolveColumn`（方法）

```cpp
inline SizeType Implementation::RowFilterParser::ResolveColumn(const String& name) const
```

函数 `ResolveColumn`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `LikeMatch`（方法）

```cpp
inline bool Implementation::RowFilterParser::LikeMatch(const String& text, const String& pattern, bool ignoreCase)
```

函数 `LikeMatch`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `ignoreCase`：输入参数 `ignoreCase`。
- 返回：操作结果。
#### `ParseLiteral`（方法）

```cpp
inline DataValue Implementation::RowFilterParser::ParseLiteral()
```

函数 `ParseLiteral`：按参数完成对应操作。

- 返回：操作结果。
#### `ParseComparison`（方法）

```cpp
inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseComparison(SizeType columnIndex)
```

解析并生成比较运算谓词（=、<>、<、<=、>、>=）。

- 参数 `columnIndex`：左值列的序号。
- 返回：按运算符求值的谓词；任一侧为 DBNull 时恒为 false。
#### `ParseIsNull`（方法）

```cpp
inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseIsNull(SizeType columnIndex, bool negated)
```

解析 IS [NOT] NULL 条件。

- 参数 `columnIndex`：目标列序号。
- 参数 `negated`：true 表示 IS NOT NULL。
- 返回：判断单元格是否为空的谓词。
#### `ParseLike`（方法）

```cpp
inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseLike(SizeType columnIndex, bool negated)
```

解析 [NOT] LIKE 模式匹配条件。

- 参数 `columnIndex`：目标列序号。
- 参数 `negated`：true 表示 NOT LIKE。
- 返回：按通配符模式匹配的谓词；模式必须是文本字面量。
#### `ParsePrimary`（方法）

```cpp
inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParsePrimary()
```

解析括号、列名条件或常量表达式。

- 返回：基础谓词。
#### `ParseNot`（方法）

```cpp
inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseNot()
```

函数 `ParseNot`：按参数完成对应操作。

- 返回：操作结果。
#### `ParseAnd`（方法）

```cpp
inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseAnd()
```

函数 `ParseAnd`：按参数完成对应操作。

- 返回：操作结果。
#### `ParseOr`（方法）

```cpp
inline Implementation::RowFilterParser::Predicate Implementation::RowFilterParser::ParseOr()
```

函数 `ParseOr`：按参数完成对应操作。

- 返回：操作结果。
#### `Count`（方法）

```cpp
inline SizeType DataTableCollection::Count() const noexcept
```

函数 `Count`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DataTable& DataTableCollection::operator[](SizeType index)
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline const DataTable& DataTableCollection::operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DataTable& DataTableCollection::operator[](const String& tableName)
```

函数 `operator`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline const DataTable& DataTableCollection::operator[](const String& tableName) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataTable& DataTableCollection::Add(const String& tableName)
```

函数 `Add`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `Add`（方法）

```cpp
inline DataTable& DataTableCollection::Add(DataTable&& table)
```

函数 `Add`：按参数完成对应操作。

- 参数 `table`：输入参数 `table`。
- 返回：操作结果。
#### `Contains`（方法）

```cpp
inline bool DataTableCollection::Contains(const String& tableName) const
```

函数 `Contains`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `Find`（方法）

```cpp
inline DataTable* DataTableCollection::Find(const String& tableName) const
```

函数 `Find`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `Remove`（方法）

```cpp
inline void DataTableCollection::Remove(const String& tableName)
```

函数 `Remove`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void DataTableCollection::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `DataSet`（方法）

```cpp
inline DataSet::DataSet(DataSet&& other) noexcept : name(std::move(other.name)) , tables(std::move(other.tables)) , relations(std::move(other.relations))
```

函数 `DataSet`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
inline DataSet& DataSet::operator=(DataSet&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `~DataSet`（方法）

```cpp
inline DataSet::~DataSet()
```

函数 `~DataSet`：按参数完成对应操作。

- 返回：操作结果。
#### `FindTable`（方法）

```cpp
inline DataTable* DataSet::FindTable(const String& tableName) const
```

函数 `FindTable`：按参数完成对应操作。

- 参数 `tableName`：输入参数 `tableName`。
- 返回：操作结果。
#### `AddRelation`（方法）

```cpp
inline DataRelation& DataSet::AddRelation(const String& relationName, const String& parentTableName, const String& parentColumnName, const String& childTableName, const String& childColumnName)
```

函数 `AddRelation`：按参数完成对应操作。

- 参数 `relationName`：输入参数 `relationName`。
- 参数 `parentTableName`：输入参数 `parentTableName`。
- 参数 `parentColumnName`：输入参数 `parentColumnName`。
- 参数 `childTableName`：输入参数 `childTableName`。
- 参数 `childColumnName`：输入参数 `childColumnName`。
- 返回：操作结果。
#### `AcceptChanges`（方法）

```cpp
inline void DataSet::AcceptChanges()
```

函数 `AcceptChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `RejectChanges`（方法）

```cpp
inline void DataSet::RejectChanges()
```

函数 `RejectChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `Clear`（方法）

```cpp
inline void DataSet::Clear()
```

函数 `Clear`：按参数完成对应操作。

- 返回：操作结果。
#### `HasChanges`（方法）

```cpp
inline bool DataSet::HasChanges() const
```

函数 `HasChanges`：按参数完成对应操作。

- 返回：操作结果。
#### `Clone`（方法）

```cpp
inline DataSet DataSet::Clone() const
```

函数 `Clone`：按参数完成对应操作。

- 返回：操作结果。
#### `Copy`（方法）

```cpp
inline DataSet DataSet::Copy() const
```

函数 `Copy`：按参数完成对应操作。

- 返回：操作结果。
## ASL/Data/DataValue.h

#### `DataException`（类型）

```cpp
class DataException : public Runtime::SystemException {
```

类型 `DataException`：职责与用法见下列公开成员。

#### `DataException::DataException`（方法）

```cpp
DataException() noexcept : Runtime::SystemException(String("Data error"))
```

提供 `DataException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataException::DataException`（方法）

```cpp
explicit DataException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `DataException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConstraintException`（类型）

```cpp
class ConstraintException : public DataException {
```

类型 `ConstraintException`：职责与用法见下列公开成员。

#### `ConstraintException::ConstraintException`（方法）

```cpp
explicit ConstraintException(String text) noexcept : DataException(std::move(text))
```

提供 `ConstraintException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DuplicateNameException`（类型）

```cpp
class DuplicateNameException : public DataException {
```

类型 `DuplicateNameException`：职责与用法见下列公开成员。

#### `DuplicateNameException::DuplicateNameException`（方法）

```cpp
explicit DuplicateNameException(String text) noexcept : DataException(std::move(text))
```

提供 `DuplicateNameException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NoNullAllowedException`（类型）

```cpp
class NoNullAllowedException : public ConstraintException {
```

类型 `NoNullAllowedException`：职责与用法见下列公开成员。

#### `NoNullAllowedException::NoNullAllowedException`（方法）

```cpp
explicit NoNullAllowedException(String text) noexcept : ConstraintException(std::move(text))
```

提供 `NoNullAllowedException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ReadOnlyException`（类型）

```cpp
class ReadOnlyException : public DataException {
```

类型 `ReadOnlyException`：职责与用法见下列公开成员。

#### `ReadOnlyException::ReadOnlyException`（方法）

```cpp
explicit ReadOnlyException(String text) noexcept : DataException(std::move(text))
```

执行 `ReadOnlyException` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DeletedRowInaccessibleException`（类型）

```cpp
class DeletedRowInaccessibleException : public DataException {
```

类型 `DeletedRowInaccessibleException`：职责与用法见下列公开成员。

#### `DeletedRowInaccessibleException::DeletedRowInaccessibleException`（方法）

```cpp
explicit DeletedRowInaccessibleException(String text) noexcept : DataException(std::move(text))
```

提供 `DeletedRowInaccessibleException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RowNotInTableException`（类型）

```cpp
class RowNotInTableException : public DataException {
```

类型 `RowNotInTableException`：职责与用法见下列公开成员。

#### `RowNotInTableException::RowNotInTableException`（方法）

```cpp
explicit RowNotInTableException(String text) noexcept : DataException(std::move(text))
```

提供 `RowNotInTableException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataRowState`（类型）

```cpp
enum class DataRowState : UInt8 {
```

类型 `DataRowState`：职责与用法见下列公开成员。

#### `Detached`（枚举值）

```cpp
Detached = 1
```

枚举值 `Detached`。

#### `Unchanged`（枚举值）

```cpp
Unchanged = 2
```

枚举值 `Unchanged`。

#### `Added`（枚举值）

```cpp
Added = 4
```

枚举值 `Added`。

#### `Deleted`（枚举值）

```cpp
Deleted = 8
```

枚举值 `Deleted`。

#### `Modified`（枚举值）

```cpp
Modified = 16
```

枚举值 `Modified`。

#### `DataRowStateName`（方法）

```cpp
inline const char* DataRowStateName(DataRowState state) noexcept
```

执行 `DataRowStateName` 定义的操作；具体语义见实现。

- 参数 `state`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataType`（类型）

```cpp
enum class DataType : UInt8 {
```

类型 `DataType`：职责与用法见下列公开成员。

#### `Object`（枚举值）

```cpp
Object = 0
```

枚举值 `Object`。

#### `Boolean`（枚举值）

```cpp
Boolean
```

枚举值 `Boolean`。

#### `Int16`（枚举值）

```cpp
Int16
```

枚举值 `Int16`。

#### `Int32`（枚举值）

```cpp
Int32
```

枚举值 `Int32`。

#### `Int64`（枚举值）

```cpp
Int64
```

枚举值 `Int64`。

#### `UInt32`（枚举值）

```cpp
UInt32
```

枚举值 `UInt32`。

#### `UInt64`（枚举值）

```cpp
UInt64
```

枚举值 `UInt64`。

#### `Single`（枚举值）

```cpp
Single
```

枚举值 `Single`。

#### `Double`（枚举值）

```cpp
Double
```

枚举值 `Double`。

#### `Decimal`（枚举值）

```cpp
Decimal
```

枚举值 `Decimal`。

#### `Text`（枚举值）

```cpp
Text
```

枚举值 `Text`。

#### `DateTime`（枚举值）

```cpp
DateTime
```

枚举值 `DateTime`。

#### `DataTypeName`（方法）

```cpp
inline const char* DataTypeName(DataType type) noexcept
```

执行 `DataTypeName` 定义的操作；具体语义见实现。

- 参数 `type`：类型标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValueKind`（类型）

```cpp
enum class DataValueKind : UInt8 {
```

类型 `DataValueKind`：职责与用法见下列公开成员。

#### `Null`（枚举值）

```cpp
Null = 0
```

枚举值 `Null`。

#### `Boolean`（枚举值）

```cpp
Boolean
```

枚举值 `Boolean`。

#### `Integer`（枚举值）

```cpp
Integer
```

枚举值 `Integer`。

#### `Number`（枚举值）

```cpp
Number
```

枚举值 `Number`。

#### `Text`（枚举值）

```cpp
Text
```

枚举值 `Text`。

#### `DateTime`（枚举值）

```cpp
DateTime
```

枚举值 `DateTime`。

#### `IdentifierEquals`（方法）

```cpp
inline bool IdentifierEquals(const String& left, const String& right, bool ignoreCase) noexcept
```

函数 `IdentifierEquals`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 参数 `ignoreCase`：输入参数 `ignoreCase`。
- 返回：操作结果。
#### `TryParseInt64`（方法）

```cpp
inline bool TryParseInt64(const String& text, Int64& result) noexcept
```

尝试完成 `TryParseInt64` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `TryParseDouble`（方法）

```cpp
inline bool TryParseDouble(const String& text, double& result) noexcept
```

尝试完成 `TryParseDouble` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `DataValue`（类型）

```cpp
class DataValue {
```

类型 `DataValue`：职责与用法见下列公开成员。

#### `DataValue::DataValue`（方法）

```cpp
DataValue()
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::Null`（方法）

```cpp
static DataValue Null()
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(bool value) : valueKind(DataValueKind::Boolean)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(Int16 value) : valueKind(DataValueKind::Integer)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(Int32 value) : valueKind(DataValueKind::Integer)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(Int64 value) : valueKind(DataValueKind::Integer)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(UInt16 value) : valueKind(DataValueKind::Integer)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(UInt32 value) : valueKind(DataValueKind::Integer)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(UInt64 value) : valueKind(DataValueKind::Integer)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(float value) : valueKind(DataValueKind::Number)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(double value) : valueKind(DataValueKind::Number)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(const char* value) : valueKind(value == nullptr ? DataValueKind::Null : DataValueKind::Text) , text(value == nullptr ? String() : String(value))
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(const String& value) : valueKind(DataValueKind::Text), text(value)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(String&& value) : valueKind(DataValueKind::Text), text(std::move(value))
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(const DateTime& value) : valueKind(DataValueKind::DateTime), dateTime(value)
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(DateTime&& value) : valueKind(DataValueKind::DateTime), dateTime(std::move(value))
```

提供 `DataValue` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(const DataValue&)
```

函数 `DataValue`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const DataValue&`。
- 返回：操作结果。
#### `DataValue::DataValue`（方法）

```cpp
DataValue(DataValue&&) noexcept
```

函数 `DataValue`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `DataValue&&`。
- 返回：操作结果。
#### `DataValue::operator`（方法）

```cpp
DataValue& operator=(const DataValue&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `DataValue::operator`（方法）

```cpp
DataValue& operator=(DataValue&&) noexcept
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `DataValue::~DataValue`（方法）

```cpp
~DataValue()
```

提供 `~DataValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::Kind`（方法）

```cpp
DataValueKind Kind() const noexcept
```

提供 `Kind` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DataValue::IsNumeric`（方法）

```cpp
bool IsNumeric() const noexcept
```

判断 `IsNumeric` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DataValue::AsBoolean`（方法）

```cpp
bool AsBoolean() const
```

提供 `AsBoolean` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::AsInt64`（方法）

```cpp
Int64 AsInt64() const
```

提供 `AsInt64` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::AsInt32`（方法）

```cpp
Int32 AsInt32() const
```

提供 `AsInt32` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::AsDouble`（方法）

```cpp
double AsDouble() const
```

提供 `AsDouble` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::AsString`（方法）

```cpp
String AsString() const
```

提供 `AsString` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::AsDateTime`（方法）

```cpp
DateTime AsDateTime() const
```

提供 `AsDateTime` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DataValue::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DataValue::CompareTo`（方法）

```cpp
int CompareTo(const DataValue& other) const
```

SQL 风格比较：Null 视为最小；数值跨 Integer/Number 比较；Text 按序数比较

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `DataValue::operator`（方法）

```cpp
bool operator==(const DataValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DataValue::operator`（方法）

```cpp
bool operator!=(const DataValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DataValue::operator`（方法）

```cpp
bool operator<(const DataValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DataValue::operator`（方法）

```cpp
bool operator<=(const DataValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DataValue::operator`（方法）

```cpp
bool operator>(const DataValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `DataValue::operator`（方法）

```cpp
bool operator>=(const DataValue& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
## ASL/Data/DatasetSplit.h

#### `DatasetSplit`（类型）

```cpp
class DatasetSplit final {
```

数据集顺序切分工具。

#### `DatasetSplit::DatasetSplit`（方法）

```cpp
DatasetSplit()
```

静态类，禁止实例化。

#### `DatasetSplit::Split`（方法）

```cpp
static bool Split(SizeType count, SizeType trainCount, SizeType* trainOutput, SizeType* testOutput, SizeType& trainOutCount, SizeType& testOutCount) noexcept
```

把 0..count-1 切分为前 trainCount 个训练下标与其余测试下标。

- 参数 `count`：总样本数。
- 参数 `trainCount`：训练样本数。
- 参数 `trainOutput`：训练下标输出。
- 参数 `testOutput`：测试下标输出。
- 参数 `trainOutCount`：输出训练数量。
- 参数 `testOutCount`：输出测试数量。
- 返回：参数合法返回 true。
## ASL/Data/DeterministicShuffle.h

#### `DeterministicShuffle`（类型）

```cpp
class DeterministicShuffle final {
```

确定性 Fisher-Yates 洗牌工具。

#### `DeterministicShuffle::DeterministicShuffle`（方法）

```cpp
DeterministicShuffle()
```

静态类，禁止实例化。

#### `DeterministicShuffle::Apply`（方法）

```cpp
static SizeType Apply(Int32* data, SizeType count, UInt32 seed)
```

使用 xorshift32 对数组做可复现的原地洗牌。

- 参数 `data`：待洗牌数组。
- 参数 `count`：元素个数。
- 参数 `seed`：随机种子，0 使用默认非零种子。
- 返回：元素个数。
## ASL/Data/GroupIndices.h

#### `GroupIndices`（类型）

```cpp
class GroupIndices final {
```

键值分组编号工具工具。

#### `GroupIndices::GroupIndices`（方法）

```cpp
GroupIndices()
```

静态类，禁止实例化。

#### `GroupIndices::Assign`（方法）

```cpp
static SizeType Assign(const Int32* keys, SizeType count, Int32* groupIds)
```

为每个键分配按首次出现顺序递增的组号。

- 参数 `keys`：键数组。
- 参数 `count`：元素个数。
- 参数 `groupIds`：输出组号数组。
- 返回：不同组的数量；参数非法返回 0。
#### `GroupIndices::CountDistinct`（方法）

```cpp
static SizeType CountDistinct(const Int32* keys, SizeType count)
```

统计不同键的数量。

- 参数 `keys`：键数组。
- 参数 `count`：元素个数。
- 返回：不同键数量。
#### `GroupIndices::FirstIndexPerGroup`（方法）

```cpp
static SizeType FirstIndexPerGroup(const Int32* keys, SizeType count, SizeType* firstIndices, SizeType capacity)
```

输出每个组首次出现的下标。

- 参数 `keys`：键数组。
- 参数 `count`：元素个数。
- 参数 `firstIndices`：输出数组。
- 参数 `capacity`：输出容量。
- 返回：组数；容量不足返回 0。
#### `GroupIndices::Validate`（方法）

```cpp
static bool Validate(const Int32* keys, SizeType count, const Int32* groupIds)
```

校验组号是否连续且与键一致。

- 参数 `keys`：键数组。
- 参数 `count`：元素个数。
- 参数 `groupIds`：组号数组。
- 返回：一致返回 true。
## ASL/Data/HistogramBins.h

#### `HistogramBins`（类型）

```cpp
class HistogramBins final {
```

等宽直方图分桶工具。

#### `HistogramBins::HistogramBins`（方法）

```cpp
HistogramBins()
```

静态类，禁止实例化。

#### `HistogramBins::Build`（方法）

```cpp
static SizeType Build(const Int32* data, SizeType count, Int32 minVal, Int32 maxVal, SizeType bins, SizeType* output)
```

把闭区间 [minVal, maxVal] 均匀划分为 bins 个桶并统计频数。

- 参数 `data`：输入整数数组。
- 参数 `count`：元素个数。
- 参数 `minVal`：统计下界（含）。
- 参数 `maxVal`：统计上界（含）。
- 参数 `bins`：桶数量。
- 参数 `output`：频数数组，长度至少为 bins（先清零）。
- 返回：落入区间的元素个数；参数非法返回 0。
## ASL/Data/MaskRows.h

#### `MaskRows`（类型）

```cpp
class MaskRows final {
```

行掩码筛选工具。

#### `MaskRows::MaskRows`（方法）

```cpp
MaskRows()
```

静态类，禁止实例化。

#### `MaskRows::Select`（方法）

```cpp
static SizeType Select(const StringView* rows, SizeType rowCount, const UInt8* keep, SizeType keepCount, Collections::List<StringView>& output)
```

按掩码保留行。

- 参数 `rows`：行视图数组。
- 参数 `rowCount`：行数。
- 参数 `keep`：掩码数组（非零保留）。
- 参数 `keepCount`：掩码长度（不足视为不保留）。
- 参数 `output`：输出行列表（先清空）。
- 返回：保留行数。
## ASL/Data/MaskText.h

#### `MaskText`（类型）

```cpp
class MaskText final {
```

文本掩码工具。

#### `MaskText::MaskText`（方法）

```cpp
MaskText()
```

静态类，禁止实例化。

#### `MaskText::Mask`（方法）

```cpp
static SizeType Mask(StringView input, SizeType keepStart, SizeType keepEnd, char mask, String& output)
```

保留首尾字符，中间替换为掩码。

- 参数 `input`：原文。
- 参数 `keepStart`：保留开头字符数。
- 参数 `keepEnd`：保留结尾字符数。
- 参数 `mask`：掩码字符。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出长度（与输入等长）。
## ASL/Data/MatrixStatsKernels.h

#### `MatrixStatsKernels`（类型）

```cpp
class MatrixStatsKernels final {
```

矩阵统计与归一化内核工具。

#### `MatrixStatsKernels::MatrixStatsKernels`（方法）

```cpp
MatrixStatsKernels()
```

静态类，禁止实例化。

#### `MatrixStatsKernels::RowMin`（方法）

```cpp
static SizeType RowMin(const Int32* matrix, SizeType rows, SizeType cols, Int32* output) noexcept
```

计算每行最小值。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `output`：输出数组，长度至少 rows。
- 返回：输出行数；参数非法返回 0。
#### `MatrixStatsKernels::RowMax`（方法）

```cpp
static SizeType RowMax(const Int32* matrix, SizeType rows, SizeType cols, Int32* output) noexcept
```

计算每行最大值。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `output`：输出数组，长度至少 rows。
- 返回：输出行数；参数非法返回 0。
#### `MatrixStatsKernels::ColumnSum`（方法）

```cpp
static SizeType ColumnSum(const Int32* matrix, SizeType rows, SizeType cols, Int64* output) noexcept
```

计算每列和（64 位累加）。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `output`：输出数组，长度至少 cols。
- 返回：输出列数；参数非法返回 0。
#### `MatrixStatsKernels::TotalSum`（方法）

```cpp
static Int64 TotalSum(const Int32* matrix, SizeType rows, SizeType cols) noexcept
```

计算矩阵所有元素总和。

- 参数 `matrix`：行主序矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 返回：总和；参数非法返回 0。
#### `MatrixStatsKernels::NormalizeMinMax`（方法）

```cpp
static SizeType NormalizeMinMax(const Int32* data, SizeType count, Int32 low, Int32 high, Int32* output) noexcept
```

把数组线性映射到 [low, high] 区间。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `low`：输出下界。
- 参数 `high`：输出上界。
- 参数 `output`：输出数组。
- 返回：输出元素个数；空数组返回 0。
## ASL/Data/MatrixTransposeKernels.h

#### `MatrixTransposeKernels`（类型）

```cpp
class MatrixTransposeKernels final {
```

矩阵转置与对称性检查内核内核。

#### `MatrixTransposeKernels::MatrixTransposeKernels`（方法）

```cpp
MatrixTransposeKernels()
```

静态类，禁止实例化。

#### `MatrixTransposeKernels::Transpose`（方法）

```cpp
static void Transpose(const Int32* source, SizeType rows, SizeType cols, Int32* target) noexcept
```

将行优先矩阵转置写入目标矩阵。

- 参数 `source`：源矩阵。
- 参数 `rows`：源行数。
- 参数 `cols`：源列数。
- 参数 `target`：目标矩阵（cols×rows）。
- 返回：无返回值。
#### `MatrixTransposeKernels::IsSymmetricSquare`（方法）

```cpp
static bool IsSymmetricSquare(const Int32* matrix, SizeType size) noexcept
```

判断方阵是否对称。

- 参数 `matrix`：输入方阵。
- 参数 `size`：边长。
- 返回：对称返回 true。
#### `MatrixTransposeKernels::DiagonalSum`（方法）

```cpp
static Int64 DiagonalSum(const Int32* matrix, SizeType size) noexcept
```

求方阵主对角线之和。

- 参数 `matrix`：输入方阵。
- 参数 `size`：边长。
- 返回：对角线之和。
## ASL/Data/MostFrequent.h

#### `MostFrequent`（类型）

```cpp
class MostFrequent final {
```

众数统计工具。

#### `MostFrequent::MostFrequent`（方法）

```cpp
MostFrequent()
```

静态类，禁止实例化。

#### `MostFrequent::Find`（方法）

```cpp
static bool Find(const Int32* data, SizeType count, Int32& key, SizeType& frequency)
```

通过排序归并计数求数组中出现次数最多的元素。

- 参数 `data`：输入整数数组。
- 参数 `count`：元素个数。
- 参数 `key`：输出众数。
- 参数 `frequency`：输出出现次数。
- 返回：非空数组返回 true；并列时返回较小的值。
## ASL/Data/MovingStats.h

#### `MovingStats`（类型）

```cpp
class MovingStats final {
```

滑动窗口均值与极值工具内核。

#### `MovingStats::MovingStats`（方法）

```cpp
MovingStats()
```

静态类，禁止实例化。

#### `MovingStats::Push`（方法）

```cpp
static bool Push(Int64* ring, SizeType capacity, SizeType& head, SizeType& count, Int64& sum, Int64 value)
```

写入样本并维护窗口总和。

- 参数 `ring`：环形缓冲。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：当前数量。
- 参数 `sum`：窗口总和（输入输出）。
- 参数 `value`：新样本。
- 返回：容量非零返回 true。
#### `MovingStats::Mean`（方法）

```cpp
static double Mean(Int64 sum, SizeType count) noexcept
```

由窗口总和与数量计算均值。

- 参数 `sum`：窗口总和。
- 参数 `count`：样本数。
- 返回：均值。
#### `MovingStats::MinMax`（方法）

```cpp
static bool MinMax(const Int64* ring, SizeType capacity, SizeType head, SizeType count, Int64& minValue, Int64& maxValue) noexcept
```

求窗口内最小与最大值。

- 参数 `ring`：环形缓冲。
- 参数 `capacity`：容量。
- 参数 `head`：队头下标。
- 参数 `count`：样本数。
- 参数 `minValue`：输出最小值。
- 参数 `maxValue`：输出最大值。
- 返回：非空返回 true。
## ASL/Data/OneHotEncoder.h

#### `OneHotEncoder`（类型）

```cpp
class OneHotEncoder final {
```

独热编码与解码工具。

#### `OneHotEncoder::OneHotEncoder`（方法）

```cpp
OneHotEncoder()
```

静态类，禁止实例化。

#### `OneHotEncoder::EncodeRow`（方法）

```cpp
static SizeType EncodeRow(Int32 label, SizeType classes, UInt8* output) noexcept
```

对单个标签编码为一行独热字节。

- 参数 `label`：标签值。
- 参数 `classes`：类别数量。
- 参数 `output`：输出缓冲区，长度至少 classes。
- 返回：写入字节数；标签非法返回 0。
#### `OneHotEncoder::DecodeRow`（方法）

```cpp
static bool DecodeRow(const UInt8* row, SizeType classes, Int32& label) noexcept
```

解码一行独热字节为标签。

- 参数 `row`：独热行字节。
- 参数 `classes`：类别数量。
- 参数 `label`：输出标签。
- 返回：恰有一个 1 返回 true。
#### `OneHotEncoder::Encode`（方法）

```cpp
static SizeType Encode(const Int32* labels, SizeType count, SizeType classes, UInt8* output) noexcept
```

批量编码标签数组为独热矩阵。

- 参数 `labels`：标签数组。
- 参数 `count`：标签个数。
- 参数 `classes`：类别数量。
- 参数 `output`：输出矩阵，容量至少 count * classes。
- 返回：输出总字节数；存在非法标签返回 0。
#### `OneHotEncoder::Decode`（方法）

```cpp
static bool Decode(const UInt8* matrix, SizeType rows, SizeType classes, Int32* labels) noexcept
```

批量解码独热矩阵为标签数组。

- 参数 `matrix`：独热矩阵。
- 参数 `rows`：行数。
- 参数 `classes`：类别数量。
- 参数 `labels`：输出标签数组。
- 返回：每行都合法返回 true。
## ASL/Data/OutlierFilter.h

#### `OutlierFilter`（类型）

```cpp
class OutlierFilter final {
```

区间离群值过滤工具工具。

#### `OutlierFilter::OutlierFilter`（方法）

```cpp
OutlierFilter()
```

静态类，禁止实例化。

#### `OutlierFilter::IsOutlier`（方法）

```cpp
static bool IsOutlier(Int32 value, Int32 low, Int32 high) noexcept
```

判断值是否落在闭区间之外。

- 参数 `value`：输入值。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：越界返回 true。
#### `OutlierFilter::CountInRange`（方法）

```cpp
static SizeType CountInRange(const Int32* data, SizeType count, Int32 low, Int32 high) noexcept
```

统计落在区间内的元素个数。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：区间内元素数。
#### `OutlierFilter::FilterInRange`（方法）

```cpp
static SizeType FilterInRange(const Int32* data, SizeType count, Int32 low, Int32 high, Int32* output) noexcept
```

筛掉区间外元素，保留顺序。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 参数 `output`：输出数组。
- 返回：输出元素个数。
#### `OutlierFilter::ClampOutliers`（方法）

```cpp
static SizeType ClampOutliers(const Int32* data, SizeType count, Int32 low, Int32 high, Int32* output) noexcept
```

把区间外元素钳制到边界。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 参数 `output`：输出数组。
- 返回：输出元素个数。
## ASL/Data/PropertyGraph.h

#### `PropertyGraph`（类型）

```cpp
struct PropertyGraph final {
```

属性图：节点表、边表及其增删、邻接查询与 JSON 往返。 不持有任何外部资源，拷贝即得到独立的图副本。

#### `PropertyGraph::Node`（类型）

```cpp
struct Node final {
```

图节点：唯一 Id 与任意属性包。

#### `PropertyGraph::Node::Id`（字段）

```cpp
UInt64 Id
```

节点标识。

#### `PropertyGraph::Node::Properties`（字段）

```cpp
Serialization::JsonValue Properties
```

节点属性包（可为任意 JsonValue）。

#### `PropertyGraph::Edge`（类型）

```cpp
struct Edge final {
```

图边：唯一 Id、两端节点标识、类别与任意属性包。

#### `PropertyGraph::Edge::Id`（字段）

```cpp
UInt64 Id
```

边标识。

#### `PropertyGraph::Edge::From`（字段）

```cpp
UInt64 From
```

起点节点标识。

#### `PropertyGraph::Edge::To`（字段）

```cpp
UInt64 To
```

终点节点标识。

#### `PropertyGraph::Edge::Kind`（字段）

```cpp
String Kind
```

边类别（可用于邻接过滤）。

#### `PropertyGraph::Edge::Properties`（字段）

```cpp
Serialization::JsonValue Properties
```

边属性包（可为任意 JsonValue）。

#### `PropertyGraph::Nodes`（字段）

```cpp
Collections::List<Node> Nodes
```

节点表（节点 Id 唯一）。

#### `PropertyGraph::Edges`（字段）

```cpp
Collections::List<Edge> Edges
```

边表（边 Id 唯一）。

#### `PropertyGraph::AddNode`（方法）

```cpp
bool AddNode(UInt64 id, const Serialization::JsonValue& properties)
```

新增节点。若节点表中已存在相同 Id 则返回 false，不改动图。

- 参数 `id`：节点标识。
- 参数 `properties`：节点属性包。
- 返回：成功为 true；Id 重复为 false。
#### `PropertyGraph::AddEdge`（方法）

```cpp
bool AddEdge(UInt64 id, UInt64 from, UInt64 to, StringView kind, const Serialization::JsonValue& properties)
```

新增边。边 Id 必须唯一，且起点、终点两个节点都必须已存在； 任一条件不满足则返回 false，不改动图。

- 参数 `id`：边标识。
- 参数 `from`：起点节点标识。
- 参数 `to`：终点节点标识。
- 参数 `kind`：边类别。
- 参数 `properties`：边属性包。
- 返回：成功为 true；Id 重复或端点不存在为 false。
#### `PropertyGraph::Neighbors`（方法）

```cpp
Collections::List<UInt64> Neighbors(UInt64 id, StringView kind = StringView()) const
```

查询节点的邻居：同时考虑 from→to 与 to→from 两个方向。 kind 非空时仅保留类别匹配的边；自环只计入一次。 不存在的节点返回空列表。

- 参数 `id`：中心节点标识。
- 参数 `kind`：要过滤的类别；空串表示不过滤。
- 返回：邻居标识列表。
#### `PropertyGraph::ToJson`（方法）

```cpp
Serialization::JsonValue ToJson() const
```

导出为 {"nodes":[...],"edges":[...]}。每个节点形如 {"id":...,"properties":...}，每条边形如 {"id":...,"from":...,"to":...,"kind":...,"properties":...}。

- 返回：快照 JSON（对象）。
#### `PropertyGraph::TryFromJson`（方法）

```cpp
bool TryFromJson(const Serialization::JsonValue& json)
```

从 ToJson 生成的快照恢复。严格校验：根必须是对象，nodes/edges 必须是 数组；节点须含无符号整数 id 与 properties；边须含无符号整数 id/from/to、 字符串 kind 与 properties；Id 唯一性与端点存在性同样校验。 先全部解析到临时对象，成功后才写回自身；任何失败都不改动自身。

- 参数 `json`：快照 JSON。
- 返回：成功为 true，否则为 false。
## ASL/Data/QueryBuilder.h

#### `SqlDialect`（类型）

```cpp
enum class SqlDialect : UInt8 {
```

生成 SQL 时面向的数据库方言，只影响文本形态（定界符、参数写法、分页），不影响语义。

- 说明：`Generic` 按 ANSI SQL 生成（双引号定界、`@name` 命名参数、`LIMIT/OFFSET`）， 能覆盖大多数遵循标准的库；但 SQL Server 与 MySQL 都不接受这套写法，别拿它当"通用可执行"。 枚举值有显式底层类型，可安全地存进配置或做位运算式的版本判断。
#### `Generic`（枚举值）

```cpp
Generic
```

枚举值 `Generic`。

#### `SqlServer`（枚举值）

```cpp
SqlServer
```

枚举值 `SqlServer`。

#### `PostgreSql`（枚举值）

```cpp
PostgreSql
```

枚举值 `PostgreSql`。

#### `MySql`（枚举值）

```cpp
MySql
```

枚举值 `MySql`。

#### `Sqlite`（枚举值）

```cpp
Sqlite
```

枚举值 `Sqlite`。

#### `IntToText`（方法）

```cpp
inline String IntToText(Int32 value)
```

把非负整数转成十进制文本，供拼接 LIMIT / 参数编号等片段使用。

- 参数 `value`：要转换的值；负数原样带负号输出，调用方应先自行夹取范围。
- 返回：十进制文本，无前导零。
#### `ReplacePlaceholder`（方法）

```cpp
inline String ReplacePlaceholder(const String& text, const String& replacement)
```

把 里所有的 `?` 换成 。

- 参数 `text`：待替换的片段，通常是一段 WHERE 条件。
- 参数 `replacement`：替换成的参数引用（已经是目标方言的写法）。
- 返回：替换后的新串；不含 `?` 时原样返回一份拷贝。
- 说明：不做词法分析：字符串常量或注释里的 `?` 也会被替换，因此条件片段里不要出现含问号的字面量。 多个 `?` 会被替换成同一个引用，正常用法是每个条件只写一个。
#### `NormalizeParameterName`（方法）

```cpp
inline String NormalizeParameterName(const String& name)
```

去掉参数名开头的方言前缀字符（`@ $ ? :`），只留裸名字。

- 参数 `name`：调用方给的名字，可能自带前缀，也可能只有裸名。
- 返回：去掉前缀后的名字；全是前缀字符时返回空串。
- 说明：`SqlParameter::Name` 统一存裸名，前缀由方言决定，避免同一份代码里 出现 `@@p0` 这类双前缀。
#### `SqlDialectInfo`（类型）

```cpp
class SqlDialectInfo final {
```

方言相关的三个纯函数：参数前缀、标识符定界、分页片段。无状态、可任意并发调用。

- 说明：全部为静态函数，不需要实例；失败路径一律返回空串或原样返回，不抛异常。
#### `SqlDialectInfo::ParameterPrefix`（方法）

```cpp
static char ParameterPrefix(SqlDialect dialect) noexcept
```

返回该方言的单个参数前缀字符。

- 返回：`@`（Generic / SqlServer）、`$`（PostgreSql）或 `?`（MySql / Sqlite）。
- 说明：这个字符只说明"参数以什么开头"，不足以还原完整引用：PostgreSql 是带序号的 `$1`（序号从 1 开始，不能用名字拼），MySql / Sqlite 是裸 `?`（没有名字）。 真正生成引用请用 SelectQuery 等构造器，或 `SqlBuilder::Bind`。
#### `SqlDialectInfo::QuoteIdentifier`（方法）

```cpp
static String QuoteIdentifier(SqlDialect dialect, const String& identifier)
```

按方言给标识符加定界符，内部的结束定界符会被加倍转义。

- 参数 `dialect`：目标方言，决定用哪种定界符。
- 参数 `identifier`：原始标识符，允许含空格、关键字、点号等任意字符。
- 返回：形如 `[x]` / `"x"` / ``x`` 的结果。
- 说明：定界符：SqlServer 用方括号，MySql 用反引号，Generic / PostgreSql / Sqlite 用双引号。 `]`、`"`、``` 在内部出现时按 SQL 规范写成两份（如 `a]b` 变成 `[a]]b]`）， 因此特殊字符不会截断标识符。 注意这是**定界不是校验**：任何字符串都能变成一个合法标识符，但不保证对象存在， 也不阻止把 `"x; DROP TABLE t"` 当成一个（不存在的）列名——拿不可信输入当标识符前， 先用 `SqlBuilder::IsSafeIdentifier` 过滤。 传空串会得到一对空定界符（如 `[]`），通常说明调用方漏了赋值，应视为错误。
#### `SqlDialectInfo::LimitClause`（方法）

```cpp
static String LimitClause(SqlDialect dialect, Int32 limit, Int32 offset)
```

生成分页片段，返回值不带前导空格，由调用方决定如何拼接。

- 参数 `dialect`：目标方言。
- 参数 `limit`：最大行数；小于等于 0 表示不限。
- 参数 `offset`：跳过的行数；小于等于 0 视为 0。
- 返回：片段文本； 与 都无效时返回空串。
- 说明：各方言产物： Generic / PostgreSql：`LIMIT m OFFSET n`，offset 为 0 时省略后半段。 MySql：同上。 Sqlite：同上；但只有 offset 时必须补 `LIMIT -1`（SQLite 不接受裸 OFFSET），这里已生成。 SqlServer：`OFFSET n ROWS FETCH NEXT m ROWS ONLY`；只有 offset 时退化为 `OFFSET n ROWS`。 SQL Server 的这套写法**要求语句里已经有 ORDER BY**，否则执行报错；SelectQuery 因此固定把它放在 ORDER BY 之后。没有排序需求时也要显式写一个（哪怕语义上无所谓）。
#### `ParameterReference`（方法）

```cpp
inline String ParameterReference(SqlDialect dialect, SizeType ordinal, const String& bareName)
```

生成第 个（0 基）参数的 SQL 引用，已含目标方言的前缀 / 序号。

- 参数 `dialect`：目标方言。
- 参数 `ordinal`：该参数在整个参数表中的 0 基下标，决定 PostgreSql 的 `$n` 编号。
- 参数 `bareName`：不带前缀的参数名，仅命名参数方言使用。
- 返回：`@p0` / `$1` / `?` 之一。
- 说明：PostgreSql 只接受位置编号（`$1` 从 1 开始），MySql / Sqlite 只接受裸 `?`； 这两种情况下 被忽略，参数名只用于让 SqlParameter 表与位置对齐。
#### `CountPlaceholders`（方法）

```cpp
inline SizeType CountPlaceholders(const String& text) noexcept
```

统计文本里 `?` 的个数，用于校验占位符与值的数量是否匹配。

- 参数 `text`：待统计的 SQL 模板。
- 返回：问号出现次数；同样不做词法分析，字符串常量里的问号会被算进去。
#### `SqlParameter`（类型）

```cpp
struct SqlParameter {
```

一个待绑定的参数：裸名字加文本值。构造器只负责收集，不负责类型与转义。

- 说明：`Name` 不带方言前缀（如 `"p0"`），前缀由 SQL 文本按方言补； 这样同一份参数表可以直接喂给任何方言的语句，不会出现 `@@p0`。 `Value` 是文本形式，调用方必须保证它与目标列的类型匹配（日期格式、小数点、 布尔写 `1/0` 还是 `true/false` 都由调用方决定）。本层不做任何转换， 也不会把值拼进 SQL——正因为如此，值里出现引号、分号、注释符都不构成注入。 需要 NULL 时不能靠空串表达（空串是合法的文本值）；请改用 `WhereRaw("col IS NULL")` 之类的条件，或在使用 Common::DbParameter 时显式给 `DataValue()`。
#### `SqlParameter::Name`（字段）

```cpp
String Name
```

裸参数名（无前缀），如 `p0`；命名方言下与 SQL 中的引用一一对应。

#### `SqlParameter::Value`（字段）

```cpp
String Value
```

参数的文本值，由调用方负责与列类型匹配；不参与 SQL 拼接。

#### `SelectQuery`（类型）

```cpp
class SelectQuery final {
```

单表 SELECT 构造器：列、表、WHERE / GROUP BY / HAVING / ORDER BY、分页，按调用顺序累积。

- 说明：只支持单个 FROM 项（表名 + 可选别名），不做 JOIN 生成；需要 JOIN 时用 `From` 传入 已写好的表表达式（如 `"a JOIN b ON a.id=b.aid"`），或直接用 `SqlBuilder::Bind`。 列、表、别名、ORDER BY / GROUP BY 的标识符在渲染时按方言加定界符；WHERE / HAVING 的 条件片段由调用方撰写，其中的列名不会被自动定界。
#### `SelectQuery::SelectQuery`（方法）

```cpp
explicit SelectQuery(SqlDialect dialect_ = SqlDialect::Generic) : dialect(dialect_)
```

构造一个空查询，方言在构造时固定，之后不可更改。

- 参数 `dialect`：目标方言；默认 `Generic`（ANSI 风格）。
#### `SelectQuery::From`（方法）

```cpp
SelectQuery& From(const String& table, const String& alias = String())
```

设置 FROM 项，可重复调用（后一次覆盖前一次）。

- 参数 `table`：表名，允许含 schema 前缀（会被整体定界）；传空串时 `ToSql` 返回空串。
- 参数 `alias`：可选别名，会生成 `AS 别名`；空串表示不加别名。
- 返回：自身引用，便于链式调用。
#### `SelectQuery::Select`（方法）

```cpp
SelectQuery& Select(const Collections::List<String>& columns)
```

设置投影列，覆盖之前设置的内容。

- 参数 `columns`：列名列表（裸名，渲染时定界）；传空列表表示 `*`。
- 返回：自身引用，便于链式调用。
- 说明：不支持 `COUNT(*)` 这类表达式——它会被当成一个整体标识符而定界。
#### `SelectQuery::Where`（方法）

```cpp
SelectQuery& Where(const String& condition, const String& parameterName, const String& value)
```

追加一个带参数的条件，多个条件之间用 `AND` 连接。

- 参数 `condition`：条件片段，其中的 `?` 会被替换成该方言的参数引用（如 `[x]=?` 变成 `[x]=@p0`）。 片段里的列名由调用方自行撰写与定界，本方法不改写除 `?` 之外的任何字符。
- 参数 `parameterName`：参数名，可带 `@` / `$` / `:` 前缀（会被剥掉），存进参数表时一律是裸名。
- 参数 `value`：参数文本值，只进参数表，绝不拼进 SQL。
- 返回：自身引用，便于链式调用。
- 说明：参数按调用顺序追加，PostgreSql 的 `$n` 编号也按这个顺序生成；因此应先写 WHERE 再写 HAVING， 否则参数编号会与 SQL 中出现的先后不一致（仍然合法，只是可读性差）。 条件里若没有 `?`，该参数仍会进入参数表却不会被 SQL 引用——那是调用方错误， 无参条件请用 `WhereRaw`。
#### `SelectQuery::WhereRaw`（方法）

```cpp
SelectQuery& WhereRaw(const String& condition)
```

追加一个原样拼接的条件，不产生参数。

- 参数 `condition`：完整的条件文本，例如 `"deleted_at IS NULL"`。
- 返回：自身引用，便于链式调用。
- 说明：**危险**：文本原样进入 SQL，不做任何转义或改写。若其中含来自用户的拼接结果， 直接就构成 SQL 注入。只在两种情况下使用：(1) 整个条件是编译期常量； (2) 调用方已把用户输入自己转成参数并显式写过占位符。 能用 `Where` 就别用这个。
#### `SelectQuery::OrderBy`（方法）

```cpp
SelectQuery& OrderBy(const String& column, bool descending = false)
```

追加一个排序项，多个排序项之间用逗号连接。

- 参数 `column`：列名（裸名，渲染时定界）；不接受表达式。
- 参数 `descending`：true 生成 `DESC`，false 生成 `ASC`。
- 返回：自身引用，便于链式调用。
- 说明：SQL Server 的分页片段要求语句带 ORDER BY，`Limit` 之前至少调用一次本方法（或自行保证）。
#### `SelectQuery::GroupBy`（方法）

```cpp
SelectQuery& GroupBy(const String& column)
```

追加一个分组列，多个分组列之间用逗号连接。

- 参数 `column`：列名（裸名，渲染时定界）；不接受 `CASE` 等表达式。
- 返回：自身引用，便于链式调用。
#### `SelectQuery::Having`（方法）

```cpp
SelectQuery& Having(const String& condition, const String& parameterName, const String& value)
```

追加一个 HAVING 条件，占位符契约与 `Where` 完全相同。

- 参数 `condition`：条件片段，含一个 `?`。
- 参数 `parameterName`：参数名（可带前缀，会被剥掉）。
- 参数 `value`：参数文本值。
- 返回：自身引用，便于链式调用。
- 说明：多个 HAVING 条件之间用 `AND` 连接。
#### `SelectQuery::Limit`（方法）

```cpp
SelectQuery& Limit(Int32 count, Int32 offset = 0)
```

设置分页，覆盖之前的设置。

- 参数 `count`：最大行数；小于等于 0 表示不限。
- 参数 `offset`：跳过行数；小于等于 0 视为 0。
- 返回：自身引用，便于链式调用。
- 说明：片段形态由 `SqlDialectInfo::LimitClause` 决定，SQL Server 下会生成 OFFSET ... FETCH 形式。
#### `SelectQuery::ToSql`（方法）

```cpp
String ToSql() const
```

按当前状态渲染完整 SQL。

- 返回：SQL 文本；表名为空时返回空串。
- 说明：本方法不修改对象（可重复调用，结果相同），也不做任何转义以外的事情——参数值不在文本里。 子句顺序固定为 SELECT / FROM / WHERE / GROUP BY / HAVING / ORDER BY / 分页。
#### `SelectQuery::Parameters`（方法）

```cpp
const Collections::List<SqlParameter>& Parameters() const noexcept
```

参数表（只读视图），顺序即 SQL 中参数出现的顺序。

- 返回：内部列表的常量引用，生命周期同本对象；渲染 SQL 不会改变它。
#### `SelectQuery::ParameterCount`（方法）

```cpp
SizeType ParameterCount() const noexcept
```

参数个数，等价于 `Parameters().Count()`。

- 返回：已累积的参数数量；没有任何 Where / Having 时为 0。
#### `InsertQuery`（类型）

```cpp
class InsertQuery final {
```

单行 INSERT 构造器：每调用一次 `Set` 产生一列，并自动占用一个参数名。

- 说明：不支持多行 VALUES、INSERT ... SELECT，也不生成 `DEFAULT` 占位； 只需要部分列时，未列出的列必须由数据库端有默认值。
#### `InsertQuery::InsertQuery`（方法）

```cpp
explicit InsertQuery(const String& table, SqlDialect dialect_ = SqlDialect::Generic) : dialect(dialect_) , targetTable(table)
```

构造一条针对指定表的插入语句。

- 参数 `table`：目标表名，允许含 schema 前缀；空串时 `ToSql` 返回空串。
- 参数 `dialect`：目标方言，默认 `Generic`。
#### `InsertQuery::Set`（方法）

```cpp
InsertQuery& Set(const String& column, const String& value)
```

追加一列及其值，参数名自动取 `p0`、`p1`……

- 参数 `column`：列名（裸名，渲染时定界）。
- 参数 `value`：该列的文本值，只进参数表，不拼进 SQL。
- 返回：自身引用，便于链式调用。
- 说明：列顺序与参数顺序严格按调用顺序一一对应；同一列重复 `Set` 会生成重复的列名， 数据库通常直接报错（本层不去重，保持"你写什么就是什么"）。
#### `InsertQuery::ToSql`（方法）

```cpp
String ToSql() const
```

渲染 `INSERT INTO 表 (列...) VALUES (参数...)`。

- 返回：SQL 文本；表名为空或一个 `Set` 都没有时返回空串（后者无法构成合法语句）。
- 说明：参数引用按方言生成：命名方言得到 `@p0`，PostgreSql 得到 `$1`，MySql / Sqlite 得到 `?`。
#### `InsertQuery::Parameters`（方法）

```cpp
const Collections::List<SqlParameter>& Parameters() const noexcept
```

参数表（只读），顺序与 `Set` 的调用顺序一致。

- 返回：内部列表的常量引用，生命周期同本对象。
#### `UpdateQuery`（类型）

```cpp
class UpdateQuery final {
```

UPDATE 构造器：SET 列表 + 可选 WHERE，参数按调用顺序编号。

- 说明：WHERE 用 `AND` 连接；不调用 `Where` / `WhereRaw` 时 SQL 里没有 WHERE 子句， 会更新整张表——这是合法语句，但通常不是想要的，调用方应自行确认。
#### `UpdateQuery::UpdateQuery`（方法）

```cpp
explicit UpdateQuery(const String& table, SqlDialect dialect_ = SqlDialect::Generic) : dialect(dialect_) , targetTable(table)
```

构造一条针对指定表的更新语句。

- 参数 `table`：目标表名，允许含 schema 前缀；空串时 `ToSql` 返回空串。
- 参数 `dialect`：目标方言，默认 `Generic`。
#### `UpdateQuery::Set`（方法）

```cpp
UpdateQuery& Set(const String& column, const String& value)
```

追加一个 `列=参数` 赋值，参数名自动取 `p0`、`p1`……

- 参数 `column`：列名（裸名，渲染时定界）。
- 参数 `value`：该列的文本值，只进参数表，不拼进 SQL。
- 返回：自身引用，便于链式调用。
#### `UpdateQuery::Where`（方法）

```cpp
UpdateQuery& Where(const String& condition, const String& parameterName, const String& value)
```

追加一个带参数的 WHERE 条件，多个条件之间用 `AND` 连接。

- 参数 `condition`：条件片段，其中的 `?` 会被替换成方言对应的参数引用。
- 参数 `parameterName`：参数名，可带前缀（会被剥掉）。
- 参数 `value`：参数文本值。
- 返回：自身引用，便于链式调用。
- 说明：参数编号接在 SET 参数之后，因此 SET 的 `p0/p1` 不会被 WHERE 覆盖。
#### `UpdateQuery::WhereRaw`（方法）

```cpp
UpdateQuery& WhereRaw(const String& condition)
```

追加一个原样拼接的 WHERE 条件，不产生参数。

- 参数 `condition`：完整条件文本。
- 返回：自身引用，便于链式调用。
- 说明：**危险**：不做任何转义，用户输入直接拼进来就是 SQL 注入。仅用于编译期常量条件， 或调用方已经自行参数化的片段。能用 `Where` 就别用这个。
#### `UpdateQuery::ToSql`（方法）

```cpp
String ToSql() const
```

渲染 `UPDATE 表 SET ... WHERE ...`。

- 返回：SQL 文本。**没有任何 `Set` 时返回空串**——`UPDATE t SET` 不是合法 SQL， 调用方应把空串视为"忘记设置字段"的错误而不是可执行语句。 表名为空时同样返回空串。
#### `UpdateQuery::Parameters`（方法）

```cpp
const Collections::List<SqlParameter>& Parameters() const noexcept
```

参数表（只读），顺序为 SET 在前、WHERE 在后。

- 返回：内部列表的常量引用，生命周期同本对象。
#### `DeleteQuery`（类型）

```cpp
class DeleteQuery final {
```

DELETE 构造器：只生成 `DELETE FROM 表 [WHERE ...]`。

- 说明：不生成 `TRUNCATE`，也不支持 `DELETE ... USING` / 多表删除； 复杂场景请直接写 SQL 再交给 `SqlBuilder::Bind` 处理占位符。
#### `DeleteQuery::DeleteQuery`（方法）

```cpp
explicit DeleteQuery(const String& table, SqlDialect dialect_ = SqlDialect::Generic) : dialect(dialect_) , targetTable(table)
```

构造一条针对指定表的删除语句。

- 参数 `table`：目标表名，允许含 schema 前缀；空串时 `ToSql` 返回空串。
- 参数 `dialect`：目标方言，默认 `Generic`。
#### `DeleteQuery::Where`（方法）

```cpp
DeleteQuery& Where(const String& condition, const String& parameterName, const String& value)
```

追加一个带参数的 WHERE 条件，多个条件之间用 `AND` 连接。

- 参数 `condition`：条件片段，其中的 `?` 会被替换成方言对应的参数引用。
- 参数 `parameterName`：参数名，可带前缀（会被剥掉）。
- 参数 `value`：参数文本值。
- 返回：自身引用，便于链式调用。
#### `DeleteQuery::WhereRaw`（方法）

```cpp
DeleteQuery& WhereRaw(const String& condition)
```

追加一个原样拼接的 WHERE 条件，不产生参数。

- 参数 `condition`：完整条件文本。
- 返回：自身引用，便于链式调用。
- 说明：**危险**：不做任何转义，用户输入直接拼进来就是 SQL 注入。仅用于编译期常量条件， 或调用方已经自行参数化的片段。能用 `Where` 就别用这个。
#### `DeleteQuery::ToSql`（方法）

```cpp
String ToSql() const
```

渲染删除语句。

- 返回：SQL 文本；表名为空时返回空串。**没调用过 `Where` / `WhereRaw` 时生成的是 无 WHERE 的 `DELETE FROM 表`，会清空整张表**——语句合法，但调用方必须自己确认这不是误用。
#### `DeleteQuery::Parameters`（方法）

```cpp
const Collections::List<SqlParameter>& Parameters() const noexcept
```

参数表（只读），顺序即 WHERE 中参数出现的顺序。

- 返回：内部列表的常量引用，生命周期同本对象。
#### `SqlBuilder`（类型）

```cpp
class SqlBuilder final {
```

处理"已经有 SQL 模板"的场景：把通用 `?` 占位符改写成方言写法，并收集参数。

- 说明：这些函数都只做文本替换与列表追加，不解析 SQL、不感知语句类型。 模板里若出现字符串常量或注释中的 `?`，同样会被当作占位符——手写模板时请避开。
#### `SqlBuilder::Bind`（方法）

```cpp
static String Bind(const String& templateSql, SqlDialect dialect, const Collections::List<String>& values, Collections::List<SqlParameter>& parameters)
```

按方言把 `?` 占位符替换为编号参数，并按顺序收集值。

- 参数 `templateSql`：含 `?` 的 SQL 模板；问号个数必须与 一致。
- 参数 `dialect`：目标方言，决定替换成 `@p0`、`$1` 还是保持 `?`。
- 参数 `values`：按占位符出现顺序排列的文本值。
- 参数 `parameters`：输出参数表，新参数追加在已有元素之后，编号接续其 `Count()`。
- 返回：改写后的 SQL；数量不一致时返回空串且不修改 。
- 说明：命名方言（Generic / SqlServer）得到 `@p0`、`@p1`；PostgreSql 得到 `$1`、`$2` （从 1 开始）；MySql / Sqlite 的 SQL 保持 `?` 不变，只把值按顺序塞进参数表。 追加而非清空，是为了让调用方能分多段拼一条语句：第二段调用会自动从 `p3` / `$4` 继续编号。 数量校验在写入前完成，失败时参数表保持原样，便于调用方重试或报错。
#### `SqlBuilder::InList`（方法）

```cpp
static String InList(const Collections::List<String>& values, SqlDialect dialect, Collections::List<SqlParameter>& parameters, const String& prefix = String("p"))
```

把一组值拼成 `IN (...)` 需要的括号列表，每个值占一个参数。

- 参数 `values`：参与 IN 的文本值。
- 参数 `dialect`：目标方言，决定括号里的引用写法。
- 参数 `parameters`：输出参数表，新参数追加在已有元素之后。
- 参数 `prefix`：参数名前缀，默认 `p`，即 `p0`、`p1`……
- 返回：形如 `(@p0,@p1,@p2)` 的片段； 为空时返回空串 （`IN ()` 在所有方言里都是语法错误，调用方应据此跳过整个条件）。
- 说明：值本身只进参数表，不会被拼进括号里，因此不需要对引号做任何处理，天然免疫注入。 编号同样接续 的现有长度，可与 `Bind` 混用。
#### `SqlBuilder::IsSafeIdentifier`（方法）

```cpp
static bool IsSafeIdentifier(const String& identifier) noexcept
```

校验字符串能否安全地当作一个未定界的标识符拼进 SQL。

- 参数 `identifier`：待校验的列名 / 表名。
- 返回：非空且全部字符都属于 ASCII 字母、数字、下划线时返回 true。
- 说明：用于挡住 `a-b`、`a;drop`、`a b`、`a)` 这类会把语句改写出别的结构（或直接语法错误）的输入。 它只做白名单字符检查：通过检查不代表对象存在，也不处理非 ASCII 标识符（中文列名会被拒绝， 那种情况应改用 `SqlDialectInfo::QuoteIdentifier` 定界后再拼）。
## ASL/Data/RankStats.h

#### `RankStats`（类型）

```cpp
class RankStats final {
```

基于排序的百分位与中位数统计。

#### `RankStats::RankStats`（方法）

```cpp
RankStats()
```

静态类，禁止实例化。

#### `RankStats::NearestRank`（方法）

```cpp
static bool NearestRank(const Float64* values, SizeType count, Float64 percentile, Float64& result)
```

计算最近秩百分位数。

- 参数 `values`：样本数组。
- 参数 `count`：样本数。
- 参数 `percentile`：百分位（0..100，越界钳制）。
- 参数 `result`：输出结果。
- 返回：样本非空返回 true。
#### `RankStats::Median`（方法）

```cpp
static bool Median(const Float64* values, SizeType count, Float64& result)
```

计算中位数（偶数个样本取中间两值平均）。

- 参数 `values`：样本数组。
- 参数 `count`：样本数。
- 参数 `result`：输出中位数。
- 返回：样本非空返回 true。
## ASL/Data/RankTransform.h

#### `RankTransform`（类型）

```cpp
class RankTransform final {
```

排名变换、标准化与温莎化工具。

#### `RankTransform::RankTransform`（方法）

```cpp
RankTransform()
```

静态类，禁止实例化。

#### `RankTransform::DenseRank`（方法）

```cpp
static void DenseRank(const Int32* data, SizeType length, SizeType* ranks)
```

计算并列同名次（相同值同名次、名次连续）。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `ranks`：输出名次（从 1 开始）。
- 返回：无返回值。
#### `RankTransform::PercentileRank`（方法）

```cpp
static double PercentileRank(const Int32* data, SizeType length, Int32 value) noexcept
```

求小于等于 value 的元素比例（0..100）。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `value`：目标值。
- 返回：百分比。
#### `RankTransform::Winsorize`（方法）

```cpp
static void Winsorize(Int32* data, SizeType length, SizeType lowIndex, SizeType highIndex)
```

把越界元素钳制到给定排序位置对应的值。

- 参数 `data`：输入数组（原地修改）。
- 参数 `length`：元素个数。
- 参数 `lowIndex`：下分位下标。
- 参数 `highIndex`：上分位下标。
- 返回：无返回值。
## ASL/Data/ReservoirSampleKernels.h

#### `ReservoirSampleKernels`（类型）

```cpp
class ReservoirSampleKernels final {
```

蓄水池抽样与确定性洗牌工具。

#### `ReservoirSampleKernels::ReservoirSampleKernels`（方法）

```cpp
ReservoirSampleKernels()
```

静态类，禁止实例化。

#### `ReservoirSampleKernels::NextRandom`（方法）

```cpp
static UInt32 NextRandom(UInt32& state) noexcept
```

推进 xorshift32 随机状态。

- 参数 `state`：非零状态引用。
- 返回：随机值。
#### `ReservoirSampleKernels::Sample`（方法）

```cpp
static SizeType Sample(const Int32* data, SizeType count, SizeType k, UInt32 seed, Int32* output) noexcept
```

按确定性蓄水池算法抽取 k 个元素。

- 参数 `data`：输入数组。
- 参数 `count`：元素个数。
- 参数 `k`：抽样数量。
- 参数 `seed`：随机种子。
- 参数 `output`：输出缓冲区，容量至少 k。
- 返回：实际抽样数量。
#### `ReservoirSampleKernels::SelectIndices`（方法）

```cpp
static SizeType SelectIndices(SizeType count, SizeType k, UInt32 seed, SizeType* indices) noexcept
```

按确定性蓄水池算法抽取 k 个下标。

- 参数 `count`：总体个数。
- 参数 `k`：抽样数量。
- 参数 `seed`：随机种子。
- 参数 `indices`：输出下标数组。
- 返回：实际抽样数量。
#### `ReservoirSampleKernels::Shuffle`（方法）

```cpp
static SizeType Shuffle(Int32* data, SizeType count, UInt32 seed) noexcept
```

对数组做确定性 Fisher-Yates 洗牌。

- 参数 `data`：数组。
- 参数 `count`：元素个数。
- 参数 `seed`：随机种子。
- 返回：处理元素个数。
## ASL/Data/RowCodecsKernels.h

#### `RowCodecsKernels`（类型）

```cpp
class RowCodecsKernels final {
```

行位图打包与解包内核内核。

#### `RowCodecsKernels::RowCodecsKernels`（方法）

```cpp
RowCodecsKernels()
```

静态类，禁止实例化。

#### `RowCodecsKernels::PackBits`（方法）

```cpp
static void PackBits(const UInt8* row, SizeType count, UInt64* words, SizeType wordCount) noexcept
```

把 0/1 字节行打包为 64 位字。

- 参数 `row`：输入字节行。
- 参数 `count`：元素个数。
- 参数 `words`：输出字数组（先清零）。
- 参数 `wordCount`：字数量。
- 返回：无返回值。
#### `RowCodecsKernels::UnpackBits`（方法）

```cpp
static void UnpackBits(const UInt64* words, SizeType count, UInt8* row) noexcept
```

把位图还原为 0/1 字节行。

- 参数 `words`：输入字数组。
- 参数 `count`：元素个数。
- 参数 `row`：输出字节行。
- 返回：无返回值。
#### `RowCodecsKernels::CountPacked`（方法）

```cpp
static SizeType CountPacked(const UInt64* words, SizeType count) noexcept
```

统计打包位图中置位数量。

- 参数 `words`：输入字数组。
- 参数 `count`：有效位数。
- 返回：置位数。
## ASL/Data/RowMaskApply.h

#### `RowMaskApply`（类型）

```cpp
class RowMaskApply final {
```

行掩码筛选工具。

#### `RowMaskApply::RowMaskApply`（方法）

```cpp
RowMaskApply()
```

静态类，禁止实例化。

#### `RowMaskApply::Apply`（方法）

```cpp
static bool Apply(StringView row, StringView mask, char keepChar, String& output)
```

按等长掩码保留行中对应字符，其余以空格替代。

- 参数 `row`：输入行文本。
- 参数 `mask`：等长掩码文本。
- 参数 `keepChar`：掩码中表示保留的字符，默认 '1'。
- 参数 `output`：输出字符串（先清空）。
- 返回：行与掩码长度一致返回 true。
## ASL/Data/RowMean.h

#### `RowMean`（类型）

```cpp
class RowMean final {
```

矩阵行均值工具。

#### `RowMean::RowMean`（方法）

```cpp
RowMean()
```

静态类，禁止实例化。

#### `RowMean::Compute`（方法）

```cpp
static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* means)
```

计算行主序整数矩阵每一行的均值（向零截断）。

- 参数 `matrix`：行主序矩阵数据。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `means`：输出每行均值数组，长度至少为 rows。
- 返回：输出的行数；行数或列数为 0 返回 0。
## ASL/Data/RowSum.h

#### `RowSum`（类型）

```cpp
class RowSum final {
```

矩阵行和工具。

#### `RowSum::RowSum`（方法）

```cpp
RowSum()
```

静态类，禁止实例化。

#### `RowSum::Compute`（方法）

```cpp
static SizeType Compute(const Int32* matrix, SizeType rows, SizeType cols, Int32* sums)
```

计算行主序矩阵每一行的整数和。

- 参数 `matrix`：行主序矩阵数据。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `sums`：输出每行和数组，长度至少为 rows。
- 返回：输出的行数。
## ASL/Data/RowWindow.h

#### `RowWindow`（类型）

```cpp
class RowWindow final {
```

表格分页窗口计算工具。

#### `RowWindow::RowWindow`（方法）

```cpp
RowWindow()
```

静态类，禁止实例化。

#### `RowWindow::PageCount`（方法）

```cpp
static SizeType PageCount(SizeType total, SizeType pageSize) noexcept
```

计算总页数。

- 参数 `total`：总行数。
- 参数 `pageSize`：每页行数；0 返回 0。
- 返回：页数。
#### `RowWindow::Window`（方法）

```cpp
static void Window(SizeType total, SizeType pageIndex, SizeType pageSize, SizeType& begin, SizeType& count) noexcept
```

计算指定页的起始行与行数。

- 参数 `total`：总行数。
- 参数 `pageIndex`：页号（从 0 开始）。
- 参数 `pageSize`：每页行数。
- 参数 `begin`：输出起始行下标。
- 参数 `count`：输出本页行数；越界页为 0。
## ASL/Data/SparseVectorOps.h

#### `SparseVectorOps`（类型）

```cpp
class SparseVectorOps final {
```

稀疏向量点积与合并工具内核。

#### `SparseVectorOps::SparseVectorOps`（方法）

```cpp
SparseVectorOps()
```

静态类，禁止实例化。

#### `SparseVectorOps::DotProduct`（方法）

```cpp
static Int64 DotProduct(const SizeType* ia, const Int32* va, SizeType na, const SizeType* ib, const Int32* vb, SizeType nb) noexcept
```

计算两个按下标升序存储的稀疏向量点积。

- 参数 `ia`：第一组下标。
- 参数 `va`：第一组值。
- 参数 `na`：第一组非零数。
- 参数 `ib`：第二组下标。
- 参数 `vb`：第二组值。
- 参数 `nb`：第二组非零数。
- 返回：点积结果。
#### `SparseVectorOps::Merge`（方法）

```cpp
static SizeType Merge(const SizeType* ia, const Int32* va, SizeType na, const SizeType* ib, const Int32* vb, SizeType nb, SizeType* outIdx, Int32* outVal, SizeType capacity)
```

合并两个稀疏向量同下标值相加。

- 参数 `ia`：第一组下标。
- 参数 `va`：第一组值。
- 参数 `na`：第一组长度。
- 参数 `ib`：第二组下标。
- 参数 `vb`：第二组值。
- 参数 `nb`：第二组长度。
- 参数 `outIdx`：输出下标。
- 参数 `outVal`：输出值。
- 参数 `capacity`：输出容量。
- 返回：非零项数，容量不足返回 0。
#### `SparseVectorOps::SquaredNorm`（方法）

```cpp
static Int64 SquaredNorm(const Int32* values, SizeType count) noexcept
```

计算非零值平方和。

- 参数 `values`：值数组。
- 参数 `count`：长度。
- 返回：平方和。
## ASL/Data/SqlParser.h

#### `SqlStatementKind`（类型）

```cpp
enum class SqlStatementKind : UInt8 {
```

语句种类。

#### `Select`（枚举值）

```cpp
Select = 0
```

SELECT 查询。

#### `Insert`（枚举值）

```cpp
Insert = 1
```

INSERT 插入。

#### `Update`（枚举值）

```cpp
Update = 2
```

UPDATE 更新。

#### `Delete`（枚举值）

```cpp
Delete = 3
```

DELETE 删除。

#### `SqlLiteralKind`（类型）

```cpp
enum class SqlLiteralKind : UInt8 {
```

字面量种类。

#### `Null`（枚举值）

```cpp
Null = 0
```

NULL。

#### `Boolean`（枚举值）

```cpp
Boolean = 1
```

TRUE / FALSE。

#### `Number`（枚举值）

```cpp
Number = 2
```

数值字面量。

#### `Text`（枚举值）

```cpp
Text = 3
```

单引号字符串。

#### `Identifier`（枚举值）

```cpp
Identifier = 4
```

标识符（列名或表名）。

#### `SqlLiteral`（类型）

```cpp
struct SqlLiteral final {
```

一个 SQL 字面量或标识符。

#### `SqlLiteral::Kind`（字段）

```cpp
SqlLiteralKind Kind = SqlLiteralKind::Null
```

字面量种类。

#### `SqlLiteral::Text`（字段）

```cpp
String Text
```

文本内容；数字用原文保存以避免精度损失。

#### `SqlLiteral::BooleanValue`（字段）

```cpp
bool BooleanValue = false
```

布尔值，仅 `Boolean` 时有效。

#### `SqlLiteral::ToSql`（方法）

```cpp
String ToSql() const
```

生成 SQL 表示。

- 返回：可直接嵌入 SQL 的文本。
#### `SqlExpressionKind`（类型）

```cpp
enum class SqlExpressionKind : UInt8 {
```

表达式节点种类。

#### `Literal`（枚举值）

```cpp
Literal = 0
```

字面量。

#### `Binary`（枚举值）

```cpp
Binary = 1
```

二元运算（含比较与 AND/OR）。

#### `Not`（枚举值）

```cpp
Not = 2
```

一元 NOT。

#### `Group`（枚举值）

```cpp
Group = 3
```

括号包裹的子表达式。

#### `SqlExpression`（类型）

```cpp
struct SqlExpression final {
```

表达式树节点。二元运算的两个操作数存放在 Children 中。

#### `SqlExpression::Kind`（字段）

```cpp
SqlExpressionKind Kind = SqlExpressionKind::Literal
```

节点种类。

#### `SqlExpression::Operator`（字段）

```cpp
String Operator
```

运算符原文（已大写化）；仅二元节点有效。

#### `SqlExpression::Literal`（字段）

```cpp
SqlLiteral Literal
```

字面量；仅叶子节点有效。

#### `SqlExpression::Children`（字段）

```cpp
Collections::List<SqlExpression> Children
```

子节点，二元节点固定两个。

#### `SqlOrderItem`（类型）

```cpp
struct SqlOrderItem final {
```

ORDER BY 的一个排序项。

#### `SqlOrderItem::Column`（字段）

```cpp
String Column
```

排序列名。

#### `SqlOrderItem::Descending`（字段）

```cpp
bool Descending = false
```

是否降序。

#### `SqlStatement`（类型）

```cpp
struct SqlStatement final {
```

一条解析后的 SQL 语句。

#### `SqlStatement::Kind`（字段）

```cpp
SqlStatementKind Kind = SqlStatementKind::Select
```

语句种类。

#### `SqlStatement::Distinct`（字段）

```cpp
bool Distinct = false
```

SELECT：是否 DISTINCT。

#### `SqlStatement::Columns`（字段）

```cpp
Collections::List<String> Columns
```

SELECT 的列；"*" 用字面标识符表示。

#### `SqlStatement::Table`（字段）

```cpp
String Table
```

目标表名。

#### `SqlStatement::Where`（字段）

```cpp
Collections::List<SqlExpression> Where
```

WHERE 表达式；为空表示无条件。

#### `SqlStatement::OrderBy`（字段）

```cpp
Collections::List<SqlOrderItem> OrderBy
```

ORDER BY 项。

#### `SqlStatement::HasLimit`（字段）

```cpp
bool HasLimit = false
```

是否显式写了 LIMIT 子句；true 时 Limit=0 表示返回 0 行而非未指定。

#### `SqlStatement::Limit`（字段）

```cpp
UInt64 Limit
```

LIMIT 值；只有 HasLimit 为 true 时才有意义。

#### `SqlStatement::HasOffset`（字段）

```cpp
bool HasOffset = false
```

是否显式写了 OFFSET 子句。

#### `SqlStatement::Offset`（字段）

```cpp
UInt64 Offset
```

OFFSET 值；只有 HasOffset 为 true 时才有意义。

#### `SqlStatement::Values`（字段）

```cpp
Collections::List<SqlLiteral> Values
```

INSERT 的值列表；UPDATE 的赋值使用 AssignmentColumns/Values。

#### `SqlStatement::AssignmentColumns`（字段）

```cpp
Collections::List<String> AssignmentColumns
```

INSERT 显式列名 / UPDATE 的赋值列名。

#### `SqlStatement::ToSql`（方法）

```cpp
String ToSql() const
```

生成规范化 SQL 文本。

- 返回：关键字大写的等价语句。
#### `SqlParser`（类型）

```cpp
class SqlParser final {
```

把 SQL 文本解析成 `SqlStatement`；无状态。

#### `SqlParser::SqlParser`（方法）

```cpp
explicit SqlParser(const String& sql) : source_(sql)
```

构造解析器。

- 参数 `sql`：完整 SQL 文本。
#### `SqlParser::Parse`（方法）

```cpp
bool Parse(SqlStatement& statement, String& error)
```

解析一条语句。

- 参数 `statement`：输出 AST；失败时清空。
- 参数 `error`：失败原因，带字符偏移。
- 返回：成功返回 true。
## ASL/Data/SqlTypes.h

#### `Runtime::Guid`（别名）

```cpp
using Runtime::Guid
```

别名 `Runtime::Guid`：等价于声明中的目标类型。

#### `SqlTypeException`（类型）

```cpp
class SqlTypeException : public DataException {
```

类型 `SqlTypeException`：职责与用法见下列公开成员。

#### `SqlTypeException::SqlTypeException`（方法）

```cpp
SqlTypeException() noexcept : DataException(String("SQL type error"))
```

提供 `SqlTypeException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlTypeException::SqlTypeException`（方法）

```cpp
explicit SqlTypeException(String text) noexcept : DataException(std::move(text))
```

提供 `SqlTypeException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlNullValueException`（类型）

```cpp
class SqlNullValueException : public SqlTypeException {
```

类型 `SqlNullValueException`：职责与用法见下列公开成员。

#### `SqlNullValueException::SqlNullValueException`（方法）

```cpp
SqlNullValueException() noexcept : SqlTypeException(String("Data is Null."))
```

提供 `SqlNullValueException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlNullValueException::SqlNullValueException`（方法）

```cpp
explicit SqlNullValueException(String text) noexcept : SqlTypeException(std::move(text))
```

提供 `SqlNullValueException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `INullable`（类型）

```cpp
class INullable {
```

可空值契约

#### `INullable::~INullable`（方法）

```cpp
virtual ~INullable()
```

提供 `~INullable` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `INullable::IsNull`（方法）

```cpp
virtual bool IsNull() const
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ThrowNullValue`（方法）

```cpp
inline void ThrowNullValue()
```

函数 `ThrowNullValue`：按参数完成对应操作。

- 返回：操作结果。
#### `SqlBoolean`（方法）

```cpp
SqlBoolean() noexcept
```

提供 `SqlBoolean` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlBoolean`（方法）

```cpp
SqlBoolean(bool value) noexcept : stateValue(value ? 1 : 0)
```

提供 `SqlBoolean` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Null`（方法）

```cpp
static SqlBoolean Null() noexcept
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `True`（方法）

```cpp
static SqlBoolean True() noexcept
```

提供 `True` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `False`（方法）

```cpp
static SqlBoolean False() noexcept
```

提供 `False` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsNull`（方法）

```cpp
bool IsNull() const noexcept override
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsTrue`（方法）

```cpp
bool IsTrue() const noexcept
```

判断 `IsTrue` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsFalse`（方法）

```cpp
bool IsFalse() const noexcept
```

判断 `IsFalse` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Value`（方法）

```cpp
bool Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `bool`（方法）

```cpp
explicit operator bool() const
```

提供 `bool` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Parse`（方法）

```cpp
static SqlBoolean Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `operator`（方法）

```cpp
SqlBoolean operator&(const SqlBoolean& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
SqlBoolean operator|(const SqlBoolean& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
SqlBoolean operator^(const SqlBoolean& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
SqlBoolean operator!() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `operator`（方法）

```cpp
SqlBoolean operator==(const SqlBoolean& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
SqlBoolean operator!=(const SqlBoolean& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Equals`（方法）

```cpp
bool Equals(const SqlBoolean& other) const noexcept
```

不区分 NULL 的相等（便于容器/测试使用）

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `GetHashCode`（方法）

```cpp
Int32 GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `stateValue`（字段）

```cpp
Byte stateValue = 2
```

0 = false，1 = true，2 = null

#### `SqlArithmetic`（类型）

```cpp
class SqlArithmetic : public INullable {
```

类型 `SqlArithmetic`：职责与用法见下列公开成员。

#### `SqlArithmetic::ValueType`（别名）

```cpp
using ValueType = TValue
```

别名 `ValueType`：等价于声明中的目标类型。

#### `SqlArithmetic::SqlArithmetic`（方法）

```cpp
SqlArithmetic() noexcept
```

提供 `SqlArithmetic` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlArithmetic::SqlArithmetic`（方法）

```cpp
SqlArithmetic(TValue value) noexcept : storedValue(value), nullValue(false)
```

提供 `SqlArithmetic` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlArithmetic::Null`（方法）

```cpp
static SqlArithmetic Null() noexcept
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlArithmetic::IsNull`（方法）

```cpp
bool IsNull() const noexcept override
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlArithmetic::Value`（方法）

```cpp
TValue Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlArithmetic::TValue`（方法）

```cpp
explicit operator TValue() const
```

提供 `TValue` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlArithmetic::TryParse`（方法）

```cpp
static bool TryParse(const String& text, SqlArithmetic& result) noexcept
```

尝试完成 `TryParse` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `SqlArithmetic::Parse`（方法）

```cpp
static SqlArithmetic Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlArithmetic::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlArithmetic operator+(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlArithmetic operator-(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlArithmetic operator*(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlArithmetic operator/(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlArithmetic operator%(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlArithmetic operator-() const
```

函数 `operator`：按参数完成对应操作。

- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlBoolean operator==(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlBoolean operator!=(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlBoolean operator<(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlBoolean operator<=(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlBoolean operator>(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::operator`（方法）

```cpp
SqlBoolean operator>=(const SqlArithmetic& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlArithmetic::Equals`（方法）

```cpp
bool Equals(const SqlArithmetic& other) const noexcept
```

不区分 NULL 的相等

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SqlArithmetic::GetHashCode`（方法）

```cpp
Int32 GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SqlByte`（别名）

```cpp
using SqlByte = SqlArithmetic<Byte>
```

别名 `SqlByte`：等价于声明中的目标类型。

#### `SqlInt16`（别名）

```cpp
using SqlInt16 = SqlArithmetic<Int16>
```

别名 `SqlInt16`：等价于声明中的目标类型。

#### `SqlInt32`（别名）

```cpp
using SqlInt32 = SqlArithmetic<Int32>
```

别名 `SqlInt32`：等价于声明中的目标类型。

#### `SqlInt64`（别名）

```cpp
using SqlInt64 = SqlArithmetic<Int64>
```

别名 `SqlInt64`：等价于声明中的目标类型。

#### `SqlSingleTag`（类型）

```cpp
struct SqlSingleTag {}
```

类型 `SqlSingleTag`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag`（类型）

```cpp
struct SqlDoubleTag {}
```

类型 `SqlDoubleTag`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag`（类型）

```cpp
struct SqlMoneyTag {}
```

类型 `SqlMoneyTag`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag`（类型）

```cpp
struct SqlDecimalTag {}
```

类型 `SqlDecimalTag`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlSingle`（别名）

```cpp
using SqlSingle = SqlArithmetic<float, SqlSingleTag>
```

别名 `SqlSingle`：等价于声明中的目标类型。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDouble`（别名）

```cpp
using SqlDouble = SqlArithmetic<double, SqlDoubleTag>
```

别名 `SqlDouble`：等价于声明中的目标类型。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlMoney`（别名）

```cpp
using SqlMoney = SqlArithmetic<double, SqlMoneyTag>
```

别名 `SqlMoney`：等价于声明中的目标类型。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDecimal`（别名）

```cpp
using SqlDecimal = SqlArithmetic<double, SqlDecimalTag>
```

别名 `SqlDecimal`：等价于声明中的目标类型。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString`（类型）

```cpp
class SqlString : public INullable {
```

类型 `SqlString`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::SqlString`（方法）

```cpp
SqlString()
```

提供 `SqlString` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::SqlString`（方法）

```cpp
SqlString(const String& value) : textValue(value), nullValue(false)
```

提供 `SqlString` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::SqlString`（方法）

```cpp
SqlString(const char* value) : textValue(value == nullptr ? String() : String(value)) , nullValue(value == nullptr)
```

提供 `SqlString` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::Null`（方法）

```cpp
static SqlString Null() noexcept
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::IsNull`（方法）

```cpp
bool IsNull() const noexcept override
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::Value`（方法）

```cpp
const String& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::Length`（方法）

```cpp
SizeType Length() const
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::operator`（方法）

```cpp
SqlString operator+(const SqlString& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::operator`（方法）

```cpp
SqlString& operator+=(const SqlString& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::Parse`（方法）

```cpp
static SqlString Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::operator`（方法）

```cpp
SqlBoolean operator==(const SqlString& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::operator`（方法）

```cpp
SqlBoolean operator!=(const SqlString& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::operator`（方法）

```cpp
SqlBoolean operator<(const SqlString& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::operator`（方法）

```cpp
SqlBoolean operator>(const SqlString& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::Equals`（方法）

```cpp
bool Equals(const SqlString& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlString::GetHashCode`（方法）

```cpp
Int32 GetHashCode() const noexcept
```

获取 `GetHashCode` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime`（类型）

```cpp
class SqlDateTime : public INullable {
```

类型 `SqlDateTime`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::SqlDateTime`（方法）

```cpp
SqlDateTime()
```

提供 `SqlDateTime` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::SqlDateTime`（方法）

```cpp
SqlDateTime(const DateTime& value) : storedValue(value), nullValue(false)
```

提供 `SqlDateTime` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::Null`（方法）

```cpp
static SqlDateTime Null() noexcept
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::IsNull`（方法）

```cpp
bool IsNull() const noexcept override
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::Value`（方法）

```cpp
const DateTime& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::Parse`（方法）

```cpp
static SqlDateTime Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::operator`（方法）

```cpp
SqlBoolean operator==(const SqlDateTime& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::operator`（方法）

```cpp
SqlBoolean operator!=(const SqlDateTime& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::operator`（方法）

```cpp
SqlBoolean operator<(const SqlDateTime& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::operator`（方法）

```cpp
SqlBoolean operator>(const SqlDateTime& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlDateTime::Equals`（方法）

```cpp
bool Equals(const SqlDateTime& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary`（类型）

```cpp
class SqlBinary : public INullable {
```

类型 `SqlBinary`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::SqlBinary`（方法）

```cpp
SqlBinary()
```

提供 `SqlBinary` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::SqlBinary`（方法）

```cpp
explicit SqlBinary(Collections::List<Byte> value) : bytes(std::move(value)) , nullValue(false)
```

提供 `SqlBinary` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::Null`（方法）

```cpp
static SqlBinary Null() noexcept
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::IsNull`（方法）

```cpp
bool IsNull() const noexcept override
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::Value`（方法）

```cpp
const Collections::List<Byte>& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::operator`（方法）

```cpp
SqlBinary operator+(const SqlBinary& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::operator`（方法）

```cpp
SqlBoolean operator==(const SqlBinary& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::operator`（方法）

```cpp
SqlBoolean operator!=(const SqlBinary& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlBinary::Equals`（方法）

```cpp
bool Equals(const SqlBinary& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid`（类型）

```cpp
class SqlGuid : public INullable {
```

类型 `SqlGuid`：职责与用法见下列公开成员。

#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::SqlGuid`（方法）

```cpp
SqlGuid()
```

提供 `SqlGuid` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::SqlGuid`（方法）

```cpp
SqlGuid(const Guid& value) : storedValue(value), nullValue(false)
```

提供 `SqlGuid` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::Null`（方法）

```cpp
static SqlGuid Null() noexcept
```

提供 `Null` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::IsNull`（方法）

```cpp
bool IsNull() const noexcept override
```

判断 `IsNull` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::Value`（方法）

```cpp
const Guid& Value() const
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::Parse`（方法）

```cpp
static SqlGuid Parse(const String& text)
```

从输入构造或解析出 `Parse` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::ToString`（方法）

```cpp
String ToString() const
```

返回对象的文本表示；主要用于日志与调试，格式不保证跨版本稳定。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::operator`（方法）

```cpp
SqlBoolean operator==(const SqlGuid& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::operator`（方法）

```cpp
SqlBoolean operator!=(const SqlGuid& other) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `SqlSingleTag::SqlDoubleTag::SqlMoneyTag::SqlDecimalTag::SqlGuid::Equals`（方法）

```cpp
bool Equals(const SqlGuid& other) const noexcept
```

提供 `Equals` 相关的功能；具体语义见实现。

- 参数 `other`：参与比较或合并的另一个对象。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Data/TableColumnCount.h

#### `TableColumnCount`（类型）

```cpp
class TableColumnCount final {
```

表格最大列数检测工具。

#### `TableColumnCount::TableColumnCount`（方法）

```cpp
TableColumnCount()
```

静态类，禁止实例化。

#### `TableColumnCount::Detect`（方法）

```cpp
static SizeType Detect(StringView text, char delimiter)
```

扫描多行定界文本，返回各行列数的最大值。

- 参数 `text`：表格文本。
- 参数 `delimiter`：列分隔符。
- 返回：最大列数；空文本返回 0。
## ASL/Data/TableDedup.h

#### `TableDedup`（类型）

```cpp
class TableDedup final {
```

表格行去重工具。

#### `TableDedup::TableDedup`（方法）

```cpp
TableDedup()
```

静态类，禁止实例化。

#### `TableDedup::UniqueRows`（方法）

```cpp
static SizeType UniqueRows(const StringView* cells, SizeType rows, SizeType columns, Collections::List<SizeType>& keptRows)
```

输出各唯一行的首次出现行号。

- 参数 `cells`：行优先单元格数组。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `keptRows`：输出保留行下标列表（先清空）。
- 返回：唯一行数量。
## ASL/Data/TableFilterKernels.h

#### `TableFilterKernels`（类型）

```cpp
class TableFilterKernels final {
```

表格列统计与行筛选内核工具。

#### `TableFilterKernels::TableFilterKernels`（方法）

```cpp
TableFilterKernels()
```

静态类，禁止实例化。

#### `TableFilterKernels::SumColumn`（方法）

```cpp
static bool SumColumn(const Int32* rows, SizeType rowCount, SizeType cols, SizeType column, Int64& sum) noexcept
```

计算指定列的元素和。

- 参数 `rows`：行主序数据。
- 参数 `rowCount`：行数。
- 参数 `cols`：列数。
- 参数 `column`：列下标。
- 参数 `sum`：输出和。
- 返回：参数合法返回 true。
#### `TableFilterKernels::ColumnNonZeroCount`（方法）

```cpp
static SizeType ColumnNonZeroCount(const Int32* rows, SizeType rowCount, SizeType cols, SizeType column) noexcept
```

统计指定列非零元素个数。

- 参数 `rows`：行主序数据。
- 参数 `rowCount`：行数。
- 参数 `cols`：列数。
- 参数 `column`：列下标。
- 返回：非零个数；参数非法返回 0。
#### `TableFilterKernels::Transpose`（方法）

```cpp
static SizeType Transpose(const Int32* source, SizeType rows, SizeType cols, Int32* destination) noexcept
```

转置整数矩阵。

- 参数 `source`：源矩阵。
- 参数 `rows`：行数。
- 参数 `cols`：列数。
- 参数 `destination`：目标矩阵。
- 返回：写入元素个数。
#### `TableFilterKernels::FindRow`（方法）

```cpp
static SizeType FindRow(const Int32* rows, SizeType rowCount, SizeType cols, const Int32* target) noexcept
```

查找与目标行完全相同的首行下标。

- 参数 `rows`：行主序数据。
- 参数 `rowCount`：行数。
- 参数 `cols`：列数。
- 参数 `target`：目标行。
- 返回：行下标；未找到返回 InvalidIndex。
#### `TableFilterKernels::KeepCells`（方法）

```cpp
static SizeType KeepCells(const StringView* cells, SizeType count, const SizeType* keep, SizeType keepCount, StringView* output) noexcept
```

按列下标列表挑选单元格。

- 参数 `cells`：输入单元格数组。
- 参数 `count`：输入单元格数量。
- 参数 `keep`：要保留的下标数组。
- 参数 `keepCount`：保留数量。
- 参数 `output`：输出数组。
- 返回：输出单元格数量；下标越界返回 0。
## ASL/Data/TableJoinOps.h

#### `TableJoinOps`（类型）

```cpp
class TableJoinOps final {
```

有序键表连接比较工具。

#### `TableJoinOps::TableJoinOps`（方法）

```cpp
TableJoinOps()
```

静态类，禁止实例化。

#### `TableJoinOps::CountMatches`（方法）

```cpp
static SizeType CountMatches(const Int32* left, SizeType nl, const Int32* right, SizeType nr) noexcept
```

统计两有序键数组相等的键对数。

- 参数 `left`：左键数组。
- 参数 `nl`：左长度。
- 参数 `right`：右键数组。
- 参数 `nr`：右长度。
- 返回：匹配对数。
#### `TableJoinOps::CountOnlyLeft`（方法）

```cpp
static SizeType CountOnlyLeft(const Int32* left, SizeType nl, const Int32* right, SizeType nr) noexcept
```

统计仅在左表出现的键数量。

- 参数 `left`：左键数组。
- 参数 `nl`：左长度。
- 参数 `right`：右键数组。
- 参数 `nr`：右长度。
- 返回：仅左侧键数。
#### `TableJoinOps::Lookup`（方法）

```cpp
static bool Lookup(const Int32* keys, SizeType count, Int32 key, SizeType& index) noexcept
```

在有序键数组中二分查找。

- 参数 `keys`：升序键数组。
- 参数 `count`：长度。
- 参数 `key`：目标键。
- 参数 `index`：输出下标。
- 返回：找到返回 true。
## ASL/Data/TableTranspose.h

#### `TableTranspose`（类型）

```cpp
class TableTranspose final {
```

表格转置工具。

#### `TableTranspose::TableTranspose`（方法）

```cpp
TableTranspose()
```

静态类，禁止实例化。

#### `TableTranspose::Transpose`（方法）

```cpp
static SizeType Transpose(const StringView* cells, SizeType rows, SizeType columns, Collections::List<String>& output)
```

转置 rows x columns 字符串表格。

- 参数 `cells`：行优先单元格视图。
- 参数 `rows`：行数。
- 参数 `columns`：列数。
- 参数 `output`：输出列优先扁平列表（先清空）。
- 返回：输出单元格数量。
## ASL/Data/VectorOpsKernels.h

#### `VectorOpsKernels`（类型）

```cpp
class VectorOpsKernels final {
```

向量逐元素运算内核工具。

#### `VectorOpsKernels::VectorOpsKernels`（方法）

```cpp
VectorOpsKernels()
```

静态类，禁止实例化。

#### `VectorOpsKernels::Add`（方法）

```cpp
static SizeType Add(const Int32* left, const Int32* right, SizeType count, Int32* output) noexcept
```

向量逐元素饱和加。

- 参数 `left`：左向量。
- 参数 `right`：右向量。
- 参数 `count`：元素个数。
- 参数 `output`：输出向量。
- 返回：输出元素个数。
#### `VectorOpsKernels::Sub`（方法）

```cpp
static SizeType Sub(const Int32* left, const Int32* right, SizeType count, Int32* output) noexcept
```

向量逐元素饱和减。

- 参数 `left`：左向量。
- 参数 `right`：右向量。
- 参数 `count`：元素个数。
- 参数 `output`：输出向量。
- 返回：输出元素个数。
#### `VectorOpsKernels::Mul`（方法）

```cpp
static SizeType Mul(const Int32* left, const Int32* right, SizeType count, Int32* output) noexcept
```

向量逐元素饱和乘。

- 参数 `left`：左向量。
- 参数 `right`：右向量。
- 参数 `count`：元素个数。
- 参数 `output`：输出向量。
- 返回：输出元素个数。
#### `VectorOpsKernels::Dot`（方法）

```cpp
static Int64 Dot(const Int32* left, const Int32* right, SizeType count) noexcept
```

计算两个向量的点积（64 位累加）。

- 参数 `left`：左向量。
- 参数 `right`：右向量。
- 参数 `count`：元素个数。
- 返回：点积；参数非法返回 0。
#### `VectorOpsKernels::Fill`（方法）

```cpp
static SizeType Fill(Int32* data, SizeType count, Int32 value) noexcept
```

把向量填充为指定值。

- 参数 `data`：向量。
- 参数 `count`：元素个数。
- 参数 `value`：填充值。
- 返回：写入元素个数。
## ASL/Data/ZScoreNorm.h

#### `ZScoreNorm`（类型）

```cpp
class ZScoreNorm final {
```

均值标准差标准化工具内核。

#### `ZScoreNorm::ZScoreNorm`（方法）

```cpp
ZScoreNorm()
```

静态类，禁止实例化。

#### `ZScoreNorm::MeanStd`（方法）

```cpp
static bool MeanStd(const double* data, SizeType length, double& mean, double& stddev) noexcept
```

计算总体均值与标准差。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `mean`：输出均值。
- 参数 `stddev`：输出标准差。
- 返回：非空返回 true。
#### `ZScoreNorm::Normalize`（方法）

```cpp
static bool Normalize(const double* data, SizeType length, double* output)
```

按总体标准差标准化到零均值单位方差。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `output`：输出数组。
- 返回：标准差非零返回 true。
## ASL/Data/Common/DbCommon.h

#### `DbType`（类型）

```cpp
enum class DbType : Int32 {
```

参数与结果列的“逻辑类型”，取值与 `System.Data.DbType` 完全一致（含数值）。

- 说明：本层只把它当作标注，不做任何转换或校验；具体映射成哪种物理列类型由提供程序决定。 值 24 与 .NET 一样留空（历史遗留），判断有效性时不要假设枚举值连续。
#### `AnsiString`（枚举值）

```cpp
AnsiString = 0
```

枚举值 `AnsiString`。

#### `Binary`（枚举值）

```cpp
Binary = 1
```

枚举值 `Binary`。

#### `Byte`（枚举值）

```cpp
Byte = 2
```

枚举值 `Byte`。

#### `Boolean`（枚举值）

```cpp
Boolean = 3
```

枚举值 `Boolean`。

#### `Currency`（枚举值）

```cpp
Currency = 4
```

枚举值 `Currency`。

#### `Date`（枚举值）

```cpp
Date = 5
```

枚举值 `Date`。

#### `DateTime`（枚举值）

```cpp
DateTime = 6
```

枚举值 `DateTime`。

#### `Decimal`（枚举值）

```cpp
Decimal = 7
```

枚举值 `Decimal`。

#### `Double`（枚举值）

```cpp
Double = 8
```

枚举值 `Double`。

#### `Guid`（枚举值）

```cpp
Guid = 9
```

枚举值 `Guid`。

#### `Int16`（枚举值）

```cpp
Int16 = 10
```

枚举值 `Int16`。

#### `Int32`（枚举值）

```cpp
Int32 = 11
```

枚举值 `Int32`。

#### `Int64`（枚举值）

```cpp
Int64 = 12
```

枚举值 `Int64`。

#### `Object`（枚举值）

```cpp
Object = 13
```

枚举值 `Object`。

#### `SByte`（枚举值）

```cpp
SByte = 14
```

枚举值 `SByte`。

#### `Single`（枚举值）

```cpp
Single = 15
```

枚举值 `Single`。

#### `String`（枚举值）

```cpp
String = 16
```

枚举值 `String`。

#### `Time`（枚举值）

```cpp
Time = 17
```

枚举值 `Time`。

#### `UInt16`（枚举值）

```cpp
UInt16 = 18
```

枚举值 `UInt16`。

#### `UInt32`（枚举值）

```cpp
UInt32 = 19
```

枚举值 `UInt32`。

#### `UInt64`（枚举值）

```cpp
UInt64 = 20
```

枚举值 `UInt64`。

#### `VarNumeric`（枚举值）

```cpp
VarNumeric = 21
```

枚举值 `VarNumeric`。

#### `AnsiStringFixedLength`（枚举值）

```cpp
AnsiStringFixedLength = 22
```

枚举值 `AnsiStringFixedLength`。

#### `StringFixedLength`（枚举值）

```cpp
StringFixedLength = 23
```

枚举值 `StringFixedLength`。

#### `Xml`（枚举值）

```cpp
Xml = 25
```

枚举值 `Xml`。

#### `DateTime2`（枚举值）

```cpp
DateTime2 = 26
```

枚举值 `DateTime2`。

#### `DateTimeOffset`（枚举值）

```cpp
DateTimeOffset = 27
```

枚举值 `DateTimeOffset`。

#### `ParameterDirection`（类型）

```cpp
enum class ParameterDirection : Int32 {
```

参数的数据流向，取值与 `System.Data.ParameterDirection` 相同。

- 说明：除 `Input` 外的取值都要求提供程序支持（通常只有存储过程场景）； 使用 `Output` / `InputOutput` 时需由提供程序在执行后回填 `DbParameter::Value`。
#### `Input`（枚举值）

```cpp
Input = 1
```

枚举值 `Input`。

#### `Output`（枚举值）

```cpp
Output = 2
```

枚举值 `Output`。

#### `InputOutput`（枚举值）

```cpp
InputOutput = 3
```

枚举值 `InputOutput`。

#### `ReturnValue`（枚举值）

```cpp
ReturnValue = 6
```

枚举值 `ReturnValue`。

#### `ConnectionState`（类型）

```cpp
enum class ConnectionState : Int32 {
```

连接的生命周期状态。取值是位标志（1/2/4/8/16），可与 `HasFlag` 组合判断。

- 说明：`Closed` 为 0，因此对 `Closed` 调用 `HasFlag` 永远返回 false—— 判断“是否已关闭”请直接比较 `State() == ConnectionState::Closed`。 基类只会在 `Open` 与 `Closed` 之间切换，其余值需提供程序自行上报。
#### `Closed`（枚举值）

```cpp
Closed = 0
```

枚举值 `Closed`。

#### `Open`（枚举值）

```cpp
Open = 1
```

枚举值 `Open`。

#### `Connecting`（枚举值）

```cpp
Connecting = 2
```

枚举值 `Connecting`。

#### `Executing`（枚举值）

```cpp
Executing = 4
```

枚举值 `Executing`。

#### `Fetching`（枚举值）

```cpp
Fetching = 8
```

枚举值 `Fetching`。

#### `Broken`（枚举值）

```cpp
Broken = 16
```

枚举值 `Broken`。

#### `HasFlag`（方法）

```cpp
inline bool HasFlag(ConnectionState value, ConnectionState flag) noexcept
```

判断位标志 是否在 中置位（按位与不为 0）。

- 参数 `value`：要检查的状态组合，可同时含多个位（如 Open 与 Broken）。
- 参数 `flag`：要测试的单个标志；传 `ConnectionState::Closed` 时恒为 false，因为它的值是 0。
- 返回：至少有一个公共位被置位时为 true； 为 0 时恒为 false。
#### `DbException`（类型）

```cpp
class DbException : public DataException {
```

类型 `DbException`：职责与用法见下列公开成员。

#### `DbException::DbException`（方法）

```cpp
DbException() noexcept : DataException(String("Database error"))
```

用默认消息 `"Database error"` 构造异常。

- 说明：基类 `DataException` 保证 `Message()` 至少有一段可读文本，便于兜底显示。
#### `DbException::DbException`（方法）

```cpp
explicit DbException(String text) noexcept : DataException(std::move(text))
```

用自定义消息构造异常，消息会原样保存。

- 参数 `text`：错误描述，通常是驱动返回的原始错误文本；传空串合法，但不建议（会丢失诊断信息）。
#### `DbParameter`（类型）

```cpp
class DbParameter {
```

类型 `DbParameter`：职责与用法见下列公开成员。

#### `DbParameter::DbParameter`（方法）

```cpp
DbParameter()
```

构造一个“无名、类型为 `DbType::String`、值为 Null”的输入参数。

- 说明：主要用于工厂 `DbProviderFactory::CreateParameter` 的默认实现，之后再用 setter 补全字段。 参数对象只是描述信息，真正绑定发生在命令执行时，因此可自由拷贝构造。
#### `DbParameter::DbParameter`（方法）

```cpp
explicit DbParameter(const String& parameterName, DbType type = DbType::String) : name(parameterName) , dbType(type)
```

按名字与逻辑类型构造参数，值保持为 Null（即数据库 NULL，而非空串）。

- 参数 `parameterName`：参数名，通常带提供程序前缀（如 `"@id"` 或 `":id"`）；是否允许省略前缀由提供程序决定。
- 参数 `type`：提供程序侧的类型，默认 `DbType::String`。
#### `DbParameter::DbParameter`（方法）

```cpp
DbParameter(const String& parameterName, DbType type, const DataValue& parameterValue) : name(parameterName) , dbType(type) , value(parameterValue)
```

按名字、类型与初值构造参数，最常用的形式。

- 参数 `parameterName`：参数名；允许空串（顺序绑定的匿名占位由提供程序自行编号）。
- 参数 `type`：提供程序侧的类型，决定 如何转换。
- 参数 `parameterValue`：参数值；传默认构造的 `DataValue` 表示 NULL。
#### `DbParameter::ParameterName`（方法）

```cpp
const String& ParameterName() const noexcept
```

读取参数名，原样返回构造时给出的字符串，不做前缀解析。

- 返回：参数名的常量引用（生命周期同本对象）；未设置时为空串。
#### `DbParameter::SetParameterName`（方法）

```cpp
void SetParameterName(const String& value_)
```

设置参数名。

- 参数 `value_`：新的参数名；不做格式校验，空串合法，是否被接受取决于提供程序。
#### `DbParameter::Type`（方法）

```cpp
DbType Type() const noexcept
```

读取参数声明的逻辑类型。

- 返回：当前 `DbType`；默认 `DbType::String`。
#### `DbParameter::SetType`（方法）

```cpp
void SetType(DbType value_) noexcept
```

修改逻辑类型。

- 参数 `value_`：新的 `DbType`；只影响后续执行时的绑定与转换，不会回溯修改已执行的语句。
#### `DbParameter::Value`（方法）

```cpp
const DataValue& Value() const noexcept
```

读取参数值。

- 返回：值的常量引用；未赋值时为 Null（对应 DBNull），注意与“空字符串”不同。
#### `DbParameter::SetValue`（方法）

```cpp
void SetValue(const DataValue& value_)
```

设置参数值，接受 `DataValue` 支持的任何类型（整数/浮点/文本/布尔/日期）。

- 参数 `value_`：新的值；表示 NULL 请显式传 `DataValue()`，不要传空 `String`。
#### `DbParameter::Direction`（方法）

```cpp
ParameterDirection Direction() const noexcept
```

读取参数的数据流向。

- 返回：当前方向，默认 `ParameterDirection::Input`。
#### `DbParameter::SetDirection`（方法）

```cpp
void SetDirection(ParameterDirection value_) noexcept
```

设置数据流向。

- 参数 `value_`：新的方向；`Output` / `InputOutput` / `ReturnValue` 需提供程序支持，否则执行时报不支持。
#### `DbParameter::IsNullable`（方法）

```cpp
bool IsNullable() const noexcept
```

读取“是否允许 NULL”的元数据标记。

- 返回：默认 false。该标记只作提示，不阻止把 `Value` 设成 Null。
#### `DbParameter::SetIsNullable`（方法）

```cpp
void SetIsNullable(bool value_) noexcept
```

设置“是否允许 NULL”的元数据标记。

- 参数 `value_`：true 表示声明该列/参数可为空；是否被驱动采纳由提供程序决定。
#### `DbParameter::Size_`（方法）

```cpp
SizeType Size_() const noexcept
```

读取参数（或对应列）的最大长度。

- 返回：以元素个数计的长度；0 表示未指定，交由提供程序推断（定长类型表示固定宽度）。
#### `DbParameter::SetSize`（方法）

```cpp
void SetSize(SizeType value_) noexcept
```

设置最大长度。

- 参数 `value_`：元素个数，0 表示未指定；对变长文本/二进制用于声明缓冲区上限。
#### `DbParameter::Precision`（方法）

```cpp
Byte Precision() const noexcept
```

读取十进制数的有效位数（precision）。

- 返回：0 表示未指定；非 0 时通常与 `Scale` 一起描述定点数。
#### `DbParameter::SetPrecision`（方法）

```cpp
void SetPrecision(Byte value_) noexcept
```

设置十进制数的有效位数。

- 参数 `value_`：0 到 255，0 表示未指定；超出底层类型的位数由提供程序决定如何处理。
#### `DbParameter::Scale`（方法）

```cpp
Byte Scale() const noexcept
```

读取小数位数（scale）。

- 返回：0 表示未指定或确实没有小数位，二者无法区分。
#### `DbParameter::SetScale`（方法）

```cpp
void SetScale(Byte value_) noexcept
```

设置小数位数。

- 参数 `value_`：0 到 255；应不大于 `Precision`，此约束由提供程序校验。
#### `DbParameter::SourceColumn`（方法）

```cpp
String SourceColumn() const
```

读取结果列映射的源列名。

- 返回：源列名；未设置时为空串。按值返回，可安全脱离本对象使用。
#### `DbParameter::SetSourceColumn`（方法）

```cpp
void SetSourceColumn(const String& value_)
```

设置结果列映射的源列名。

- 参数 `value_`：DataAdapter 填充参数时读取的列名；本库的提供程序可忽略该字段。
#### `DbDataReader`（类型）

```cpp
class DbDataReader {
```

类型 `DbDataReader`：职责与用法见下列公开成员。

#### `DbDataReader::DbDataReader`（方法）

```cpp
DbDataReader()
```

构造游标基类，不持有任何数据；初始状态为“未关闭、无当前行”。

#### `DbDataReader::~DbDataReader`（方法）

```cpp
virtual ~DbDataReader()
```

虚析构，派生类在此释放底层游标与语句句柄。

- 说明：析构不保证隐式调用 `Close`；需要确定性释放时显式关闭。
#### `DbDataReader::DbDataReader`（方法）

```cpp
DbDataReader(const DbDataReader&)
```

构造 `DbDataReader`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DbDataReader&`。
#### `DbDataReader::operator`（方法）

```cpp
DbDataReader& operator=(const DbDataReader&)
```

禁用拷贝赋值：游标是一次性的前进式状态，复制没有合理语义。

#### `DbDataReader::Read`（方法）

```cpp
virtual bool Read()
```

前进到结果集的下一行。

- 返回：成功定位到一行返回 true；已到末尾（或已关闭）返回 false。
- 说明：游标只进不退，且首次调用 `Read` 之前没有“当前行”，必须先调用一次才能取值。 返回 false 之后再次调用应继续返回 false，实现不要回绕。
#### `DbDataReader::FieldCount`（方法）

```cpp
virtual SizeType FieldCount() const
```

当前结果集的列数。

- 返回：列数，从 0 开始编号；无结果集时为 0。该值在同一结果集内不变。
#### `DbDataReader::GetName`（方法）

```cpp
virtual String GetName(SizeType ordinal) const
```

取第 列的列名。

- 参数 `ordinal`：列序数，从 0 开始，应小于 `FieldCount()`；越界行为由实现决定（基类不校验）。
- 返回：列名（如 `"id"` 或 `"COUNT(*)"`）；实现无名字时通常返回空串。
#### `DbDataReader::GetValue`（方法）

```cpp
virtual DataValue GetValue(SizeType ordinal) const
```

取当前行第 列的值，类型由 `DataValue` 承载。

- 参数 `ordinal`：列序数，从 0 开始；必须在当前行有效。
- 返回：列值；数据库 NULL 表现为 `DataValue` 的 Null（`IsNull()` 为 true）。
#### `DbDataReader::IsDBNull`（方法）

```cpp
virtual bool IsDBNull(SizeType ordinal) const
```

判断第 列是否为 NULL。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：该列为 NULL 时 true。
- 说明：默认实现走 `GetValue` 再判 Null；驱动若有更廉价的空值标志位应覆写以避免物化整列值。
#### `DbDataReader::Close`（方法）

```cpp
virtual void Close() noexcept
```

关闭游标并置位 `closed` 标志。

- 说明：基类只改标志，派生类应覆写以释放语句与结果集；允许重复调用（幂等）。
#### `DbDataReader::NextResult`（方法）

```cpp
virtual bool NextResult()
```

前进到下一个结果集（一条命令返回多段结果时使用）。

- 返回：还有下一个结果集时返回 true；默认实现恒为 false，表示“只有一个结果集”。
- 说明：切换后当前行失效，需重新 `Read`；与 .NET 不同，这里不隐式关闭上一段结果。
#### `DbDataReader::GetOrdinal`（方法）

```cpp
virtual SizeType GetOrdinal(const String& columnName) const
```

按列名查列序数。

- 参数 `columnName`：列名，按序数逐字比较（区分大小写，不做前缀/引号归一化）。
- 返回：第一个匹配列的序数，可直接喂给 `GetValue` 等取值函数。
- 说明：线性扫描，复杂度 O(FieldCount)；列不存在时抛 `IndexOutOfRangeException`。循环里请缓存结果。
#### `DbDataReader::HasRows`（方法）

```cpp
virtual bool HasRows() const
```

结果集是否至少有一行可读。

- 返回：实现未知时返回 false（默认）；true 表示随后的 `Read` 至少能成功一次。
- 说明：这是可选的优化提示，false 不代表结果集为空。需要确定有没有数据时，直接调用 `Read`。
#### `DbDataReader::Depth`（方法）

```cpp
virtual SizeType Depth() const noexcept
```

结果集的嵌套深度。

- 返回：默认 0，表示扁平结果集；嵌套（如多游标）时由实现递增。
#### `DbDataReader::RecordsAffected`（方法）

```cpp
virtual SizeType RecordsAffected() const noexcept
```

受本命令影响的总行数。

- 返回：默认 0。对 SELECT 通常无意义；批量 DML 时由实现累加。
#### `DbDataReader::IsClosed`（方法）

```cpp
bool IsClosed() const noexcept
```

游标是否已关闭。

- 返回：`Close` 被调用过则为 true；仅反映标志位，不探测底层连接状态。
#### `DbDataReader::GetBoolean`（方法）

```cpp
bool GetBoolean(SizeType ordinal) const
```

按布尔读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：转换后的布尔值：NULL 视为 false，数值非 0 为 true，文本按 `Convert::ToBoolean` 解析。
- 说明：文本无法解析成布尔时抛 `FormatException`；需要严格区分 NULL 请先调 `IsDBNull`。
#### `DbDataReader::GetByte`（方法）

```cpp
Byte GetByte(SizeType ordinal) const
```

按 8 位无符号整数读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：取 `AsInt64` 后窄化为 `Byte`。
- 说明：不做范围检查：超出 0~255 会被静默截断（按模 256 回绕）。需要校验时自行读 `Int64` 判断。
#### `DbDataReader::GetInt16`（方法）

```cpp
Int16 GetInt16(SizeType ordinal) const
```

按 16 位有符号整数读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：取 `AsInt64` 后窄化为 `Int16`。
- 说明：同样不做范围检查，越界值会被静默截断而非抛异常。
#### `DbDataReader::GetInt32`（方法）

```cpp
Int32 GetInt32(SizeType ordinal) const
```

按 32 位有符号整数读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：转换后的 `Int32`。
- 说明：走 `AsInt32`，会做范围检查：超出 `Int32` 范围抛 `OverflowException`，文本无法解析抛 `FormatException`。
#### `DbDataReader::GetInt64`（方法）

```cpp
Int64 GetInt64(SizeType ordinal) const
```

按 64 位有符号整数读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：转换后的 `Int64`；NULL 为 0，浮点按截断取整，日期时间取 Ticks。
- 说明：文本既不是整数也不是浮点时抛 `FormatException`；浮点越界属未定义行为，请先自行校验。
#### `DbDataReader::GetFloat`（方法）

```cpp
float GetFloat(SizeType ordinal) const
```

按单精度浮点读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：取 `AsDouble` 后窄化为 `float`。
- 说明：窄化可能丢精度，超出 `float` 范围会得到无穷大而不是异常。
#### `DbDataReader::GetDouble`（方法）

```cpp
double GetDouble(SizeType ordinal) const
```

按双精度浮点读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：转换后的 `double`；NULL 为 0.0，整数直接转换，日期时间取 Ticks。
- 说明：文本无法解析为数字时抛 `FormatException`。
#### `DbDataReader::GetString`（方法）

```cpp
String GetString(SizeType ordinal) const
```

按字符串读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：转换后的文本；NULL 返回空串，布尔返回 `"True"`/`"False"`，数值走通用格式化。
- 说明：NULL 与空串无法区分，需要区分时用 `IsDBNull` 先判断。
#### `DbDataReader::GetDateTime`（方法）

```cpp
DateTime GetDateTime(SizeType ordinal) const
```

按日期时间读取列值。

- 参数 `ordinal`：列序数，从 0 开始。
- 返回：转换后的 `DateTime`；NULL 返回默认值（0 ticks），数值按 Ticks 解释。
- 说明：文本无法按日期解析时抛 `FormatException`；NULL 的默认值不是“现在”，不要依赖它。
#### `DbTransaction`（类型）

```cpp
class DbTransaction {
```

类型 `DbTransaction`：职责与用法见下列公开成员。

#### `DbTransaction::DbTransaction`（方法）

```cpp
DbTransaction()
```

构造事务基类，初始为“未完成”状态。

#### `DbTransaction::~DbTransaction`（方法）

```cpp
virtual ~DbTransaction()
```

虚析构。析构不会自动回滚，未提交的事务由连接关闭/驱动自行处理。

#### `DbTransaction::DbTransaction`（方法）

```cpp
DbTransaction(const DbTransaction&)
```

构造 `DbTransaction`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DbTransaction&`。
#### `DbTransaction::operator`（方法）

```cpp
DbTransaction& operator=(const DbTransaction&)
```

禁用拷贝赋值：事务是独占的会话状态，不能有两个副本各自提交。

#### `DbTransaction::Commit`（方法）

```cpp
virtual void Commit()
```

提交事务，使本次事务内的修改持久化。

- 说明：实现应在成功后把 `completed` 置 true，并让 `IsCompleted` 随之变为 true； 重复提交或提交已完成的事务通常抛 `DbException`（由实现约定）。
#### `DbTransaction::Rollback`（方法）

```cpp
virtual void Rollback()
```

回滚事务，撤销本次事务内的所有修改。

- 说明：实现同样应置 `completed`；连接已断时可能抛 `DbException`。
#### `DbTransaction::IsCompleted`（方法）

```cpp
virtual bool IsCompleted() const noexcept
```

事务是否已提交或已回滚。

- 返回：已结束为 true；基类读 `completed` 标志，初始 false。
#### `DbCommand`（类型）

```cpp
class DbCommand {
```

类型 `DbCommand`：职责与用法见下列公开成员。

#### `DbCommand::DbCommand`（方法）

```cpp
DbCommand()
```

构造命令基类：文本为空、无参数、超时 30 秒、未预处理。

#### `DbCommand::~DbCommand`（方法）

```cpp
virtual ~DbCommand()
```

虚析构。注意基类不拥有参数与游标，派生类不要在这里 delete 调用方持有的对象。

#### `DbCommand::DbCommand`（方法）

```cpp
DbCommand(const DbCommand&)
```

构造 `DbCommand`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DbCommand&`。
#### `DbCommand::operator`（方法）

```cpp
DbCommand& operator=(const DbCommand&)
```

禁用拷贝赋值：命令绑定着提供程序侧的状态，复制语义不明确。

#### `DbCommand::CommandText`（方法）

```cpp
virtual String CommandText() const
```

读取命令文本（SQL 语句、批处理或存储过程名）。

- 返回：设置时的原始字符串，不做规范化；初始为空串。
#### `DbCommand::SetCommandText`（方法）

```cpp
virtual void SetCommandText(const String& text)
```

设置命令文本。

- 参数 `text`：SQL 文本或存储过程名，按提供程序的方言书写；空串表示“未设置”，执行时应报错。 占位符风格（`@name` / `:name` / `?`）由提供程序决定。
- 说明：本层不清空已有参数，也不重置预处理标志；文本变化后旧的 `Prepare` 结果可能失效，需重新**Prepare**。
#### `DbCommand::ExecuteNonQuery`（方法）

```cpp
virtual Int64 ExecuteNonQuery()
```

返回受影响行数

- 返回：DML 的受影响行数；语句不产生行计数（如 DDL、部分驱动的 SELECT）时通常为 0， 驱动无法统计时可能返回 -1，具体以提供程序文档为准。
- 说明：会真正改写数据库；未显式开启事务时每条语句自成隐式事务。
#### `DbCommand::ExecuteScalar`（方法）

```cpp
virtual DataValue ExecuteScalar()
```

返回结果集第一行第一列

- 返回：首行首列的 `DataValue`；无结果集或结果集为空时返回 Null（`IsNull()` 为 true），而非 0。
- 说明：与 .NET 一致：只取第一列，其余列与行被丢弃；未读的行不会自动消费，需由实现负责收尾。
#### `DbCommand::ExecuteReader`（方法）

```cpp
virtual DbDataReader* ExecuteReader()
```

返回游标；**调用方负责 delete**

- 返回：新分配的 `DbDataReader`，位置在首行之前，必须先调用 `Read` 才能取值。
- 说明：调用方必须 `delete` 返回值，否则泄漏（本层不使用智能指针）。 游标存活期间连接通常处于“已占用”状态，不能再执行其它命令。
#### `DbCommand::Parameters`（方法）

```cpp
Collections::List<DbParameter>& Parameters() noexcept
```

参数集合的可变视图，用于直接增删改参数。

- 返回：命令内部参数列表的引用；初始为空。生命周期同命令对象。
- 说明：直接操作列表会绕过 `AddParameter` 的封装，需自行保证容器重新分配后不再持有旧引用。 执行时按集合顺序绑定（具名占位符由提供程序按名字匹配）。
#### `DbCommand::Parameters`（方法）

```cpp
const Collections::List<DbParameter>& Parameters() const noexcept
```

参数集合的只读视图。

- 返回：命令内部参数列表的常量引用，适合遍历与统计，不触发拷贝。
#### `DbCommand::AddParameter`（方法）

```cpp
DbParameter& AddParameter(const String& parameterName, DbType type, const DataValue& value)
```

追加一个参数并返回它的引用，便于链式设置方向、长度等属性。

- 参数 `parameterName`：参数名，需与命令文本里的占位符对应（含前缀，如 `"@id"`）；空串仅在顺序绑定方言下可用。
- 参数 `type`：提供程序侧类型，决定值如何转换；与库中列类型不符时可能被驱动拒绝。
- 参数 `value`：参数值；`DataValue()` 表示 NULL。
- 返回：刚追加参数的引用。
- 说明：危险点：返回的是列表元素引用，后续再 `AddParameter`（或直接改 `Parameters()`）触发扩容后该引用悬空。 需要跨多次追加保存参数时，请改用下标或先 `Reserve`。
#### `DbCommand::ClearParameters`（方法）

```cpp
void ClearParameters()
```

清空全部参数，不影响命令文本与预处理标志。

#### `DbCommand::CommandTimeout`（方法）

```cpp
Int32 CommandTimeout() const noexcept
```

读取命令执行超时（秒）。

- 返回：超时秒数，默认 30；0 的含义由提供程序约定（多数驱动视为“不限”）。
#### `DbCommand::SetCommandTimeout`（方法）

```cpp
void SetCommandTimeout(Int32 seconds) noexcept
```

设置命令执行超时。

- 参数 `seconds`：超时秒数，默认 30；负数是否合法由提供程序决定，通常执行时抛参数异常。
#### `DbCommand::IsPrepared`（方法）

```cpp
bool IsPrepared() const noexcept
```

命令是否已标记为“已预处理”。

- 返回：调用过 `Prepare` 且未被重置时为 true。
#### `DbCommand::Prepare`（方法）

```cpp
virtual void Prepare()
```

请求预处理（生成执行计划、绑定参数类型）。

- 说明：基类只把 `prepared` 置 true，不做任何真实编译；需要真正预编译的提供程序应覆写， 并在命令文本变化时自行失效该标志。重复调用应幂等。
#### `DbCommand::Cancel`（方法）

```cpp
virtual void Cancel()
```

尽力取消正在执行的命令。

- 说明：默认空实现（不支持取消）；覆写时须线程安全，且只能“尽力”——取消后连接状态可能仍不可用， 与 .NET 一样不保证目标语句立即停止。
#### `DbConnection`（类型）

```cpp
class DbConnection {
```

类型 `DbConnection`：职责与用法见下列公开成员。

#### `DbConnection::DbConnection`（方法）

```cpp
DbConnection()
```

构造连接基类：未打开、超时 15 秒、连接串为空。

#### `DbConnection::~DbConnection`（方法）

```cpp
virtual ~DbConnection()
```

虚析构。基类不会自动 `Close`，需要确定性释放请在派生类或调用方显式关闭。

#### `DbConnection::DbConnection`（方法）

```cpp
DbConnection(const DbConnection&)
```

构造 `DbConnection`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const DbConnection&`。
#### `DbConnection::operator`（方法）

```cpp
DbConnection& operator=(const DbConnection&)
```

禁用拷贝赋值：连接代表独占的会话与套接字，复制无意义。

#### `DbConnection::ConnectionString`（方法）

```cpp
virtual String ConnectionString() const
```

读取连接串原文。

- 返回：设置时的原始字符串，不做解析或脱敏；未设置时为空串。
#### `DbConnection::SetConnectionString`（方法）

```cpp
virtual void SetConnectionString(const String& value)
```

设置连接串。

- 参数 `value`：提供程序方言的连接串（主机、库名、凭据等），空串表示“无效配置”。
- 说明：通常只在关闭状态下生效；已打开时多数实现要求先 `Close` 再重新 `Open`。
#### `DbConnection::Open`（方法）

```cpp
virtual void Open()
```

打开连接。

- 说明：失败时抛 `DbException` 的派生类型（网络不可达、认证失败、库不存在等）， 并应保持 `State()` 为非 Open；实现须在成功后把 `opened` 置 true。 不得依赖析构自动关闭。
#### `DbConnection::Close`（方法）

```cpp
virtual void Close()
```

关闭连接并释放底层会话。

- 说明：应幂等（重复关闭不报错），并让 `State()` 回到 `Closed`；未关闭的游标/事务随之失效。
#### `DbConnection::CreateCommand`（方法）

```cpp
virtual DbCommand* CreateCommand()
```

返回新建的命令对象；**调用方负责 delete**

- 返回：绑定到本连接的 `DbCommand`，命令文本为空、无参数。
- 说明：调用方必须 `delete`；命令不拥有连接，连接先析构会使命令失效。
#### `DbConnection::BeginTransaction`（方法）

```cpp
virtual DbTransaction* BeginTransaction()
```

开启事务。

- 返回：新事务对象，调用方负责 `delete`；默认实现抛 `NotSupportedException`。
- 说明：需要事务的提供程序应覆写此方法。事务与连接一一绑定，同一连接上并发事务的支持程度由驱动决定； 事务未结束就关闭连接，通常导致隐式回滚。
#### `DbConnection::State`（方法）

```cpp
virtual ConnectionState State() const noexcept
```

读取当前连接状态。

- 返回：基类仅依据 `opened` 返回 `Open` 或 `Closed`；实现可覆写以报告 `Connecting`/`Broken`。
- 说明：该查询不做网络探测，反映的是最后一次操作后的已知状态。
#### `DbConnection::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

是否处于打开状态。

- 返回：`State()` 恰为 `Open` 时 true；`Broken`/`Fetching` 等状态都返回 false。
#### `DbConnection::ConnectionTimeout`（方法）

```cpp
Int32 ConnectionTimeout() const noexcept
```

读取连接超时（秒）。

- 返回：超时秒数，默认 15；仅作配置，基类不执行任何超时控制。
#### `DbConnection::SetConnectionTimeout`（方法）

```cpp
void SetConnectionTimeout(Int32 seconds) noexcept
```

设置连接超时。

- 参数 `seconds`：超时秒数，默认 15；0 或负数是否表示“不限”由提供程序决定。
#### `DbConnection::Database`（方法）

```cpp
virtual String Database() const
```

当前选中的数据库名。

- 返回：基类返回空串（表示“未提供”）；实现应覆写为真实库名或空串。
#### `DbConnection::DataSource`（方法）

```cpp
virtual String DataSource() const
```

数据源标识（主机名/实例名/文件路径）。

- 返回：基类返回空串；实现覆写时通常返回连接串中的主机部分。
#### `DbConnection::ServerVersion`（方法）

```cpp
virtual String ServerVersion() const
```

服务端版本字符串。

- 返回：基类返回空串；实现覆写后可用于特性探测与诊断日志。
#### `DbProviderFactory`（类型）

```cpp
class DbProviderFactory {
```

类型 `DbProviderFactory`：职责与用法见下列公开成员。

#### `DbProviderFactory::DbProviderFactory`（方法）

```cpp
DbProviderFactory()
```

构造工厂基类。

#### `DbProviderFactory::~DbProviderFactory`（方法）

```cpp
virtual ~DbProviderFactory()
```

虚析构，派生工厂可在此释放缓存。

#### `DbProviderFactory::InvariantName`（方法）

```cpp
virtual String InvariantName() const
```

工厂的不变名（invariant name），用于在配置里定位提供程序。

- 返回：形如 `"System.Data.SqlClient"` 的稳定标识，不做本地化；调用方按它做分发。
#### `DbProviderFactory::CreateConnection`（方法）

```cpp
virtual DbConnection* CreateConnection() const
```

创建一个未打开的连接。

- 返回：新分配的连接，调用方负责 `delete`；连接串为空，需自行设置后 `Open`。
#### `DbProviderFactory::CreateCommand`（方法）

```cpp
virtual DbCommand* CreateCommand() const
```

创建一个尚未绑定连接的命令。

- 返回：新分配的命令，调用方负责 `delete`；与 .NET 一致，命令的 `Connection` 需另行赋值。
#### `DbProviderFactory::CreateParameter`（方法）

```cpp
virtual DbParameter CreateParameter() const
```

创建一个默认参数。

- 返回：按值返回的空参数（无名、`DbType::String`、值为 Null）。
- 说明：与 .NET 不同，这里返回值而不是所有权指针，避免工厂路径上额外的 delete 负担。
#### `DbProviderFactory::CanCreateDataSourceEnumerator`（方法）

```cpp
virtual bool CanCreateDataSourceEnumerator() const noexcept
```

该提供程序是否能枚举可用数据源（对应 .NET 的 `DbDataSourceEnumerator`）。

- 返回：默认 false，表示不支持；true 时调用方才会去枚举实例列表。