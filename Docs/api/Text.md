# ASL API 参考 · Text

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 131 |
| 类型 / 别名 | 304 |
| 方法 / 函数 | 1289 |
| 字段 | 221 |
| 枚举值 | 123 |
| 符号总数 | 1937 |
| 已文档化 | 1937 |

## 头文件

- `ASL/Text/AcronymFormat.h`
- `ASL/Text/AhoCorasick.h`
- `ASL/Text/AlternatingCase.h`
- `ASL/Text/AnsiText.h`
- `ASL/Text/AsciiArtBar.h`
- `ASL/Text/AsciiCaseFold.h`
- `ASL/Text/AsciiCaseKernels.h`
- `ASL/Text/AsciiDigitTable.h`
- `ASL/Text/AsciiLowerTable.h`
- `ASL/Text/AsciiWordCount.h`
- `ASL/Text/BaseEncoding.h`
- `ASL/Text/BoyerMooreSearch.h`
- `ASL/Text/BracketBalance.h`
- `ASL/Text/BracketDepthScan.h`
- `ASL/Text/CaesarRot13.h`
- `ASL/Text/CamelCaseSplit.h`
- `ASL/Text/CharClassKernels.h`
- `ASL/Text/CharFrequencyScan.h`
- `ASL/Text/CodePointOps.h`
- `ASL/Text/CollapseWhitespace.h`
- `ASL/Text/ColumnLayoutKernels.h`
- `ASL/Text/CommaTokenSplit.h`
- `ASL/Text/CommonPrefixScan.h`
- `ASL/Text/ContainsIgnoreCase.h`
- `ASL/Text/CountChar.h`
- `ASL/Text/DecimalPairTable.h`
- `ASL/Text/DelimiterScan.h`
- `ASL/Text/Diff.h`
- `ASL/Text/DisplayWidth.h`
- `ASL/Text/EllipsisMiddle.h`
- `ASL/Text/Encoding.h`
- `ASL/Text/EncodingDetection.h`
- `ASL/Text/EscapeBackslash.h`
- `ASL/Text/EscapeScanKernels.h`
- `ASL/Text/GlobMatcher.h`
- `ASL/Text/GraphemeClusters.h`
- `ASL/Text/HexColor.h`
- `ASL/Text/HexEncodeTable.h`
- `ASL/Text/HexKernels.h`
- `ASL/Text/HtmlEntities.h`
- `ASL/Text/IndentBlock.h`
- `ASL/Text/IndentProfileScan.h`
- `ASL/Text/KebabCase.h`
- `ASL/Text/LexicalCast.h`
- `ASL/Text/LineColumnMap.h`
- `ASL/Text/LineDiffStat.h`
- `ASL/Text/LineIndex.h`
- `ASL/Text/LineReverse.h`
- `ASL/Text/LineScanKernels.h`
- `ASL/Text/LineSliceKernels.h`
- `ASL/Text/LineStartsScan.h`
- `ASL/Text/LineTokenSplit.h`
- `ASL/Text/LineWrapGreedy.h`
- `ASL/Text/MarkdownRenderer.h`
- `ASL/Text/NaturalSort.h`
- `ASL/Text/NewlineCountScan.h`
- `ASL/Text/Normalization.h`
- `ASL/Text/NumberFormatKernels.h`
- `ASL/Text/NumberScanKernels.h`
- `ASL/Text/OrdinalFormat.h`
- `ASL/Text/PadLeft.h`
- `ASL/Text/PhoneticCodes.h`
- `ASL/Text/PorterStemmer.h`
- `ASL/Text/PunctuationStrip.h`
- `ASL/Text/QuoteAwareSplit.h`
- `ASL/Text/QuoteScanKernels.h`
- `ASL/Text/ReadableDuration.h`
- `ASL/Text/ReadingTime.h`
- `ASL/Text/RegularExpressions.h`
- `ASL/Text/ReverseWords.h`
- `ASL/Text/RunLengthEncode.h`
- `ASL/Text/SecretMasking.h`
- `ASL/Text/SentenceCase.h`
- `ASL/Text/Slugify.h`
- `ASL/Text/SlugifySuite.h`
- `ASL/Text/SnakeToCamel.h`
- `ASL/Text/SpaceCollapseScan.h`
- `ASL/Text/SpaceTokenSplit.h`
- `ASL/Text/SqlLikeMatch.h`
- `ASL/Text/StringAlgorithms.h`
- `ASL/Text/StringFormat.h`
- `ASL/Text/StringSimilarity.h`
- `ASL/Text/StripAffix.h`
- `ASL/Text/StructuredFormats.h`
- `ASL/Text/SubsequenceMatch.h`
- `ASL/Text/SuffixMatchScan.h`
- `ASL/Text/SwapCase.h`
- `ASL/Text/TabExpand.h`
- `ASL/Text/Text.h`
- `ASL/Text/TextFormatting.h`
- `ASL/Text/TextJustify.h`
- `ASL/Text/TextLayout.h`
- `ASL/Text/TextProcessing.h`
- `ASL/Text/TextRank.h`
- `ASL/Text/TextStructures.h`
- `ASL/Text/TitleCase.h`
- `ASL/Text/Transliteration.h`
- `ASL/Text/TrimQuotes.h`
- `ASL/Text/UnderscoreTokenSplit.h`
- `ASL/Text/Unicode.h`
- `ASL/Text/UnicodeEscapeDecode.h`
- `ASL/Text/UnicodeString.h`
- `ASL/Text/UnifiedDiff.h`
- `ASL/Text/Utf16Surrogate.h`
- `ASL/Text/Utf8Boundary.h`
- `ASL/Text/Utf8PerfKernels.h`
- `ASL/Text/Utf8Scan.h`
- `ASL/Text/Utf8ScanKernels.h`
- `ASL/Text/Utf8ValidateKernels.h`
- `ASL/Text/WhitespaceKernels.h`
- `ASL/Text/WhitespaceMaskScan.h`
- `ASL/Text/WordBoundaryScan.h`
- `ASL/Text/WordCensor.h`
- `ASL/Text/WordFrequency.h`
- `ASL/Text/WordScanKernels.h`
- `ASL/Text/Encodings/WebEncoders.h`
- `Extension/Text/AhoCorasick.h`
- `Extension/Text/CaseConverter.h`
- `Extension/Text/Diff3.h`
- `Extension/Text/InvertedIndex.h`
- `Extension/Text/Markdown.h`
- `Extension/Text/SecretMask.h`
- `Extension/Text/Slug.h`
- `Extension/Text/StringDistance.h`
- `Extension/Text/StringTemplate.h`
- `Extension/Text/TextDiff.h`
- `Extension/Text/TextWrap.h`
- `Extension/Text/Tokenizer.h`
- `Extension/Text/Trie.h`
- `Extension/Text/UnifiedPatch.h`
- `Extension/Text/WordDiff.h`

## ASL/Text/AcronymFormat.h

#### `AcronymFormat`（类型）

```cpp
class AcronymFormat final {
```

首字母缩写工具。

#### `AcronymFormat::AcronymFormat`（方法）

```cpp
AcronymFormat()
```

静态类，禁止实例化。

#### `AcronymFormat::Build`（方法）

```cpp
static SizeType Build(StringView text, String& output)
```

提取文本中每个词的首字母组成缩写。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：缩写长度。
## ASL/Text/AhoCorasick.h

#### `MultiPatternReplacer`（类型）

```cpp
class MultiPatternReplacer final {
```

基于 AhoCorasick 的多规则同时替换器，语义是 leftmost-longest。

- 说明：「同时」指一趟扫描内所有规则一起参与：替换结果里不会再去匹配刚写进去的替换文本 （不递归）。规则冲突时的取舍定义如下（与 sed/POSIX 的 leftmost-longest 一致）： 在所有尚未与已替换区间重叠的命中里，取**起始位置最小**的那个； 起始位置相同时，取**长度最大**的那个（长规则吃掉短规则）； 起始位置与长度都相同时（同一 from 重复 AddRule），取**先添加**的规则。 选中一个命中后，扫描游标跳到该命中末尾，因此任何与它重叠的命中都被丢弃——这就是 「ab → Y」在 "abab" 里胜过 "a → X" 的原因（得到 "YY"，而不是 "XbXb"）。
#### `MultiPatternReplacer::MultiPatternReplacer`（方法）

```cpp
MultiPatternReplacer()
```

构造一个没有任何规则的替换器。

- 说明：无返回值；此时 ReplaceAll 等价于原样拷贝输入。
#### `MultiPatternReplacer::AddRule`（方法）

```cpp
bool AddRule(StringView from, StringView to)
```

追加一条「from → to」规则。

- 参数 `from`：被替换的字节序列；空串被拒绝。
- 参数 `to`：替换成的字节序列，可以为空串（表示删除）。
- 返回：规则被接受返回 true； 为空返回 false（不产生规则）。
- 说明：规则按添加顺序编号，编号即命中里的 PatternIndex，也是第 3 条 tie-break 的依据。 完全相同的 from 允许重复添加，此时先添加的规则因编号更小而胜出。 本调用会把内部自动机置为待重建状态（在下一次 ReplaceAll / Build 时重建）。
#### `MultiPatternReplacer::Build`（方法）

```cpp
void Build()
```

立即重建内部自动机（不想让首次 ReplaceAll 承担构建代价时显式调用）。

- 说明：幂等；没有规则时建出一个空自动机。重建后 ReplaceAll 不再有一次性构建开销。
#### `MultiPatternReplacer::ReplaceAll`（方法）

```cpp
String ReplaceAll(StringView input) const
```

按 leftmost-longest 语义对所有规则做一次并行替换。

- 参数 `input`：原始文本，可以是空串或含任意字节值。
- 返回：替换后的新串：未命中区间原样拷贝，每个命中换成对应规则的目标文本； 没有规则、输入为空、或内部自动机构建失败时返回输入的原样拷贝。
- 说明：单趟平凡替换（不递归、不重复扫描输出）。输出长度先精确算出再一次性分配， 平局取舍见类注释。本函数是 const，但首次调用可能触发内部构建， 因此不要在多个线程里同时发起「首次」ReplaceAll。
#### `MultiPatternReplacer::RuleCount`（方法）

```cpp
Int32 RuleCount() const noexcept
```

已接受的规则条数。

- 返回：成功 AddRule 的次数（含重复 from 的规则）。
#### `MultiPatternReplacer::Replacement`（方法）

```cpp
StringView Replacement(Int32 index) const noexcept
```

取某条规则的目标文本。

- 参数 `index`：规则下标，范围 [0, RuleCount())。
- 返回：目标文本视图；下标非法时返回空视图。
- 说明：视图指向内部存储，Clear 或再次 AddRule 之后失效。
#### `MultiPatternReplacer::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部规则并丢弃内部自动机。

- 说明：不抛异常；大小写折叠开关保持不变。
#### `MultiPatternReplacer::SetCaseInsensitive`（方法）

```cpp
void SetCaseInsensitive(bool value) noexcept
```

设置是否按 ASCII 折叠大小写（规则与输入一起折叠）。

- 参数 `value`：true 表示忽略 ASCII 大小写。
- 说明：与 `AhoCorasick::SetCaseInsensitive` 同一口径：只在 Build 时生效，ASCII only。
#### `MultiPatternReplacer::IsCaseInsensitive`（方法）

```cpp
bool IsCaseInsensitive() const noexcept
```

当前的 ASCII 大小写折叠设定。

- 返回：忽略大小写时返回 true。
#### `KeywordExtractionResult`（类型）

```cpp
struct KeywordExtractionResult {
```

一次关键词抽取的完整结果。

- 说明：值类型，可自由拷贝或移动；两个字段互不依赖，可以只用其中一个。
#### `KeywordExtractionResult::Matches`（字段）

```cpp
Collections::List<AcMatch> Matches
```

全部关键词命中，先按结束位置升序、同位置按关键词下标升序（与 AhoCorasick::FindAll 一致）。

#### `KeywordExtractionResult::DistinctPatternsMatched`（字段）

```cpp
Int32 DistinctPatternsMatched
```

至少命中过一次的不同关键词个数（重复添加的同一关键词分别计数）。

#### `KeywordExtractor`（类型）

```cpp
class KeywordExtractor final {
```

在文本中统计一批关键词的命中，并按权重排序取头部。

- 说明：关键词可以带权重（例如标题命中 3.0、正文命中 1.0）：`TopKeywords` 按 「权重 × 命中次数」排序。权重必须有限且为正，否则在 AddKeyword 时被静默改成 0 （关键词仍然参与匹配，只是不影响排序）。 命中统计走 AhoCorasick，因此重叠与嵌套命中都会被计入——"aa" 在 "aaaa" 里计 3 次。
#### `KeywordExtractor::KeywordExtractor`（方法）

```cpp
KeywordExtractor()
```

构造一个没有关键词的抽取器。

- 说明：无返回值；此时 ExtractAll 返回空结果，TopKeywords 返回空列表。
#### `KeywordExtractor::AddKeyword`（方法）

```cpp
void AddKeyword(StringView keyword, Float64 weight = 1.0)
```

追加一个关键词及其权重。

- 参数 `keyword`：关键词字节序列；空串被忽略（不占用下标）。
- 参数 `weight`：排序权重，默认 1.0；非有限值或 ≤ 0 会被改成 0。
- 说明：关键词原文被拷贝保存，返回值类型是 void，因此「空关键词被忽略」只能通过 `KeywordCount()` 是否增长来观察。关键词按添加顺序编号，与命中里的 PatternIndex、`TopKeywords` 的平局次序一致。大小写口径为逐字节精确匹配 （本类不提供折叠开关，需要忽略大小写时请先把文本与关键词统一转小写）。
#### `KeywordExtractor::ExtractAll`（方法）

```cpp
KeywordExtractionResult ExtractAll(StringView text) const
```

扫描整段文本，返回全部关键词命中与命中关键词的种类数。

- 参数 `text`：待扫描文本。
- 返回：命中列表 + 不同关键词命中数；没有关键词时返回空结果。
- 说明：首次调用会触发内部自动机构建，之后是纯读操作。
#### `KeywordExtractor::TopKeywords`（方法）

```cpp
Collections::List<String> TopKeywords(StringView text, SizeType limit) const
```

按得分取命中最多的前若干个关键词。

- 参数 `text`：待扫描文本。
- 参数 `limit`：最多返回多少个；0 表示不返回任何关键词。
- 返回：关键词原文列表，长度不超过 limit 与「命中过的关键词数」的较小值。
- 说明：排序键依次是：得分（权重 × 命中次数）降序 → 命中次数降序 → 关键词长度降序 → 关键词字节序升序。这个次序是全序且确定的，同一文本多次调用结果一致； 未命中的关键词不会出现在结果里。
#### `KeywordExtractor::KeywordCount`（方法）

```cpp
Int32 KeywordCount() const noexcept
```

关键词条数。

- 返回：成功 AddKeyword 的次数（空关键词不计数）。
#### `KeywordExtractor::KeywordWeight`（方法）

```cpp
Float64 KeywordWeight(Int32 index) const noexcept
```

取某个关键词的（已净化的）权重。

- 参数 `index`：关键词下标，范围 [0, KeywordCount())。
- 返回：有限正权重，或 0；下标非法时返回 0。
#### `KeywordExtractor::Keyword`（方法）

```cpp
StringView Keyword(Int32 index) const noexcept
```

取某个关键词的原文。

- 参数 `index`：关键词下标，范围 [0, KeywordCount())。
- 返回：关键词原文视图；下标非法时返回空视图。
- 说明：视图指向内部存储，Clear 之后失效。
#### `KeywordExtractor::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部关键词与内部自动机。

- 说明：不抛异常；清空后可继续 AddKeyword 复用同一对象。
## ASL/Text/AlternatingCase.h

#### `AlternatingCase`（类型）

```cpp
class AlternatingCase final {
```

交替大小写转换工具。

#### `AlternatingCase::AlternatingCase`（方法）

```cpp
AlternatingCase()
```

静态类，禁止实例化。

#### `AlternatingCase::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

对 ASCII 字母交替应用大小写，首个字母大写，非字母不改变交替状态。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/AnsiText.h

#### `AnsiText`（类型）

```cpp
class AnsiText final {
```

ANSI 转义序列感知的文本工具。

#### `AnsiText::ContainsAnsi`（方法）

```cpp
static bool ContainsAnsi(const String& text) noexcept
```

文本是否含 ANSI 转义序列。

- 参数 `text`：文本。
- 返回：含任一条序列时 true。
#### `AnsiText::Strip`（方法）

```cpp
static String Strip(const String& text)
```

剥离全部 ANSI 序列，只留可见文本。

- 参数 `text`：文本。
- 返回：纯文本。
#### `AnsiText::VisibleWidth`（方法）

```cpp
static SizeType VisibleWidth(const String& text)
```

按终端显示列计算可见宽度（忽略所有 ANSI 序列）。

- 参数 `text`：文本。
- 返回：列数。
#### `AnsiText::Truncate`（方法）

```cpp
static String Truncate(const String& text, SizeType maxWidth, bool restoreStyle = true)
```

按可见宽度截断（保留遇到的 ANSI 序列，不切断 UTF-8 码点）。

- 参数 `text`：文本。
- 参数 `maxWidth`：最大可见列数。
- 参数 `restoreStyle`：截断时若样式仍激活，是否追加 \x1b[0m。
- 返回：截断后的文本。
#### `AnsiText::Pad`（方法）

```cpp
static String Pad(const String& text, SizeType width, WidthAlignment alignment = WidthAlignment::Left)
```

按可见宽度补齐到指定列数（不改变已有 ANSI 样式）。

- 参数 `text`：文本。
- 参数 `width`：目标列数。
- 参数 `alignment`：对齐方式。
- 返回：补齐后的文本；原文本已够宽时原样返回。
## ASL/Text/AsciiArtBar.h

#### `AsciiArtBar`（类型）

```cpp
class AsciiArtBar final {
```

ASCII 进度条与填充条渲染工具内核。

#### `AsciiArtBar::AsciiArtBar`（方法）

```cpp
AsciiArtBar()
```

静态类，禁止实例化。

#### `AsciiArtBar::Render`（方法）

```cpp
static SizeType Render(double ratio, SizeType width, char filled, char empty, String& output)
```

按比例渲染进度条（不含括号）。

- 参数 `ratio`：比例 0..1。
- 参数 `width`：条宽度。
- 参数 `filled`：已填充字符。
- 参数 `empty`：未填充字符。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `AsciiArtBar::RenderBracketed`（方法）

```cpp
static SizeType RenderBracketed(double ratio, SizeType width, String& output)
```

渲染带中括号的进度条。

- 参数 `ratio`：比例 0..1。
- 参数 `width`：条宽度。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `AsciiArtBar::PercentLength`（方法）

```cpp
static SizeType PercentLength(UInt32 percent) noexcept
```

计算百分号标签（0%..100%）字符数。

- 参数 `percent`：百分比（截断到 100）。
- 返回：字符数。
## ASL/Text/AsciiCaseFold.h

#### `AsciiCaseFold`（类型）

```cpp
class AsciiCaseFold final {
```

ASCII 大小写折叠工具。

#### `AsciiCaseFold::AsciiCaseFold`（方法）

```cpp
AsciiCaseFold()
```

静态类，禁止实例化。

#### `AsciiCaseFold::Fold`（方法）

```cpp
static SizeType Fold(StringView text, String& output)
```

将 ASCII 大写字母折叠为小写，其他字节原样保留。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/AsciiCaseKernels.h

#### `AsciiCaseKernels`（类型）

```cpp
class AsciiCaseKernels final {
```

ASCII 大小写批量转换与忽略大小写匹配内核工具。

#### `AsciiCaseKernels::AsciiCaseKernels`（方法）

```cpp
AsciiCaseKernels()
```

静态类，禁止实例化。

#### `AsciiCaseKernels::LowerInPlace`（方法）

```cpp
static SizeType LowerInPlace(char* data, SizeType length) noexcept
```

原地把 ASCII 字母转小写。

- 参数 `data`：字符缓冲区。
- 参数 `length`：字节数。
- 返回：处理的字节数。
#### `AsciiCaseKernels::UpperInPlace`（方法）

```cpp
static SizeType UpperInPlace(char* data, SizeType length) noexcept
```

原地把 ASCII 字母转大写。

- 参数 `data`：字符缓冲区。
- 参数 `length`：字节数。
- 返回：处理的字节数。
#### `AsciiCaseKernels::EqualsIgnoreCase`（方法）

```cpp
static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
```

忽略 ASCII 大小写比较两段文本。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：相等返回 true。
#### `AsciiCaseKernels::StartsWithIgnoreCase`（方法）

```cpp
static bool StartsWithIgnoreCase(StringView text, StringView prefix) noexcept
```

忽略 ASCII 大小写判断前缀。

- 参数 `text`：文本。
- 参数 `prefix`：前缀。
- 返回：匹配返回 true。
#### `AsciiCaseKernels::FindIgnoreCase`（方法）

```cpp
static SizeType FindIgnoreCase(StringView text, StringView pattern) noexcept
```

忽略 ASCII 大小写查找子串。

- 参数 `text`：被搜索文本。
- 参数 `pattern`：模式串。
- 返回：下标；未找到返回 InvalidIndex。
#### `AsciiCaseKernels::Xorshift64`（方法）

```cpp
static UInt64 Xorshift64(UInt64& state) noexcept
```

xorshift64* 伪随机步进（统计近似，非密码学安全）。

- 参数 `state`：原地更新的状态。
- 返回：64 位伪随机数。
#### `AsciiCaseKernels::Pcg32`（方法）

```cpp
static UInt32 Pcg32(UInt64& state) noexcept
```

PCG 风格 32 位伪随机步进（线性同余 + 位移输出）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `AsciiCaseKernels::Lcg32`（方法）

```cpp
static UInt32 Lcg32(UInt32& state) noexcept
```

快速 32 位线性同余伪随机步进（低位均匀性较弱）。

- 参数 `state`：原地更新的状态。
- 返回：32 位伪随机数。
#### `AsciiCaseKernels::ApproxUniform01`（方法）

```cpp
static double ApproxUniform01(UInt64& state) noexcept
```

把 xorshift64* 输出映射到 [0, 1) 区间（精度损失约 2 的 -53 次方）。

- 参数 `state`：原地更新的状态。
- 返回：近似均匀随机浮点数。
#### `AsciiCaseKernels::ApproxRandBelow`（方法）

```cpp
static UInt32 ApproxRandBelow(UInt64& state, UInt32 bound) noexcept
```

取模缩放到 [0, bound)（存在取模偏置，适合非严格均匀场景）。

- 参数 `state`：原地更新的状态。
- 参数 `bound`：上界，须大于 0。
- 返回：近似均匀的下标。
## ASL/Text/AsciiDigitTable.h

#### `AsciiDigitTable`（类型）

```cpp
class AsciiDigitTable final {
```

ASCII 数字判定与无符号整数快速解析。

- 说明：判定用一次区间比较（编译器会合成无分支的集合判断）， 解析在循环内同时做溢出检查，避免解析完才发现越界。
#### `AsciiDigitTable::AsciiDigitTable`（方法）

```cpp
AsciiDigitTable()
```

静态类，禁止实例化。

#### `AsciiDigitTable::IsDigit`（方法）

```cpp
static bool IsDigit(char ch) noexcept
```

是否十进制数字。

- 参数 `ch`：字符。
- 返回：是数字返回 true。
#### `AsciiDigitTable::Value`（方法）

```cpp
static Int32 Value(char ch) noexcept
```

数字字符转数值。

- 参数 `ch`：字符。
- 返回：0-9；非数字返回 -1。
#### `AsciiDigitTable::ParseUInt64`（方法）

```cpp
static bool ParseUInt64(StringView text, UInt64& value) noexcept
```

解析无符号 64 位整数。

- 参数 `text`：文本。
- 参数 `value`：输出值。
- 返回：解析成功返回 true；空串、非数字或溢出返回 false。
#### `AsciiDigitTable::ParseInt64`（方法）

```cpp
static bool ParseInt64(StringView text, Int64& value) noexcept
```

解析有符号 64 位整数。

- 参数 `text`：文本。
- 参数 `value`：输出值。
- 返回：解析成功返回 true。
#### `AsciiDigitTable::CountDigits`（方法）

```cpp
static SizeType CountDigits(StringView text) noexcept
```

统计数字字符个数。

- 参数 `text`：文本。
- 返回：数字个数。
#### `AsciiDigitTable::VarintSize`（方法）

```cpp
static SizeType VarintSize(UInt64 value) noexcept
```

LEB128 变长编码所需字节数。

- 参数 `value`：待编码无符号整数。
- 返回：字节数（1 到 10）。
#### `AsciiDigitTable::VarintEncode`（方法）

```cpp
static SizeType VarintEncode(UInt64 value, UInt8* output, SizeType capacity) noexcept
```

把无符号整数写入 LEB128 变长字节流。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `AsciiDigitTable::VarintDecode`（方法）

```cpp
static SizeType VarintDecode(const UInt8* data, SizeType length, UInt64& value) noexcept
```

解码 LEB128 变长无符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
#### `AsciiDigitTable::SignedVarintEncode`（方法）

```cpp
static SizeType SignedVarintEncode(Int64 value, UInt8* output, SizeType capacity) noexcept
```

ZigZag + LEB128 编码有符号整数。

- 参数 `value`：待编码整数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量。
- 返回：写入字节数；容量不足返回 0。
#### `AsciiDigitTable::SignedVarintDecode`（方法）

```cpp
static SizeType SignedVarintDecode(const UInt8* data, SizeType length, Int64& value) noexcept
```

解码 ZigZag + LEB128 有符号整数。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 参数 `value`：输出数值。
- 返回：消费字节数；数据不完整返回 0。
## ASL/Text/AsciiLowerTable.h

#### `AsciiLowerTable`（类型）

```cpp
class AsciiLowerTable final {
```

ASCII 小写转换（256 项查表）。

- 说明：查表避免逐字符比较 'A'..'Z' 的分支；对随机大小写混合的文本， 分支预测失败率明显下降。
#### `AsciiLowerTable::AsciiLowerTable`（方法）

```cpp
AsciiLowerTable()
```

静态类，禁止实例化。

#### `AsciiLowerTable::Map`（方法）

```cpp
static char Map(char ch) noexcept
```

单字符小写映射（非 ASCII 字符原样返回）。

- 参数 `ch`：输入字节。
- 返回：映射后的字节。
#### `AsciiLowerTable::Lower`（方法）

```cpp
static String Lower(StringView text)
```

返回小写副本。

- 参数 `text`：输入文本。
- 返回：小写字符串。
#### `AsciiLowerTable::LowerInPlace`（方法）

```cpp
static SizeType LowerInPlace(char* data, SizeType length) noexcept
```

原地转换，返回实际转换的字符数。

- 参数 `data`：字符缓冲。
- 参数 `length`：字节数。
- 返回：被改写的字符数。
## ASL/Text/AsciiWordCount.h

#### `AsciiWordCount`（类型）

```cpp
class AsciiWordCount final {
```

ASCII 单词计数工具。

#### `AsciiWordCount::AsciiWordCount`（方法）

```cpp
AsciiWordCount()
```

静态类，禁止实例化。

#### `AsciiWordCount::Count`（方法）

```cpp
static SizeType Count(StringView text)
```

统计由 ASCII 空白分隔的非空片段数量。

- 参数 `text`：输入文本。
- 返回：单词数量。
#### `AsciiWordCount::AsciiWhitespaceCount`（方法）

```cpp
static SizeType AsciiWhitespaceCount(const char* data, SizeType length) noexcept
```

统计 ASCII 空白字符个数（空格与 0x09 到 0x0D）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：空白个数。
#### `AsciiWordCount::AsciiDigitCount`（方法）

```cpp
static SizeType AsciiDigitCount(const char* data, SizeType length) noexcept
```

统计 ASCII 十进制数字个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：数字个数。
#### `AsciiWordCount::AsciiLowerCount`（方法）

```cpp
static SizeType AsciiLowerCount(const char* data, SizeType length) noexcept
```

统计 ASCII 小写字母个数。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：小写字母个数。
#### `AsciiWordCount::IsAllAscii`（方法）

```cpp
static bool IsAllAscii(const char* data, SizeType length) noexcept
```

判定字节序列是否全部为 ASCII（非 0x80 以上字节）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：全部为 ASCII 返回 true。
#### `AsciiWordCount::AsciiWordCountInfra`（方法）

```cpp
static SizeType AsciiWordCountInfra(const char* data, SizeType length) noexcept
```

按 ASCII 字母数字分段统计词数（连续非字母数字视为分隔）。

- 参数 `data`：输入文本。
- 参数 `length`：字符数。
- 返回：词数。
## ASL/Text/BaseEncoding.h

#### `MakeDecodeTable`（方法）

```cpp
constexpr std::array<Int8, 128> MakeDecodeTable( const char (&alphabet)[N], SizeType count) noexcept
```

编译期生成「字符 → 值」反查表（-1 表示非法）。

- 参数 `alphabet`：字母表。
- 参数 `count`：字母表长度（≤ 128）。
#### `Base32Encoding`（类型）

```cpp
class Base32Encoding final {
```

Base32 编解码器（RFC 4648，含 = 填充）。

#### `Base32Encoding::Base32Encoding`（方法）

```cpp
Base32Encoding()
```

构造 `Base32Encoding`：按参数初始化实例。

#### `Base32Encoding::Encode`（方法）

```cpp
static String Encode(const std::vector<UInt8>& data)
```

编码。

#### `Base32Encoding::Decode`（方法）

```cpp
static bool Decode(StringView text, std::vector<UInt8>& output)
```

解码。

#### `Base58`（类型）

```cpp
class Base58 final {
```

Base58 编解码器（比特币字母表）。

#### `Base58::Base58`（方法）

```cpp
Base58()
```

构造 `Base58`：按参数初始化实例。

#### `Base58::Encode`（方法）

```cpp
static String Encode(const std::vector<UInt8>& data)
```

编码（256 进制 → 58 进制反复除法）。

#### `Base58::Decode`（方法）

```cpp
static bool Decode(StringView text, std::vector<UInt8>& output)
```

解码。

#### `Base85Encoding`（类型）

```cpp
class Base85Encoding final {
```

Base85（Z85）编解码器。

#### `Base85Encoding::Base85Encoding`（方法）

```cpp
Base85Encoding()
```

构造 `Base85Encoding`：按参数初始化实例。

#### `Base85Encoding::Encode`（方法）

```cpp
static String Encode(const std::vector<UInt8>& data)
```

编码（4 字节 → 5 字符）。

#### `Base85Encoding::Decode`（方法）

```cpp
static bool Decode(StringView text, std::vector<UInt8>& output)
```

解码（长度必须是 5 的倍数）。

#### `Base91`（类型）

```cpp
class Base91 final {
```

basE91 编解码器。

#### `Base91::Base91`（方法）

```cpp
Base91()
```

构造 `Base91`：按参数初始化实例。

#### `Base91::Encode`（方法）

```cpp
static bool Encode(const UInt8* data, SizeType size, std::string& output)
```

编码二进制数据。

#### `Base91::Encode`（方法）

```cpp
static bool Encode(const std::vector<UInt8>& data, std::string& output)
```

编码二进制数据（vector 版本）。

#### `Base91::Decode`（方法）

```cpp
static bool Decode(const char* text, SizeType size, std::vector<UInt8>& output)
```

解码文本。

#### `Base91::Decode`（方法）

```cpp
static bool Decode(const std::string& text, std::vector<UInt8>& output)
```

解码字符串。

#### `Base91::Alphabet`（方法）

```cpp
static const char* Alphabet() noexcept
```

91 字符编码表。

## ASL/Text/BoyerMooreSearch.h

#### `BoyerMooreMatch`（类型）

```cpp
struct BoyerMooreMatch {
```

一次匹配的位置与长度。

#### `BoyerMooreMatch::Index`（字段）

```cpp
SizeType Index
```

匹配起始下标（字节）。

#### `BoyerMooreMatch::Length`（字段）

```cpp
SizeType Length
```

匹配长度（等于模式长度）。

#### `BoyerMooreStats`（类型）

```cpp
struct BoyerMooreStats {
```

搜索过程的统计信息（用于证明跳转确实生效）。

#### `BoyerMooreStats::Comparisons`（字段）

```cpp
SizeType Comparisons
```

字符比较次数。

#### `BoyerMooreStats::Windows`（字段）

```cpp
SizeType Windows
```

尝试过的窗口数。

#### `BoyerMooreStats::Matches`（字段）

```cpp
SizeType Matches
```

命中次数。

#### `BoyerMooreSearch`（类型）

```cpp
class BoyerMooreSearch final {
```

BMH 子串搜索。

#### `BoyerMooreSearch::AlphabetSize`（字段）

```cpp
static constexpr SizeType AlphabetSize = 256
```

字母表大小（按字节）。

#### `BoyerMooreSearch::BoyerMooreSearch`（方法）

```cpp
BoyerMooreSearch()
```

静态类，禁止实例化。

#### `BoyerMooreSearch::BuildShiftTable`（方法）

```cpp
static void BuildShiftTable(StringView pattern, SizeType (&shift)[AlphabetSize])
```

建立坏字符跳转表。

- 参数 `pattern`：模式。
- 参数 `shift`：输出：256 项跳转距离。
#### `BoyerMooreSearch::Find`（方法）

```cpp
static SizeType Find(StringView text, StringView pattern, SizeType start = 0, BoyerMooreStats* stats = nullptr)
```

查找首次出现位置。

- 参数 `text`：被搜索文本。
- 参数 `pattern`：模式。
- 参数 `start`：起始下标。
- 参数 `stats`：可选统计输出。
- 返回：匹配下标；未找到返回 InvalidIndex。
#### `BoyerMooreSearch::FindAll`（方法）

```cpp
static void FindAll(StringView text, StringView pattern, Collections::List<BoyerMooreMatch>& matches, SizeType start = 0, SizeType limit = InvalidIndex)
```

查找全部匹配（不重叠，按出现顺序）。

- 参数 `text`：被搜索文本。
- 参数 `pattern`：模式。
- 参数 `matches`：输出列表（会先清空）。
- 参数 `start`：起始下标。
- 参数 `limit`：最多返回个数；InvalidIndex 表示不限。
#### `BoyerMooreSearch::Count`（方法）

```cpp
static SizeType Count(StringView text, StringView pattern, bool overlapping = false)
```

统计匹配次数。

- 参数 `text`：被搜索文本。
- 参数 `pattern`：模式。
- 参数 `overlapping`：是否允许重叠计数。
- 返回：匹配次数。
#### `BoyerMooreSearch::FindNaive`（方法）

```cpp
static SizeType FindNaive(StringView text, StringView pattern, SizeType start = 0, SizeType* comparisons = nullptr)
```

朴素搜索（仅用于对拍与基线比较）。

- 参数 `text`：被搜索文本。
- 参数 `pattern`：模式。
- 参数 `start`：起始下标。
- 参数 `comparisons`：可选：输出字符比较次数。
- 返回：匹配下标；未找到返回 InvalidIndex。
## ASL/Text/BracketBalance.h

#### `BracketBalance`（类型）

```cpp
class BracketBalance final {
```

括号配对检查工具。

#### `BracketBalance::BracketBalance`（方法）

```cpp
BracketBalance()
```

静态类，禁止实例化。

#### `BracketBalance::IsBalanced`（方法）

```cpp
static bool IsBalanced(StringView text, bool ignoreQuotes = true)
```

判断括号、方括号与花括号是否严格配对，忽略字符串与注释。

- 参数 `text`：输入文本。
- 参数 `ignoreQuotes`：是否忽略单/双引号内内容。
- 返回：配对合法返回 true。
## ASL/Text/BracketDepthScan.h

#### `BracketDepthScan`（类型）

```cpp
class BracketDepthScan final {
```

括号深度统计与配对校验。

- 说明：只维护一个深度计数器即可判断三种括号是否配对：遇到开括号加一、 闭括号减一，减到负数立刻判定不配对；扫描结束深度非零也会泄漏括号。 同时记录最大深度，可用于给嵌套结构预留栈空间。
#### `BracketDepthScan::BracketDepthScan`（方法）

```cpp
BracketDepthScan()
```

静态类，禁止实例化。

#### `BracketDepthScan::MaxDepth`（方法）

```cpp
static Int32 MaxDepth(const char* text, SizeType length) noexcept
```

统计最大嵌套深度。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：最大深度；不配对时返回 -1。
#### `BracketDepthScan::IsBalanced`（方法）

```cpp
static bool IsBalanced(const char* text, SizeType length) noexcept
```

判断三种括号是否配对。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：配对返回 true。
#### `BracketDepthScan::FirstUnbalanced`（方法）

```cpp
static SizeType FirstUnbalanced(const char* text, SizeType length) noexcept
```

定位第一个导致不配对的字符偏移。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：偏移；配对完整返回 length。
#### `BracketDepthScan::Count`（方法）

```cpp
static void Count(const char* text, SizeType length, SizeType& openCount, SizeType& closeCount) noexcept
```

统计开括号与闭括号个数。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `openCount`：输出开括号个数。
- 参数 `closeCount`：输出闭括号个数。
## ASL/Text/CaesarRot13.h

#### `CaesarRot13`（类型）

```cpp
class CaesarRot13 final {
```

ROT13 编解码工具。

#### `CaesarRot13::CaesarRot13`（方法）

```cpp
CaesarRot13()
```

静态类，禁止实例化。

#### `CaesarRot13::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

对 ASCII 字母执行 ROT13 变换。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/CamelCaseSplit.h

#### `CamelCaseSplit`（类型）

```cpp
class CamelCaseSplit final {
```

驼峰命名分词工具内核。

#### `CamelCaseSplit::CamelCaseSplit`（方法）

```cpp
CamelCaseSplit()
```

静态类，禁止实例化。

#### `CamelCaseSplit::IsUpper`（方法）

```cpp
static bool IsUpper(char ch) noexcept
```

判断大写字母。

- 参数 `ch`：输入字符。
- 返回：为大写返回 true。
#### `CamelCaseSplit::Split`（方法）

```cpp
static SizeType Split(StringView text, String* words, SizeType capacity)
```

按大小写与数字边界拆分驼峰标识符。

- 参数 `text`：输入文本。
- 参数 `words`：输出词数组。
- 参数 `capacity`：输出容量。
- 返回：词数，容量不足返回 0。
#### `CamelCaseSplit::JoinLower`（方法）

```cpp
static SizeType JoinLower(StringView text, char separator, String& output)
```

拆分后转小写并用分隔符连接。

- 参数 `text`：输入文本。
- 参数 `separator`：分隔符。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/CharClassKernels.h

#### `CharClassKernels`（类型）

```cpp
class CharClassKernels final {
```

ASCII 字符分类批量扫描内核内核。

#### `CharClassKernels::CharClassKernels`（方法）

```cpp
CharClassKernels()
```

静态类，禁止实例化。

#### `CharClassKernels::IsWhite`（方法）

```cpp
static bool IsWhite(char ch) noexcept
```

判断 ASCII 空白字符。

- 参数 `ch`：待判断字符。
- 返回：为空白返回 true。
#### `CharClassKernels::IsDigit`（方法）

```cpp
static bool IsDigit(char ch) noexcept
```

判断 ASCII 十进制数字。

- 参数 `ch`：待判断字符。
- 返回：为数字返回 true。
#### `CharClassKernels::IsHexDigit`（方法）

```cpp
static bool IsHexDigit(char ch) noexcept
```

判断 ASCII 十六进制数字。

- 参数 `ch`：待判断字符。
- 返回：为十六进制数字返回 true。
#### `CharClassKernels::CountClass`（方法）

```cpp
static SizeType CountClass(StringView text, UInt32 mask) noexcept
```

按位掩码统计字符类别数量（1=数字、2=字母、4=空白、8=十六进制）。

- 参数 `text`：输入文本。
- 参数 `mask`：类别掩码。
- 返回：命中字符数。
## ASL/Text/CharFrequencyScan.h

#### `CharFrequencyScan`（类型）

```cpp
class CharFrequencyScan final {
```

256 桶字节频次统计。

- 说明：桶数组由调用方提供（通常放在栈上，2KB），单遍累加； 最高频、不同字节数、熵估算都由同一份桶推出，不必重扫文本。
#### `CharFrequencyScan::CharFrequencyScan`（方法）

```cpp
CharFrequencyScan()
```

静态类，禁止实例化。

#### `CharFrequencyScan::Histogram`（方法）

```cpp
static SizeType Histogram(const char* text, SizeType length, SizeType* buckets) noexcept
```

统计字节频次。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `buckets`：输出 256 个桶（会被清零）。
- 返回：统计的字节数。
#### `CharFrequencyScan::MostFrequent`（方法）

```cpp
static Byte MostFrequent(const SizeType* buckets, SizeType& count) noexcept
```

取出现最多的字节。

- 参数 `buckets`：桶数组。
- 参数 `count`：输出出现次数。
- 返回：字节值；并列时取较小值。
#### `CharFrequencyScan::DistinctCount`（方法）

```cpp
static SizeType DistinctCount(const SizeType* buckets) noexcept
```

统计不同字节数。

- 参数 `buckets`：桶数组。
- 返回：不同字节个数。
#### `CharFrequencyScan::CountOf`（方法）

```cpp
static SizeType CountOf(const SizeType* buckets, Byte value) noexcept
```

统计某个字节的出现次数。

- 参数 `buckets`：桶数组。
- 参数 `value`：字节值。
- 返回：出现次数。
#### `CharFrequencyScan::Total`（方法）

```cpp
static SizeType Total(const SizeType* buckets) noexcept
```

统计总样本数。

- 参数 `buckets`：桶数组。
- 返回：总样本数。
## ASL/Text/CodePointOps.h

#### `CodePointOps`（类型）

```cpp
class CodePointOps final {
```

UTF-8 码点扫描与边界工具。

#### `CodePointOps::CodePointOps`（方法）

```cpp
CodePointOps()
```

静态类，禁止实例化。

#### `CodePointOps::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计 UTF-8 码点数量。

- 参数 `text`：输入文本。
- 返回：码点数量（按首字节非续字节计）。
#### `CodePointOps::Encode`（方法）

```cpp
static SizeType Encode(UInt32 code, char* output, SizeType capacity) noexcept
```

把码点编码为 UTF-8。

- 参数 `code`：Unicode 码点。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：容量。
- 返回：写入字节数，非法或容量不足返回 0。
#### `CodePointOps::NextBoundary`（方法）

```cpp
static bool NextBoundary(StringView text, SizeType from, SizeType& next) noexcept
```

求 from 之后下一个码点边界的字节下标。

- 参数 `text`：输入文本。
- 参数 `from`：当前下标。
- 参数 `next`：输出下一个边界。
- 返回：from 小于长度返回 true。
## ASL/Text/CollapseWhitespace.h

#### `CollapseWhitespace`（类型）

```cpp
class CollapseWhitespace final {
```

连续空白折叠工具。

#### `CollapseWhitespace::CollapseWhitespace`（方法）

```cpp
CollapseWhitespace()
```

静态类，禁止实例化。

#### `CollapseWhitespace::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output, char replacement = ' ')
```

把连续 ASCII 空白折叠为单个替换字符并去除首尾空白。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 参数 `replacement`：折叠后的替换字符，默认空格。
- 返回：输出字节数。
## ASL/Text/ColumnLayoutKernels.h

#### `ColumnLayoutKernels`（类型）

```cpp
class ColumnLayoutKernels final {
```

制表分列宽度计算与行排版内核内核。

#### `ColumnLayoutKernels::ColumnLayoutKernels`（方法）

```cpp
ColumnLayoutKernels()
```

静态类，禁止实例化。

#### `ColumnLayoutKernels::MeasureWidths`（方法）

```cpp
static bool MeasureWidths(StringView text, SizeType* widths, SizeType count)
```

统计每个制表分割列的最大宽度。

- 参数 `text`：输入文本。
- 参数 `widths`：输出宽度数组（先清零）。
- 参数 `count`：列数。
- 返回：列数大于 0 返回 true。
#### `ColumnLayoutKernels::FormatRow`（方法）

```cpp
static SizeType FormatRow(const StringView* fields, SizeType count, const SizeType* widths, String& output)
```

按列宽填充空格排版一行。

- 参数 `fields`：字段视图数组。
- 参数 `count`：字段数。
- 参数 `widths`：列宽数组。
- 参数 `output`：输出字符串（追加）。
- 返回：追加字符数。
#### `ColumnLayoutKernels::TotalWidth`（方法）

```cpp
static SizeType TotalWidth(const SizeType* widths, SizeType count) noexcept
```

求各列宽之和。

- 参数 `widths`：列宽数组。
- 参数 `count`：列数。
- 返回：总宽度。
## ASL/Text/CommaTokenSplit.h

#### `CommaTokenSplit`（类型）

```cpp
class CommaTokenSplit final {
```

按逗号切分与归一化词元。

#### `CommaTokenSplit::CommaTokenSplit`（方法）

```cpp
CommaTokenSplit()
```

静态类，禁止实例化。

#### `CommaTokenSplit::Split`（方法）

```cpp
static Collections::List<StringView> Split(StringView text) noexcept
```

按分隔符切分并返回非空词元视图列表（零拷贝）。

- 参数 `text`：输入文本。
- 返回：词元视图列表。
#### `CommaTokenSplit::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计按分隔符切分后的非空词元个数。

- 参数 `text`：输入文本。
- 返回：词元个数。
#### `CommaTokenSplit::First`（方法）

```cpp
static StringView First(StringView text) noexcept
```

取首个非空词元；没有时返回空视图。

- 参数 `text`：输入文本。
- 返回：首个词元视图。
#### `CommaTokenSplit::Longest`（方法）

```cpp
static StringView Longest(StringView text) noexcept
```

取最长的非空词元；长度相同时取最早出现者。

- 参数 `text`：输入文本。
- 返回：最长词元视图。
#### `CommaTokenSplit::Normalize`（方法）

```cpp
static String Normalize(StringView text, char joiner) noexcept
```

把词元用指定连接符重新拼接。

- 参数 `text`：输入文本。
- 参数 `joiner`：连接字符。
- 返回：拼接后的新字符串。
## ASL/Text/CommonPrefixScan.h

#### `CommonPrefixScan`（类型）

```cpp
class CommonPrefixScan final {
```

文本公共前缀长度（按 8 字节块跳过相同段）。

- 说明：前缀往往很长（路径、键名、日志行），按机器字比较可减少比较次数； 尾部不足一个字时退回逐字节比较，避免越界读。
#### `CommonPrefixScan::CommonPrefixScan`（方法）

```cpp
CommonPrefixScan()
```

静态类，禁止实例化。

#### `CommonPrefixScan::Length`（方法）

```cpp
static SizeType Length(StringView left, StringView right) noexcept
```

求两个文本的公共前缀长度。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：公共前缀字节数。
#### `CommonPrefixScan::IsPrefix`（方法）

```cpp
static bool IsPrefix(StringView prefix, StringView text) noexcept
```

判断一个文本是否为另一个的前缀。

- 参数 `prefix`：候选前缀。
- 参数 `text`：完整文本。
- 返回：是前缀返回 true。
#### `CommonPrefixScan::All`（方法）

```cpp
static SizeType All(const StringView* items, SizeType count) noexcept
```

对一组文本求公共前缀长度。

- 参数 `items`：文本数组。
- 参数 `count`：文本个数。
- 返回：全部文本的公共前缀长度；空数组返回 0。
#### `CommonPrefixScan::StripPrefix`（方法）

```cpp
static StringView StripPrefix(StringView text, StringView prefix) noexcept
```

去掉公共前缀后的剩余部分。

- 参数 `text`：文本。
- 返回：剩余视图。
## ASL/Text/ContainsIgnoreCase.h

#### `ContainsIgnoreCase`（类型）

```cpp
class ContainsIgnoreCase final {
```

忽略大小写子串包含工具。

#### `ContainsIgnoreCase::ContainsIgnoreCase`（方法）

```cpp
ContainsIgnoreCase()
```

静态类，禁止实例化。

#### `ContainsIgnoreCase::Contains`（方法）

```cpp
static bool Contains(StringView text, StringView pattern)
```

判断文本是否包含指定子串，比较时忽略 ASCII 大小写。

- 参数 `text`：被搜索文本。
- 参数 `pattern`：模式串，空串视为总是命中。
- 返回：包含返回 true。
## ASL/Text/CountChar.h

#### `CountChar`（类型）

```cpp
class CountChar final {
```

指定字符出现次数统计工具。

#### `CountChar::CountChar`（方法）

```cpp
CountChar()
```

静态类，禁止实例化。

#### `CountChar::Count`（方法）

```cpp
static SizeType Count(StringView text, char target)
```

统计文本中目标字节出现的次数。

- 参数 `text`：输入文本。
- 参数 `target`：目标字节。
- 返回：出现次数。
## ASL/Text/DecimalPairTable.h

#### `DecimalPairTable`（类型）

```cpp
class DecimalPairTable final {
```

整数转十进制文本（两位一组查表）。

- 说明：先把 200 项的 "00".."99" 两字符表按从低位到高位倒序写入， 再整体反转，避免逐位除法与取模的乘法链。
#### `DecimalPairTable::DecimalPairTable`（方法）

```cpp
DecimalPairTable()
```

静态类，禁止实例化。

#### `DecimalPairTable::DigitCount`（方法）

```cpp
static SizeType DigitCount(UInt32 value) noexcept
```

估算十进制位数。

- 参数 `value`：输入值。
- 返回：位数（0 记 1 位）。
#### `DecimalPairTable::Format`（方法）

```cpp
static String Format(UInt32 value)
```

把无符号整数格式化为十进制文本。

- 参数 `value`：输入值。
- 返回：十进制字符串。
#### `DecimalPairTable::FormatInto`（方法）

```cpp
static SizeType FormatInto(UInt32 value, char* output, SizeType capacity) noexcept
```

把整数写入调用方缓冲。

- 参数 `value`：输入值。
- 参数 `output`：输出缓冲，建议至少 10 字节。
- 参数 `capacity`：缓冲容量。
- 返回：写入的字符数；容量不足返回 0。
## ASL/Text/DelimiterScan.h

#### `DelimiterScan`（类型）

```cpp
class DelimiterScan final {
```

按单字节分隔符切分并输出偏移（零拷贝）。

- 说明：输出的是 (起始偏移, 长度) 而不是子串，调用方按需切片； 这样切分阶段完全不分配，适合先计数再取用的大文本。
#### `DelimiterScan::Span`（类型）

```cpp
struct Span {
```

片段位置。

#### `DelimiterScan::Span::Offset`（字段）

```cpp
SizeType Offset
```

片段起始偏移。

#### `DelimiterScan::Span::Length`（字段）

```cpp
SizeType Length
```

片段长度。

#### `DelimiterScan::DelimiterScan`（方法）

```cpp
DelimiterScan()
```

静态类，禁止实例化。

#### `DelimiterScan::Count`（方法）

```cpp
static SizeType Count(const char* text, SizeType length, char delimiter, bool keepEmpty) noexcept
```

统计片段个数。

- 参数 `text`：文本。
- 参数 `length`：长度。
- 参数 `delimiter`：分隔符。
- 参数 `keepEmpty`：是否把空片段计入。
- 返回：片段个数。
#### `DelimiterScan::Split`（方法）

```cpp
static SizeType Split(const char* text, SizeType length, char delimiter, Span* spans, SizeType capacity, bool keepEmpty) noexcept
```

切分并把片段偏移写入调用方数组。

- 参数 `text`：文本。
- 参数 `length`：长度。
- 参数 `delimiter`：分隔符。
- 参数 `spans`：输出数组。
- 参数 `capacity`：数组容量。
- 参数 `keepEmpty`：是否保留空片段。
- 返回：实际写入的片段个数。
## ASL/Text/Diff.h

#### `Diff`（类型）

```cpp
class Diff final {
```

文本差分器：Myers 1986 O(ND) 最短编辑脚本 + 统一格式（unified diff）输出。

- 说明：无状态工具类，禁止构造。所有入口都是静态函数；输入的 `StringView` 只被引用，不会复制，因此返回的 `Edit::Text` 依赖调用方缓冲区 的生命周期。
#### `Diff::EditKind`（类型）

```cpp
enum class EditKind : UInt8 {
```

编辑操作种类。

- 说明：只有三种：Myers 的 SES 不允许「替换」，一次替换会被表示成 相邻的一次 Delete 加一次 Insert。
#### `Diff::Equal`（枚举值）

```cpp
Equal
```

两侧都有该行（LCS 中的匹配行）。

#### `Diff::Insert`（枚举值）

```cpp
Insert
```

该行只出现在右侧，需要插入。

#### `Diff::Delete`（枚举值）

```cpp
Delete
```

该行只出现在左侧，需要删除。

#### `Diff::Edit`（类型）

```cpp
struct Edit final {
```

一条编辑记录。文本是输入视图的切片，不拥有内存。

#### `Diff::Edit::Kind`（字段）

```cpp
EditKind Kind
```

操作种类。

#### `Diff::Edit::Text`（字段）

```cpp
StringView Text
```

指向对应输入序列中某一项的视图（不拥有内存）。

#### `Diff::Result`（类型）

```cpp
struct Result final {
```

差分结果。

#### `Diff::Result::Edits`（字段）

```cpp
Collections::List<Edit> Edits
```

从左到右的合并编辑序列。

- 说明：按顺序应用后，left 会变成 right。提前放弃时（见 `Compute`） 本列表为空。
#### `Diff::Result::Distance`（字段）

```cpp
SizeType Distance
```

编辑距离（插入数 + 删除数，即 Myers 的 D）。

#### `Diff::Result::CommonLength`（字段）

```cpp
SizeType CommonLength
```

最长公共子序列（LCS）长度。

- 说明：与 Distance 满足 `Distance = (N - CommonLength) + (M - CommonLength)`。 提前放弃时无法确定，固定为 0。
#### `Diff::Diff`（方法）

```cpp
Diff()
```

禁止构造：本类只提供静态算法入口。

#### `Diff::Compute`（方法）

```cpp
static Result Compute(const Collections::List<StringView>& left, const Collections::List<StringView>& right, SizeType maxDistance = 0)
```

对已切分好的行 / 项序列执行 Myers 差分。

- 参数 `left`：左侧序列（旧文本的行）。
- 参数 `right`：右侧序列（新文本的行）。
- 参数 `maxDistance`：编辑距离上限；0 表示不限制。非 0 且实际距离超过该值时提前返回， 此时 `Distance == maxDistance + 1`、`Edits` 为空。
- 返回：差分结果；`Edits` 为从左到右的合并序列，`Distance` 为 D， `CommonLength` 为 LCS 长度。
- 说明：时间复杂度 O((N+M)*D)，空间复杂度 O(D^2)（trace 快照）外加结果本身。 内层循环只保存 [-d, d] 的 V 片段，因此 trace 总共约 (D+1)^2 个 ptrdiff_t，而不是每轮一份完整的 2(N+M)+1 数组。 maxDistance 适合「只关心差异是否过大」的快速判定：它在第 maxDistance 轮结束仍未见终点时立即放弃，避免 D 很大时 trace 的 平方级内存膨胀。
#### `Diff::ComputeLines`（方法）

```cpp
static Result ComputeLines(StringView left, StringView right)
```

便捷入口：把两段文本按 '\n' 切分后做差分。

- 参数 `left`：左侧完整文本。
- 参数 `right`：右侧完整文本。
- 返回：差分结果；`Edit::Text` 指向 / 的缓冲区。
- 说明：切分规则：以 '\n' 为分隔符，行内容不含 '\n'；末尾的 '\n' 不会额外 产生一个空行（"a\nb\n" 是两行），空文本是零行。因此本函数与常见 文本编辑器的「行」概念一致。CRLF 的 '\r' 属于行内容，不做剥离。
#### `Diff::FormatUnified`（方法）

```cpp
static String FormatUnified(const Result& result, StringView leftName, StringView rightName, SizeType contextLines = 3)
```

把差分结果格式化为统一格式（unified diff）。

- 参数 `result`：由 `Compute` / `ComputeLines` 得到的结果。
- 参数 `leftName`：左文件名，写入 `---` 头。
- 参数 `rightName`：右文件名，写入 `+++` 头。
- 参数 `contextLines`：每个 hunk 在改动前后保留的上下文行数，默认 3。
- 返回：以 '\n' 结尾的 diff 文本；无改动时只含两行文件头。
- 说明：输出严格遵循 unified diff 约定： --- leftName +++ rightName @@ -a,b +c,d @@ 上下文行 -删除行 +插入行 hunk 头中的 a / c 是 1 起始的行号，b / d 是行数；当某侧行数为 0 （纯插入或纯删除）时，行号取插入点之前已消费的行数，与 GNU diff 的 `-0,0` 风格一致。相邻改动之间若只隔不超过 `2 * contextLines` 行上下文，就合并进同一个 hunk。
#### `Diff::Similarity`（方法）

```cpp
static Float64 Similarity(const Result& result, const Collections::List<StringView>& left, const Collections::List<StringView>& right)
```

计算简单相似度：LCS 长度 / 两侧较长序列长度。

- 参数 `result`：对应的差分结果。
- 参数 `left`：左侧序列（用于取长度）。
- 参数 `right`：右侧序列（用于取长度）。
- 返回：两侧都为空时为 1.0；否则为 `CommonLength / max(|left|, |right|)`，范围 [0,1]。
- 说明：用较长侧作分母而不是较短侧，避免「短串完全包含在长串里」时 相似度虚高为 1.0。该度量与编辑距离的关系是 `Similarity = 1 - Distance / (|left| + |right|)` 只在两侧等长时成立， 一般情况请以本函数的定义为准。提前放弃的结果（CommonLength=0）会得到 0。
## ASL/Text/DisplayWidth.h

#### `CharWidth`（类型）

```cpp
class CharWidth final {
```

Unicode 码点的终端显示宽度。

#### `CharWidth::Of`（方法）

```cpp
static SizeType Of(UInt32 codePoint) noexcept
```

取码点的显示列数（0 / 1 / 2）。

- 参数 `codePoint`：Unicode 码点；非法值按 1 列处理。
- 返回：列数。
#### `CharWidth::IsWide`（方法）

```cpp
static bool IsWide(UInt32 codePoint) noexcept
```

码点是否为东亚宽 / 全角字符。

- 参数 `codePoint`：Unicode 码点。
- 返回：宽度为 2 时 true。
#### `CharWidth::IsZeroWidth`（方法）

```cpp
static bool IsZeroWidth(UInt32 codePoint) noexcept
```

码点是否为零宽字符。

- 参数 `codePoint`：Unicode 码点。
- 返回：宽度为 0 时 true。
#### `CharWidth::DecodeUtf8`（方法）

```cpp
static UInt32 DecodeUtf8(const char* data, SizeType length, SizeType& index) noexcept
```

从 UTF-8 字节串解码一个码点。

- 参数 `data`：字节串首地址。
- 参数 `length`：字节串长度。
- 参数 `index`：输入输出下标；非法序列只前进 1 字节。
- 返回：码点；非法序列返回 U+FFFD。
#### `CharWidth::IsValidUtf8`（方法）

```cpp
static bool IsValidUtf8(const char* data, SizeType length) noexcept
```

字节串是否为合法 UTF-8。

- 参数 `data`：字节串首地址。
- 参数 `length`：字节长度。
- 返回：全部字节都合法时 true。
#### `WidthAlignment`（类型）

```cpp
enum class WidthAlignment : UInt8 {
```

按显示宽度补齐时的对齐方式。

#### `Left`（枚举值）

```cpp
Left
```

左对齐（右侧补空格）。

#### `Right`（枚举值）

```cpp
Right
```

右对齐（左侧补空格）。

#### `Center`（枚举值）

```cpp
Center
```

居中（两侧补空格，右侧多一个）。

#### `DisplayWidth`（类型）

```cpp
class DisplayWidth final {
```

字符串的终端显示宽度与按列排版。

#### `DisplayWidth::Of`（方法）

```cpp
static SizeType Of(const char* data, SizeType length) noexcept
```

计算字节串的显示列数。

- 参数 `data`：字节串首地址（UTF-8）。
- 参数 `length`：字节长度。
- 返回：列数。
#### `DisplayWidth::Of`（方法）

```cpp
static SizeType Of(const String& text) noexcept
```

计算字符串的显示列数。

- 参数 `text`：文本。
- 返回：列数。
#### `DisplayWidth::Of`（方法）

```cpp
static SizeType Of(StringView text) noexcept
```

计算字符串视图的显示列数。

- 参数 `text`：文本视图。
- 返回：列数。
#### `DisplayWidth::Truncate`（方法）

```cpp
static String Truncate(const String& text, SizeType maxWidth)
```

按显示宽度截断，保证不在 UTF-8 码点中间切断。

- 参数 `text`：文本。
- 参数 `maxWidth`：最大列数；放不下的宽字符整体丢弃（不补空格）。
- 返回：截断后的文本。
#### `DisplayWidth::Pad`（方法）

```cpp
static String Pad(const String& text, SizeType width, WidthAlignment alignment = WidthAlignment::Left)
```

按显示宽度补齐到指定列数。

- 参数 `text`：文本。
- 参数 `width`：目标列数；原文本更宽时原样返回。
- 参数 `alignment`：对齐方式。
- 返回：补齐后的文本。
#### `DisplayWidth::Split`（方法）

```cpp
static Collections::List<String> Split(const String& text, SizeType width)
```

按显示宽度切成若干段（每段不超过指定列数）。

- 参数 `text`：文本。
- 参数 `width`：每段最大列数，至少 1。
- 返回：段列表；空文本返回含一个空串的列表。
## ASL/Text/EllipsisMiddle.h

#### `EllipsisMiddle`（类型）

```cpp
class EllipsisMiddle final {
```

中间省略截断工具。

#### `EllipsisMiddle::EllipsisMiddle`（方法）

```cpp
EllipsisMiddle()
```

静态类，禁止实例化。

#### `EllipsisMiddle::Fit`（方法）

```cpp
static SizeType Fit(StringView text, SizeType maxLength, String& output, StringView ellipsis = StringView("..."))
```

在中间放置省略号，把文本压缩到指定最大长度。

- 参数 `text`：输入文本。
- 参数 `maxLength`：最大输出长度。
- 参数 `output`：输出字符串（先清空）。
- 参数 `ellipsis`：省略标记，默认三个点。
- 返回：输出字节数。
## ASL/Text/Encoding.h

#### `ConversionResult`（类型）

```cpp
enum class ConversionResult : UInt8 {
```

转换结果

#### `Success`（枚举值）

```cpp
Success = 0,           // 全部转换成功
```

枚举值 `Success`。

#### `InvalidSequence`（枚举值）

```cpp
InvalidSequence = 1,   // 输入含非法序列
```

枚举值 `InvalidSequence`。

#### `IncompleteSequence`（枚举值）

```cpp
IncompleteSequence = 2 // 输入在字符中间被截断
```

枚举值 `IncompleteSequence`。

#### `ReplacementCharacter`（字段）

```cpp
inline constexpr UInt32 ReplacementCharacter = 0xFFFD
```

替换字符 U+FFFD（解码失败时使用）

#### `MaxCodePoint`（字段）

```cpp
inline constexpr UInt32 MaxCodePoint = 0x10FFFF
```

保存 `MaxCodePoint` 的状态；类型与取值范围见声明。

#### `Surrogates`（类型）

```cpp
class Surrogates {
```

类型 `Surrogates`：职责与用法见下列公开成员。

#### `Surrogates::IsValidCodePoint`（方法）

```cpp
static inline constexpr bool IsValidCodePoint(UInt32 codePoint) noexcept
```

判断是否为合法 Unicode 码点（排除代理项区间 D800..DFFF）

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Surrogates::IsHighSurrogate`（方法）

```cpp
static inline constexpr bool IsHighSurrogate(UInt16 value) noexcept
```

是否为高位代理项

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Surrogates::IsLowSurrogate`（方法）

```cpp
static inline constexpr bool IsLowSurrogate(UInt16 value) noexcept
```

是否为低位代理项

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Surrogates::CombineSurrogates`（方法）

```cpp
static inline constexpr UInt32 CombineSurrogates(UInt16 high, UInt16 low) noexcept
```

由代理项对还原码点

- 参数 `high`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8Codec`（类型）

```cpp
class Utf8Codec {
```

类型 `Utf8Codec`：职责与用法见下列公开成员。

#### `Utf8Codec::Utf8SequenceLength`（方法）

```cpp
static inline constexpr SizeType Utf8SequenceLength(UInt8 lead) noexcept
```

由首字节推断 UTF-8 序列长度（非法首字节返回 0）

- 参数 `lead`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8Codec::EncodeUtf8`（方法）

```cpp
static inline SizeType EncodeUtf8(UInt32 codePoint, char* destination) noexcept
```

编码一个码点到 UTF-8，返回写入的字节数（0 表示码点非法）

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8Codec::DecodeUtf8`（方法）

```cpp
static inline SizeType DecodeUtf8(const char* source, SizeType available, UInt32& codePoint) noexcept
```

解码一个 UTF-8 序列；成功返回消耗的字节数，失败返回 0

- 参数 `source`：源对象或源数据。
- 参数 `available`：其类型与用途由方法签名决定。
- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8Codec::EncodeUtf16`（方法）

```cpp
static inline SizeType EncodeUtf16(UInt32 codePoint, char16_t* destination) noexcept
```

编码到 UTF-16，返回写入的单元数（1 或 2；0 表示码点非法）

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8Codec::DecodeUtf16`（方法）

```cpp
static inline SizeType DecodeUtf16(const char16_t* source, SizeType available, UInt32& codePoint) noexcept
```

解码一个 UTF-16 序列

- 参数 `source`：源对象或源数据。
- 参数 `available`：其类型与用途由方法签名决定。
- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8Codec::FindFirstNonAsciiAvx2`（方法）

```cpp
ASL_AVX2_TARGET static inline SizeType FindFirstNonAsciiAvx2(const char* data, SizeType start, SizeType length) noexcept
```

AVX2 查找第一个非 ASCII 字节（32 字节块）。

#### `Utf8Codec::WidenAsciiToUtf16Avx2`（方法）

```cpp
ASL_AVX2_TARGET static inline void WidenAsciiToUtf16Avx2(const char* source, char16_t* destination, SizeType count) noexcept
```

AVX2 把 ASCII 字节零扩展成 UTF-16 单元（32 字节块）。

#### `Utf8Codec::WidenAsciiToUtf32Avx2`（方法）

```cpp
ASL_AVX2_TARGET static inline void WidenAsciiToUtf32Avx2(const char* source, char32_t* destination, SizeType count) noexcept
```

AVX2 把 ASCII 字节零扩展成 UTF-32 码点。

#### `Utf8Codec::WidenAsciiUtf16ToUtf32Avx2`（方法）

```cpp
ASL_AVX2_TARGET static inline void WidenAsciiUtf16ToUtf32Avx2(const char16_t* source, char32_t* destination, SizeType count) noexcept
```

AVX2 把 ASCII UTF-16 单元零扩展成 UTF-32 码点。

#### `Utf8Codec::FindFirstNonAsciiUtf16Avx2`（方法）

```cpp
ASL_AVX2_TARGET static inline SizeType FindFirstNonAsciiUtf16Avx2(const char16_t* data, SizeType start, SizeType length) noexcept
```

AVX2 查找第一个非 ASCII 的 UTF-16 单元（16 单元块）。

#### `Utf8Codec::NarrowAsciiFromUtf16Avx2`（方法）

```cpp
ASL_AVX2_TARGET static inline void NarrowAsciiFromUtf16Avx2(const char16_t* source, char* destination, SizeType count) noexcept
```

AVX2 把 ASCII UTF-16 单元压成单字节（16 单元块）。

#### `Utf8Codec::FindFirstNonAscii`（方法）

```cpp
static inline SizeType FindFirstNonAscii(const char* data, SizeType start, SizeType length) noexcept
```

找到 [start, length) 中第一个非 ASCII 字节的位置（全部为 ASCII 时返回 length）。

- 参数 `data`：输入缓冲区首地址。
- 参数 `start`：起始下标。
- 参数 `length`：输入总长度。
- 返回：第一个 >= 0x80 的字节下标。
#### `Utf8Codec::WidenAsciiToUtf16`（方法）

```cpp
static inline void WidenAsciiToUtf16(const char* source, char16_t* destination, SizeType count) noexcept
```

把 count 个 ASCII 字节零扩展成 UTF-16 单元。

- 参数 `source`：ASCII 源（每字节都 < 0x80）。
- 参数 `destination`：输出缓冲区，须能容纳 count 个 char16_t。
- 参数 `count`：字节数。
#### `Utf8Codec::WidenAsciiToUtf32`（方法）

```cpp
static inline void WidenAsciiToUtf32(const char* source, char32_t* destination, SizeType count) noexcept
```

把 count 个 ASCII 字节零扩展成 UTF-32 码点。

- 参数 `source`：ASCII 源（每字节都 < 0x80）。
- 参数 `destination`：输出缓冲区，须能容纳 count 个 char32_t。
- 参数 `count`：字节数。
#### `Utf8Codec::WidenAsciiUtf16ToUtf32`（方法）

```cpp
static inline void WidenAsciiUtf16ToUtf32(const char16_t* source, char32_t* destination, SizeType count) noexcept
```

把 count 个 ASCII UTF-16 单元零扩展成 UTF-32 码点。

- 参数 `source`：ASCII 源（每个单元都 < 0x80）。
- 参数 `destination`：输出缓冲区，须能容纳 count 个 char32_t。
- 参数 `count`：单元数。
#### `Utf8Codec::FindFirstNonAsciiUtf16`（方法）

```cpp
static inline SizeType FindFirstNonAsciiUtf16(const char16_t* data, SizeType start, SizeType length) noexcept
```

找到 [start, length) 中第一个非 ASCII 的 UTF-16 单元位置。

- 参数 `data`：输入缓冲区首地址。
- 参数 `start`：起始下标。
- 参数 `length`：输入总长度（单元数）。
- 返回：第一个 >= 0x80 的单元下标。
#### `Utf8Codec::NarrowAsciiFromUtf16`（方法）

```cpp
static inline void NarrowAsciiFromUtf16(const char16_t* source, char* destination, SizeType count) noexcept
```

把 count 个 ASCII UTF-16 单元压成单字节。

- 参数 `source`：ASCII 源（每个单元都 < 0x80）。
- 参数 `destination`：输出缓冲区，须能容纳 count 字节。
- 参数 `count`：单元数。
#### `Utf8Codec::ConvertUtf8ToUtf16`（方法）

```cpp
static inline ConversionResult ConvertUtf8ToUtf16(Collections::Span<const char> source, Collections::List<char16_t>& destination)
```

UTF-8 -> UTF-16

#### `Utf8Codec::ConvertUtf16ToUtf8`（方法）

```cpp
static inline ConversionResult ConvertUtf16ToUtf8(Collections::Span<const char16_t> source, Collections::List<char>& destination)
```

UTF-16 -> UTF-8

#### `Utf8Codec::ConvertUtf8ToUtf32`（方法）

```cpp
static inline ConversionResult ConvertUtf8ToUtf32(Collections::Span<const char> source, Collections::List<char32_t>& destination)
```

UTF-8 -> UTF-32

#### `Utf8Codec::ConvertUtf32ToUtf8`（方法）

```cpp
static inline ConversionResult ConvertUtf32ToUtf8(Collections::Span<const char32_t> source, Collections::List<char>& destination)
```

UTF-32 -> UTF-8

#### `Utf8Codec::ConvertUtf16ToUtf32`（方法）

```cpp
static inline ConversionResult ConvertUtf16ToUtf32(Collections::Span<const char16_t> source, Collections::List<char32_t>& destination)
```

UTF-16 -> UTF-32

#### `Utf8Codec::ConvertUtf32ToUtf16`（方法）

```cpp
static inline ConversionResult ConvertUtf32ToUtf16(Collections::Span<const char32_t> source, Collections::List<char16_t>& destination)
```

UTF-32 -> UTF-16

#### `Utf8Codec::IsValidUtf8`（方法）

```cpp
static inline bool IsValidUtf8(Collections::Span<const char> source) noexcept
```

校验 UTF-8 序列是否完全合法

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8Codec::CountCodePointsUtf8`（方法）

```cpp
static inline SizeType CountCodePointsUtf8(Collections::Span<const char> source) noexcept
```

统计 UTF-8 串中的码点个数（非法字节按 1 个码点计）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding`（类型）

```cpp
class Encoding final {
```

类型 `Encoding`：职责与用法见下列公开成员。

#### `Encoding::Kind`（类型）

```cpp
enum class Kind : UInt8 {
```

类型 `Kind`：职责与用法见下列公开成员。

#### `Encoding::Utf8`（枚举值）

```cpp
Utf8 = 0
```

枚举值 `Utf8`。

#### `Encoding::Utf16`（枚举值）

```cpp
Utf16 = 1
```

枚举值 `Utf16`。

#### `Encoding::Ascii`（枚举值）

```cpp
Ascii = 2
```

枚举值 `Ascii`。

#### `Encoding::Latin1`（枚举值）

```cpp
Latin1 = 3
```

枚举值 `Latin1`。

#### `Encoding::Utf8Bom`（枚举值）

```cpp
Utf8Bom = 4
```

枚举值 `Utf8Bom`。

#### `Encoding::Utf16Be`（枚举值）

```cpp
Utf16Be = 5
```

枚举值 `Utf16Be`。

#### `Encoding::Utf32`（枚举值）

```cpp
Utf32 = 6
```

枚举值 `Utf32`。

#### `Encoding::Utf32Be`（枚举值）

```cpp
Utf32Be = 7
```

枚举值 `Utf32Be`。

#### `Encoding::Encoding`（方法）

```cpp
Encoding() noexcept : kind(Kind::Utf8)
```

提供 `Encoding` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Utf8`（方法）

```cpp
static Encoding Utf8() noexcept
```

提供 `Utf8` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Utf8Bom`（方法）

```cpp
static Encoding Utf8Bom() noexcept
```

带 BOM 的 UTF-8（对应 .NET 的 Encoding.UTF8）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Utf16`（方法）

```cpp
static Encoding Utf16() noexcept
```

提供 `Utf16` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Utf16Be`（方法）

```cpp
static Encoding Utf16Be() noexcept
```

UTF-16 大端（对应 .NET 的 Encoding.BigEndianUnicode，代码页 1201）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Utf32`（方法）

```cpp
static Encoding Utf32() noexcept
```

UTF-32 小端（对应 .NET 的 Encoding.UTF32，代码页 12000，带 BOM）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Utf32Be`（方法）

```cpp
static Encoding Utf32Be() noexcept
```

UTF-32 大端（代码页 12001，带 BOM）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Unicode`（方法）

```cpp
static Encoding Unicode() noexcept
```

.NET 命名别名：Encoding.Unicode（UTF-16 小端）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::BigEndianUnicode`（方法）

```cpp
static Encoding BigEndianUnicode() noexcept
```

.NET 命名别名：Encoding.BigEndianUnicode（UTF-16 大端）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Ascii`（方法）

```cpp
static Encoding Ascii() noexcept
```

提供 `Ascii` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Latin1`（方法）

```cpp
static Encoding Latin1() noexcept
```

提供 `Latin1` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Type`（方法）

```cpp
Kind Type() const noexcept
```

提供 `Type` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::Clone`（方法）

```cpp
Encoding Clone() const noexcept
```

克隆一个等价编码（对应 Encoding.Clone；值类型语义，返回自身副本）

- 返回：与当前对象配置相同的编码。
#### `Encoding::Equals`（方法）

```cpp
bool Equals(const Encoding& other) const noexcept
```

比较两个编码是否为同一类型且配置相同（对应 Encoding.Equals）

- 参数 `other`：另一个编码。
- 返回：完全相同时为 true。
#### `Encoding::operator`（方法）

```cpp
bool operator==(const Encoding& other) const noexcept
```

相等运算符（等价于 Equals）

- 参数 `other`：另一个编码。
- 返回：完全相同时为 true。
#### `Encoding::operator`（方法）

```cpp
bool operator!=(const Encoding& other) const noexcept
```

不等运算符

- 参数 `other`：另一个编码。
- 返回：不同时为 true。
#### `Encoding::GetHashCode`（方法）

```cpp
int GetHashCode() const noexcept
```

哈希值（对应 Encoding.GetHashCode；按代码页取值，同编码恒定）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::WebName`（方法）

```cpp
const char* WebName() const noexcept
```

提供 `WebName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::GetBytes`（方法）

```cpp
Collections::List<Byte> GetBytes(const String& text) const
```

字符串 -> 字节序列

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::GetBytes`（方法）

```cpp
Collections::List<Byte> GetBytes(const char* text) const
```

字符串 -> 字节序列（C 字符串，不构造 `String`）

- 参数 `text`：以 '\0' 结尾的文本。
- 返回：编码后的字节序列。
#### `Encoding::GetBytes`（方法）

```cpp
Collections::List<Byte> GetBytes(StringView text) const
```

字符串视图 -> 字节序列（零拷贝输入，适合子串视图）

- 参数 `text`：字符视图。
- 返回：编码后的字节序列。
#### `Encoding::GetBytes`（方法）

```cpp
Collections::List<Byte> GetBytes(const char* data, SizeType length) const
```

字符串 -> 字节序列（指针 + 长度，零拷贝输入）

- 参数 `data`：字符起始位置。
- 参数 `length`：字符数。
- 返回：编码后的字节序列。
#### `Encoding::GetString`（方法）

```cpp
String GetString(const Byte* data, SizeType length) const
```

字节序列 -> 字符串

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Encoding::GetString`（方法）

```cpp
String GetString(const Collections::List<Byte>& bytes) const
```

获取 `GetString` 对应的值；只读，不改变对象状态。

- 参数 `bytes`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetMaxCharCountForBytes`（方法）

```cpp
SizeType GetMaxCharCountForBytes(SizeType byteCount) const noexcept
```

解码 byteCount 个字节所需的最大 UTF-16 代码单元数（.NET 10 口径）

- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetMaxByteCount`（方法）

```cpp
SizeType GetMaxByteCount(SizeType characterCount) const noexcept
```

该编码下字符串占用的最大字节数（用于预分配）

- 参数 `characterCount`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetMaxCharCount`（方法）

```cpp
SizeType GetMaxCharCount(SizeType byteCount) const noexcept
```

解码 byteCount 个字节所需的最大 UTF-16 代码单元数（对应 GetMaxCharCount）

- 参数 `byteCount`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::NameEquals`（方法）

```cpp
static bool NameEquals(const char* left, const char* right) noexcept
```

ASCII 大小写不敏感比较（仅用于编码名）

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetEncoding`（方法）

```cpp
static Encoding GetEncoding(const char* name) noexcept
```

按 .NET 编码名取编码（对应 Encoding.GetEncoding(string)）

- 参数 `name`：编码名，如 utf-8 / utf-16 / us-ascii / iso-8859-1。
- 返回：匹配失败时返回 UTF-8（无 BOM）。
#### `Encoding::GetEncoding`（方法）

```cpp
static Encoding GetEncoding(int codePage) noexcept
```

按 .NET 代码页取编码（对应 Encoding.GetEncoding(int)）

- 参数 `codePage`：代码页，如 65001 / 1200 / 20127 / 28591。
- 返回：匹配失败时返回 UTF-8（无 BOM）。
#### `Encoding::TryGetEncoding`（方法）

```cpp
static bool TryGetEncoding(const char* name, Encoding& result) noexcept
```

严格版按名取编码（对应 Encoding.GetEncoding 的成功/失败判定）

- 参数 `name`：编码名。
- 参数 `result`：输出编码。
- 返回：是否识别该名称。
#### `Encoding::Info`（类型）

```cpp
struct Info {
```

编码信息（对应 System.Text.EncodingInfo）

#### `Encoding::Info::codePage`（字段）

```cpp
int codePage
```

代码页。

#### `Encoding::Info::name`（字段）

```cpp
const char* name
```

IANA 名称（WebName）。

#### `Encoding::Info::displayName`（字段）

```cpp
const char* displayName
```

人类可读名称（EncodingName）。

#### `Encoding::Info::GetEncoding`（方法）

```cpp
Encoding GetEncoding() const noexcept
```

取该信息对应的编码实例（对应 EncodingInfo.GetEncoding）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetEncodings`（方法）

```cpp
static Collections::List<Info> GetEncodings()
```

本库内置的全部编码信息（对应 Encoding.GetEncodings）

- 返回：按代码页排列的编码信息列表。
#### `Encoding::CodePage`（方法）

```cpp
int CodePage() const noexcept
```

代码页（对应 Encoding.CodePage）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::EncodingName`（方法）

```cpp
const char* EncodingName() const noexcept
```

编码的人类可读名称（对应 Encoding.EncodingName）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::IsSingleByte`（方法）

```cpp
bool IsSingleByte() const noexcept
```

是否单字节编码（对应 Encoding.IsSingleByte）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::EmitsPreamble`（方法）

```cpp
bool EmitsPreamble() const noexcept
```

是否输出 BOM（对应 EncoderShouldEmitUTF8Identifier / Unicode 的 preamble）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetPreambleLength`（方法）

```cpp
SizeType GetPreambleLength() const noexcept
```

BOM 字节数（UTF-8 = 3，UTF-16 = 2，UTF-32 = 4，无 BOM 为 0）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetPreamble`（方法）

```cpp
Collections::List<Byte> GetPreamble() const
```

返回该编码的 BOM / preamble（对应 Encoding.GetPreamble）

- 返回：无 BOM 时返回空序列。
#### `Encoding::ForEachCodePoint`（方法）

```cpp
static void ForEachCodePoint(const char* data, SizeType length, TAction&& action) noexcept
```

按 UTF-8 码点遍历（非法字节按单字节处理）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `action`：对每个元素执行的回调。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetByteCount`（方法）

```cpp
SizeType GetByteCount(const char* data, SizeType length) const noexcept
```

编码字符串所需的字节数（对应 Encoding.GetByteCount，不构造字节数组）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetByteCount`（方法）

```cpp
SizeType GetByteCount(StringView text) const noexcept
```

编码字符串视图所需的字节数

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetByteCount`（方法）

```cpp
SizeType GetByteCount(const String& text) const noexcept
```

编码字符串所需的字节数

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetCharCount`（方法）

```cpp
SizeType GetCharCount(const Byte* data, SizeType length) const noexcept
```

解码字节序列得到的 UTF-16 代码单元数（对应 Encoding.GetCharCount）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetCharCount`（方法）

```cpp
SizeType GetCharCount(Collections::Span<const Byte> bytes) const noexcept
```

解码 Span 得到的 UTF-16 代码单元数

- 参数 `bytes`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetString`（方法）

```cpp
String GetString(Collections::Span<const Byte> bytes) const
```

字节 Span -> 字符串

- 参数 `bytes`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::GetStringSkippingBom`（方法）

```cpp
String GetStringSkippingBom(const Byte* data, SizeType length) const
```

字节序列 -> 字符串，自动跳过前导 BOM（StreamReader 语义）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Encoding::DetectBomLength`（方法）

```cpp
static SizeType DetectBomLength(const Byte* data, SizeType length, Encoding& detected) noexcept
```

检测字节序列开头的 BOM，返回 BOM 长度（0 表示没有）

- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `detected`：输出：识别出的编码（未识别时不变）。
- 返回：BOM 字节数。
#### `Encoding::Convert`（方法）

```cpp
static Collections::List<Byte> Convert(const Encoding& source, const Encoding& destination, const Byte* data, SizeType length)
```

把字节从一种编码转换为另一种（对应 Encoding.Convert）

- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Text/EncodingDetection.h

#### `TextEncodingKind`（类型）

```cpp
enum class TextEncodingKind : UInt8 {
```

嗅探出的文本编码种类。

#### `Unknown`（枚举值）

```cpp
Unknown
```

无法判定（可能是 Latin-1 / GBK 等单/多字节编码）。

#### `Ascii`（枚举值）

```cpp
Ascii
```

纯 ASCII。

#### `Utf8`（枚举值）

```cpp
Utf8
```

无 BOM 的 UTF-8。

#### `Utf8Bom`（枚举值）

```cpp
Utf8Bom
```

带 UTF-8 BOM 的 UTF-8。

#### `Utf16LE`（枚举值）

```cpp
Utf16LE
```

UTF-16 小端。

#### `Utf16BE`（枚举值）

```cpp
Utf16BE
```

UTF-16 大端。

#### `Utf32LE`（枚举值）

```cpp
Utf32LE
```

UTF-32 小端。

#### `Utf32BE`（枚举值）

```cpp
Utf32BE
```

UTF-32 大端。

#### `EncodingDetection`（类型）

```cpp
struct EncodingDetection {
```

编码嗅探结果。

#### `EncodingDetection::Kind`（字段）

```cpp
TextEncodingKind Kind = TextEncodingKind::Unknown
```

判定出的编码。

#### `EncodingDetection::BomLength`（字段）

```cpp
SizeType BomLength
```

BOM 字节数（无 BOM 为 0）。

#### `EncodingDetection::Confident`（字段）

```cpp
bool Confident = false
```

是否高置信（BOM 命中或严格校验通过）。

#### `LineEndingKind`（类型）

```cpp
enum class LineEndingKind : UInt8 {
```

换行风格。

#### `None`（枚举值）

```cpp
None
```

没有换行符。

#### `Lf`（枚举值）

```cpp
Lf
```

只有 LF（Unix）。

#### `CrLf`（枚举值）

```cpp
CrLf
```

只有 CRLF（Windows）。

#### `Cr`（枚举值）

```cpp
Cr
```

只有 CR（老式 Mac）。

#### `Mixed`（枚举值）

```cpp
Mixed
```

混合风格。

#### `EncodingSniffer`（类型）

```cpp
class EncodingSniffer final {
```

编码嗅探静态门面。

#### `EncodingSniffer::Detect`（方法）

```cpp
static EncodingDetection Detect(const Byte* data, SizeType length) noexcept
```

嗅探编码。

- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 返回：嗅探结果。
#### `EncodingSniffer::Detect`（方法）

```cpp
static EncodingDetection Detect(Collections::Span<const Byte> data) noexcept
```

嗅探编码（Span 版本）。

- 参数 `data`：字节数据。
- 返回：嗅探结果。
#### `EncodingSniffer::BomLength`（方法）

```cpp
static SizeType BomLength(TextEncodingKind kind) noexcept
```

某种编码的 BOM 长度。

- 参数 `kind`：编码种类。
- 返回：字节数。
#### `EncodingSniffer::DecodeToUtf8`（方法）

```cpp
static bool DecodeToUtf8(const Byte* data, SizeType length, String& output)
```

识别编码并转成 UTF-8（自动去掉 BOM）。

- 参数 `data`：字节数据。
- 参数 `length`：字节数。
- 参数 `output`：输出 UTF-8 文本。
- 返回：识别成功且内容合法时 true。
#### `EncodingSniffer::DecodeToUtf8`（方法）

```cpp
static bool DecodeToUtf8(Collections::Span<const Byte> data, String& output)
```

识别编码并转成 UTF-8（Span 版本）。

- 参数 `data`：字节数据。
- 参数 `output`：输出 UTF-8 文本。
- 返回：成功时 true。
#### `LineEndings`（类型）

```cpp
class LineEndings final {
```

换行风格处理。

#### `LineEndings::Detect`（方法）

```cpp
static LineEndingKind Detect(const char* data, SizeType length) noexcept
```

判断换行风格。

- 参数 `data`：文本字节。
- 参数 `length`：长度。
- 返回：换行风格。
#### `LineEndings::Detect`（方法）

```cpp
static LineEndingKind Detect(const String& text) noexcept
```

判断换行风格（String 版本）。

- 参数 `text`：文本。
- 返回：换行风格。
#### `LineEndings::Normalize`（方法）

```cpp
static String Normalize(const String& text, LineEndingKind target)
```

把换行统一成目标风格（None 表示不变）。

- 参数 `text`：输入文本。
- 参数 `target`：目标风格。
- 返回：归一化后的文本。
#### `LineEndings::Split`（方法）

```cpp
static Collections::List<String> Split(const String& text)
```

按任意换行风格切行（末尾换行不产生空行）。

- 参数 `text`：文本。
- 返回：行列表。
## ASL/Text/EscapeBackslash.h

#### `EscapeBackslash`（类型）

```cpp
class EscapeBackslash final {
```

反斜杠双写转义工具。

#### `EscapeBackslash::EscapeBackslash`（方法）

```cpp
EscapeBackslash()
```

静态类，禁止实例化。

#### `EscapeBackslash::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

把文本中的反斜杠替换为双反斜杠。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/EscapeScanKernels.h

#### `EscapeScanKernels`（类型）

```cpp
class EscapeScanKernels final {
```

转义序列扫描与还原内核内核。

#### `EscapeScanKernels::EscapeScanKernels`（方法）

```cpp
EscapeScanKernels()
```

静态类，禁止实例化。

#### `EscapeScanKernels::CountEscapes`（方法）

```cpp
static SizeType CountEscapes(StringView text) noexcept
```

统计反斜杠转义序列数量。

- 参数 `text`：输入文本。
- 返回：转义序列数。
#### `EscapeScanKernels::UnescapeLite`（方法）

```cpp
static SizeType UnescapeLite(StringView text, String& output)
```

还原常见转义序列（\n、\t、\r、\\、\"）。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数，结尾孤立反斜杠返回 0。
#### `EscapeScanKernels::EscapeNonPrintable`（方法）

```cpp
static SizeType EscapeNonPrintable(StringView text, String& output)
```

把低于 0x20 的字符转义为 \xNN。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/GlobMatcher.h

#### `GlobMatcher`（类型）

```cpp
class GlobMatcher final {
```

编译一次、可重复匹配的 glob 模式。

- 说明：构造时完成展开与语法检查；`IsMatch` 不分配内存（两个固定长度的状态数组 除外），适合在文件遍历热路径上反复调用。非法模式（未闭合的 '[' 或 '{'、 末尾孤立转义符、过深嵌套）会使 `IsValid` 为 false，此时 `IsMatch` 恒为 false——不抛异常，便于在配置驱动的调用点直接判错。
#### `GlobMatcher::MaxBraceDepth`（字段）

```cpp
static constexpr Int32 MaxBraceDepth = 8
```

花括号嵌套的硬上限。

- 说明：不设上限时 "{a,{b,{c,...}}}" 这类输入会让展开数量指数增长； 超过 8 层直接判非法，实际路径模式几乎不会用到更深。
#### `GlobMatcher::GlobMatcher`（方法）

```cpp
explicit GlobMatcher(const String& pattern, bool pathMode = true, bool ignoreCase = false) noexcept : pathMode_(pathMode) , ignoreCase_(ignoreCase) , valid_(false)
```

编译模式。

- 参数 `pattern`：glob 表达式。
- 参数 `pathMode`：true 时 '*' 不能跨 '/'，'**' 可以；false 时两者等价。
- 参数 `ignoreCase`：是否忽略 ASCII 大小写。
#### `GlobMatcher::IsMatch`（方法）

```cpp
bool IsMatch(const String& text) const noexcept
```

匹配一段文本。

- 参数 `text`：待匹配的字节序列。
- 返回：模式合法且整段文本匹配时返回 true；要求整串匹配，不是子串搜索。
#### `GlobMatcher::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

模式是否合法且已编译。

- 返回：合法返回 true。
#### `GlobMatcher::AlternativeCount`（方法）

```cpp
SizeType AlternativeCount() const noexcept
```

花括号展开后的分支数量。

- 返回：至少一个；模式非法时为 0。
#### `GlobMatcher::Match`（方法）

```cpp
static bool Match(const String& pattern, const String& text, bool pathMode = true, bool ignoreCase = false) noexcept
```

一次性匹配（不复用模式时更方便）。

- 参数 `pattern`：glob 表达式。
- 参数 `text`：待匹配文本。
- 参数 `pathMode`：是否启用路径段语义。
- 参数 `ignoreCase`：是否忽略 ASCII 大小写。
- 返回：模式合法且整串匹配时返回 true。
## ASL/Text/GraphemeClusters.h

#### `GraphemeCluster`（类型）

```cpp
struct GraphemeCluster {
```

一个字素簇在字节串中的范围与显示宽度。

#### `GraphemeCluster::ByteStart`（字段）

```cpp
SizeType ByteStart
```

簇起点（字节下标，含）。

#### `GraphemeCluster::ByteEnd`（字段）

```cpp
SizeType ByteEnd
```

簇终点（字节下标，不含）。

#### `GraphemeCluster::Width`（字段）

```cpp
SizeType Width
```

该簇的终端显示列数。

#### `GraphemeClusters`（类型）

```cpp
class GraphemeClusters final {
```

字素簇切分与按簇排版。

#### `GraphemeClusters::Segment`（方法）

```cpp
static Collections::List<GraphemeCluster> Segment(const char* data, SizeType length)
```

把字节串切成字素簇（含范围与宽度）。

- 参数 `data`：字节串（UTF-8）。
- 参数 `length`：长度。
- 返回：簇列表；空串返回空列表。
#### `GraphemeClusters::Segment`（方法）

```cpp
static Collections::List<GraphemeCluster> Segment(const String& text)
```

把字符串切成字素簇。

- 参数 `text`：文本。
- 返回：簇列表。
#### `GraphemeClusters::Split`（方法）

```cpp
static Collections::List<String> Split(const String& text)
```

按字素簇切分文本（每个元素是一个完整簇）。

- 参数 `text`：文本。
- 返回：簇文本列表。
#### `GraphemeClusters::Count`（方法）

```cpp
static SizeType Count(const String& text)
```

字素簇个数。

- 参数 `text`：文本。
- 返回：簇个数。
#### `GraphemeClusters::Count`（方法）

```cpp
static SizeType Count(const char* data, SizeType length)
```

字素簇个数。

- 参数 `data`：字节串（UTF-8）。
- 参数 `length`：长度。
- 返回：簇个数。
#### `GraphemeClusters::WidthOf`（方法）

```cpp
static SizeType WidthOf(const char* data, SizeType length)
```

按字素簇计算显示列数（修正 ZWJ Emoji 高估）。

- 参数 `data`：字节串（UTF-8）。
- 参数 `length`：长度。
- 返回：列数。
#### `GraphemeClusters::WidthOf`（方法）

```cpp
static SizeType WidthOf(const String& text)
```

按字素簇计算显示列数。

- 参数 `text`：文本。
- 返回：列数。
#### `GraphemeClusters::Truncate`（方法）

```cpp
static String Truncate(const String& text, SizeType maxWidth)
```

按显示宽度截断，保证不切断字素簇。

- 参数 `text`：文本。
- 参数 `maxWidth`：最大列数。
- 返回：截断后的文本。
#### `GraphemeClusters::Reverse`（方法）

```cpp
static String Reverse(const String& text)
```

按字素簇反转文本（不拆散组合符号与 Emoji 序列）。

- 参数 `text`：文本。
- 返回：反转后的文本。
## ASL/Text/HexColor.h

#### `HexColor`（类型）

```cpp
class HexColor final {
```

十六进制 RGBA 颜色文本工具。

#### `HexColor::HexColor`（方法）

```cpp
HexColor()
```

静态类，禁止实例化。

#### `HexColor::Parse`（方法）

```cpp
static bool Parse(StringView text, UInt8 rgba[4]) noexcept
```

解析颜色文本为 RGBA 四字节。

- 参数 `text`：颜色文本，可带前导 #。
- 参数 `rgba`：输出 RGBA；失败时不修改。
- 返回：长度与十六进制字符合法返回 true。
#### `HexColor::Format`（方法）

```cpp
static SizeType Format(const UInt8 rgb[3], String& output, bool upper = false, bool withHash = true)
```

格式化 RGB 为 #RRGGBB 或 RRGGBB。

- 参数 `rgb`：三字节 RGB。
- 参数 `output`：输出字符串（先清空）。
- 参数 `upper`：是否大写十六进制。
- 参数 `withHash`：是否包含前导 #。
- 返回：输出字节数。
#### `HexColor::FormatRgba`（方法）

```cpp
static SizeType FormatRgba(const UInt8 rgba[4], String& output, bool upper = false, bool withHash = true, bool withAlpha = true)
```

格式化 RGBA 为 #RRGGBB 或 #RRGGBBAA。

- 参数 `rgba`：四字节 RGBA。
- 参数 `output`：输出字符串（先清空）。
- 参数 `upper`：是否大写十六进制。
- 参数 `withHash`：是否包含前导 #。
- 参数 `withAlpha`：是否写出 alpha 字节。
- 返回：输出字节数。
## ASL/Text/HexEncodeTable.h

#### `HexEncodeTable`（类型）

```cpp
class HexEncodeTable final {
```

十六进制编码（大小写查表）。

- 说明：用 512 字节表把半字节直接映射为字符，避免每次判断 "是否小于 10"； 编码循环一次写出两个字符，长度按 2*n 精确预留。
#### `HexEncodeTable::HexEncodeTable`（方法）

```cpp
HexEncodeTable()
```

静态类，禁止实例化。

#### `HexEncodeTable::Encode`（方法）

```cpp
static String Encode(const Byte* data, SizeType count, bool uppercase)
```

把字节数组编码为十六进制文本。

- 参数 `data`：字节数组。
- 参数 `count`：字节数。
- 参数 `uppercase`：是否使用大写字母。
- 返回：编码结果（每个字节两字符）。
#### `HexEncodeTable::EncodeInto`（方法）

```cpp
static SizeType EncodeInto(const Byte* data, SizeType count, char* output, SizeType capacity, bool uppercase) noexcept
```

把字节数组编码到调用方缓冲。

- 参数 `data`：字节数组。
- 参数 `count`：字节数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：缓冲容量（字符数）。
- 参数 `uppercase`：是否使用大写字母。
- 返回：实际写入的字符数；容量不足返回 0 且不写。
#### `HexEncodeTable::Digit`（方法）

```cpp
static char Digit(Byte nibble, bool uppercase) noexcept
```

取单个半字节的字符。

- 参数 `nibble`：0-15。
- 参数 `uppercase`：是否大写。
- 返回：十六进制字符。
## ASL/Text/HexKernels.h

#### `HexKernels`（类型）

```cpp
class HexKernels final {
```

十六进制编解码内核工具。

#### `HexKernels::HexKernels`（方法）

```cpp
HexKernels()
```

静态类，禁止实例化。

#### `HexKernels::EncodeLower`（方法）

```cpp
static SizeType EncodeLower(const UInt8* data, SizeType length, String& output)
```

按小写十六进制编码字节缓冲区。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `HexKernels::EncodeUpper`（方法）

```cpp
static SizeType EncodeUpper(const UInt8* data, SizeType length, String& output)
```

按大写十六进制编码字节缓冲区。

- 参数 `data`：字节数组。
- 参数 `length`：字节数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `HexKernels::Decode`（方法）

```cpp
static bool Decode(StringView text, UInt8* output, SizeType capacity, SizeType& written) noexcept
```

解码十六进制文本到字节缓冲区。

- 参数 `text`：十六进制文本。
- 参数 `output`：输出缓冲区。
- 参数 `capacity`：缓冲区容量。
- 参数 `written`：输出写入字节数（失败清零）。
- 返回：合法且容量足够返回 true。
#### `HexKernels::IsHex`（方法）

```cpp
static bool IsHex(StringView text) noexcept
```

判断文本是否为偶数长度且全部为十六进制字符。

- 参数 `text`：十六进制文本。
- 返回：合法返回 true。
#### `HexKernels::Nibble`（方法）

```cpp
static int Nibble(char ch) noexcept
```

把十六进制字符转换为数值。

- 参数 `ch`：字符。
- 返回：0-15；非法返回 -1。
#### `HexKernels::WelfordUpdate`（方法）

```cpp
static void WelfordUpdate(double& mean, double& m2, SizeType& count, double sample) noexcept
```

Welford 单遍在线方差状态更新（数值稳定）。

- 参数 `mean`：当前均值（原地更新）。
- 参数 `m2`：平方差累加（原地更新）。
- 参数 `count`：样本数（原地更新）。
- 参数 `sample`：新样本。
- 返回：无返回值。
#### `HexKernels::WelfordVariance`（方法）

```cpp
static double WelfordVariance(double m2, SizeType count) noexcept
```

由 Welford 状态得到样本方差。

- 参数 `m2`：平方差累加。
- 参数 `count`：样本数。
- 返回：样本方差；样本不足两个返回 0。
#### `HexKernels::ApproxQuantile`（方法）

```cpp
static double ApproxQuantile(const double* data, SizeType length, double quantile) noexcept
```

最近秩分位数近似（要求输入已排序，不做插值）。

- 参数 `data`：已排序数组。
- 参数 `length`：元素个数。
- 参数 `quantile`：分位比例，0 到 1。
- 返回：近似分位数；空数组返回 0。
#### `HexKernels::StreamingEma`（方法）

```cpp
static double StreamingEma(double& ema, double sample, double alpha) noexcept
```

单遍指数移动平均更新（alpha 在 0 到 1 之间）。

- 参数 `ema`：当前 EMA（原地更新）。
- 参数 `sample`：新样本。
- 参数 `alpha`：平滑系数。
- 返回：更新后的 EMA。
#### `HexKernels::MinMaxScan`（方法）

```cpp
static void MinMaxScan(const double* data, SizeType length, double& low, double& high) noexcept
```

单遍扫描同时给出最小值和最大值。

- 参数 `data`：输入数组。
- 参数 `length`：元素个数。
- 参数 `low`：输出最小值。
- 参数 `high`：输出最大值。
- 返回：无返回值；空数组输出 0。
## ASL/Text/HtmlEntities.h

#### `HtmlEntityOptions`（类型）

```cpp
struct HtmlEntityOptions final {
```

HTML 实体解码策略。

#### `HtmlEntityOptions::StrictUnknown`（字段）

```cpp
bool StrictUnknown = false
```

未知命名实体是否报错；为 false 时原样保留 '&unknown;' 的字节。

#### `HtmlEntityOptions::StrictInvalidCodePoint`（字段）

```cpp
bool StrictInvalidCodePoint = true
```

数值实体指向非法码点（代理区、超过 U+10FFFF、NUL）时是否报错。

#### `HtmlEntityDecoder`（类型）

```cpp
class HtmlEntityDecoder final {
```

把 HTML 实体还原为 UTF-8 文本。

- 说明：无状态，所有接口都是静态的。解码只看字符语义，不解析标签结构：即使输入是 一段普通文本，里面的 '&' 也会被还原，这正是 HTML 实体解码的契约。
#### `HtmlEntityDecoder::Decode`（方法）

```cpp
static bool Decode(const String& text, const HtmlEntityOptions& options, String& output, String& error)
```

解码 HTML 实体。

- 参数 `text`：输入文本。
- 参数 `options`：解码策略。
- 参数 `output`：输出容器；失败时清空。
- 参数 `error`：失败原因与字符偏移；成功时清空。
- 返回：成功返回 true。
- 说明：错误串里带上字符偏移，是因为 HTML 片段往往很长，只有"第几个字节出错" 才能把问题定位回模板源。宽容模式下未知实体与截断的 '&' 都原样保留， 保证解码后再看文本不会出现信息丢失。
#### `HtmlEntityDecoder::Decode`（方法）

```cpp
static bool Decode(const String& text, String& output, String& error)
```

用默认策略解码 HTML 实体。

- 参数 `text`：输入文本。
- 参数 `output`：输出容器。
- 参数 `error`：失败原因。
- 返回：成功返回 true。
#### `HtmlEntityDecoder::DecodeLenient`（方法）

```cpp
static String DecodeLenient(const String& text)
```

宽容解码，永不失败。

- 参数 `text`：输入文本。
- 返回：实体还原后的文本；非法实体按策略保留或替换为 U+FFFD。
## ASL/Text/IndentBlock.h

#### `IndentBlock`（类型）

```cpp
class IndentBlock final {
```

多行文本块缩进工具。

#### `IndentBlock::IndentBlock`（方法）

```cpp
IndentBlock()
```

静态类，禁止实例化。

#### `IndentBlock::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output, StringView indent = StringView(" "))
```

为文本中每个非空行添加固定缩进前缀。

- 参数 `text`：输入多行文本。
- 参数 `output`：输出字符串（先清空）。
- 参数 `indent`：缩进前缀，默认四个空格。
- 返回：输出字节数。
## ASL/Text/IndentProfileScan.h

#### `IndentProfileScan`（类型）

```cpp
class IndentProfileScan final {
```

逐行缩进宽度的统计。

- 说明：每行只统计行首连续空格的个数（制表符按 tabWidth 折算），空行与 只有空白的行不计入。得到各行缩进后，用"是否出现 1 格的奇数缩进" 就能粗略判断文件用的是空格还是制表符缩进。
#### `IndentProfileScan::IndentProfileScan`（方法）

```cpp
IndentProfileScan()
```

静态类，禁止实例化。

#### `IndentProfileScan::MinIndent`（方法）

```cpp
static SizeType MinIndent(const char* text, SizeType length, SizeType tabWidth = 4) noexcept
```

求最小非零缩进宽度。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `tabWidth`：制表宽度，至少为 1。
- 返回：最小缩进；没有缩进的行返回 0。
#### `IndentProfileScan::IndentedLineCount`（方法）

```cpp
static SizeType IndentedLineCount(const char* text, SizeType length) noexcept
```

统计带缩进的行数。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：行首为空白的非空行个数。
#### `IndentProfileScan::UsesTabs`（方法）

```cpp
static bool UsesTabs(const char* text, SizeType length) noexcept
```

判断缩进是否由制表符主导。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：制表符缩进行数不少于空格缩进行数返回 true。
## ASL/Text/KebabCase.h

#### `KebabCase`（类型）

```cpp
class KebabCase final {
```

kebab-case 命名转换工具。

#### `KebabCase::KebabCase`（方法）

```cpp
KebabCase()
```

静态类，禁止实例化。

#### `KebabCase::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

将驼峰、下划线或空格命名的文本转换为小写连字符命名。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/LexicalCast.h

#### `BadLexicalCast`（类型）

```cpp
class BadLexicalCast : public Runtime::Exception {
```

对应 boost::bad_lexical_cast：文本无法解析为目标类型时抛出。

#### `BadLexicalCast::BadLexicalCast`（方法）

```cpp
BadLexicalCast() noexcept : Runtime::Exception(String("bad lexical cast"))
```

构造异常。

#### `TextBuffer`（类型）

```cpp
class TextBuffer {
```

把输入文本变成以 '\0' 结尾的缓冲区（短文本零堆分配）。

#### `TextBuffer::TextBuffer`（方法）

```cpp
explicit TextBuffer(StringView text) : data(nullptr)
```

从视图构造缓冲区。

- 参数 `text`：输入视图。
#### `TextBuffer::Data`（方法）

```cpp
const char* Data() const noexcept
```

取以 '\0' 结尾的文本。

- 返回：文本指针。
#### `TextBuffer::Length`（方法）

```cpp
SizeType Length() const noexcept
```

文本长度。

- 返回：字符数。
#### `EqualsIgnoreCase`（方法）

```cpp
inline bool EqualsIgnoreCase(const char* left, const char* right) noexcept
```

大小写不敏感比较两个 ASCII 字符串。

- 参数 `left`：左串。
- 参数 `right`：右串。
- 返回：相等时返回 true。
#### `ToText`（方法）

```cpp
String ToText(const T& value)
```

把任意支持的值转成文本（数值用满往返精度）。

- 参数 `value`：源值。
- 类型参数 `T`：源值类型。
- 返回：文本表示。
#### `TryParseValue`（方法）

```cpp
bool TryParseValue(StringView text, T& result)
```

把文本解析成目标值；要求整串消费完毕且不溢出目标类型。

- 参数 `text`：输入文本。
- 参数 `result`：输出：解析结果。
- 类型参数 `T`：目标类型。
- 返回：成功时返回 true。
#### `ParseChecked`（方法）

```cpp
Target ParseChecked(StringView text)
```

带异常包装的解析入口。

- 参数 `text`：输入文本。
- 类型参数 `Target`：目标类型。
- 返回：解析结果。
#### `TryCastChecked`（方法）

```cpp
bool TryCastChecked(StringView text, Target& result)
```

不抛异常且「失败不改 result」的解析入口。

- 参数 `text`：输入文本。
- 参数 `result`：输出：解析结果。
- 类型参数 `Target`：目标类型。
- 返回：成功时返回 true。
#### `LexicalCast`（方法）

```cpp
Target LexicalCast(const Source& source)
```

把任意受支持的值经文本转换成 Target；失败抛 BadLexicalCast。

- 参数 `source`：源值。
- 类型参数 `Target`：目标类型。
- 类型参数 `Source`：源值类型。
- 返回：转换结果。
#### `LexicalCast`（方法）

```cpp
Target LexicalCast(const char* text)
```

从 C 字符串转换（避免把字符串字面量当成数组模板参数）。

- 参数 `text`：输入文本。
- 类型参数 `Target`：目标类型。
- 返回：转换结果。
#### `LexicalCast`（方法）

```cpp
Target LexicalCast(StringView text)
```

从字符串视图转换（零拷贝入口）。

- 参数 `text`：输入视图。
- 类型参数 `Target`：目标类型。
- 返回：转换结果。
#### `TryLexicalCast`（方法）

```cpp
bool TryLexicalCast(const Source& source, Target& result)
```

不抛异常版的 LexicalCast；失败时 result 保持不变并返回 false。

- 参数 `source`：源值。
- 参数 `result`：输出：转换结果。
- 类型参数 `Target`：目标类型。
- 类型参数 `Source`：源值类型。
- 返回：成功时返回 true。
#### `TryLexicalCast`（方法）

```cpp
bool TryLexicalCast(const char* text, Target& result)
```

不抛异常版：从 C 字符串转换。

- 参数 `text`：输入文本。
- 参数 `result`：输出：转换结果。
- 类型参数 `Target`：目标类型。
- 返回：成功时返回 true。
#### `TryLexicalCast`（方法）

```cpp
bool TryLexicalCast(StringView text, Target& result)
```

不抛异常版：从字符串视图转换。

- 参数 `text`：输入视图。
- 参数 `result`：输出：转换结果。
- 类型参数 `Target`：目标类型。
- 返回：成功时返回 true。
## ASL/Text/LineColumnMap.h

#### `LineColumnMap`（类型）

```cpp
class LineColumnMap final {
```

字节偏移到行列定位工具。

#### `LineColumnMap::LineColumnMap`（方法）

```cpp
LineColumnMap()
```

静态类，禁止实例化。

#### `LineColumnMap::Locate`（方法）

```cpp
static bool Locate(StringView text, SizeType offset, SizeType& line, SizeType& column)
```

把文本中的字节偏移转换为 1 起算的行号与列号。

- 参数 `text`：输入文本。
- 参数 `offset`：字节偏移，允许等于文本长度。
- 参数 `line`：输出行号（从 1 开始）。
- 参数 `column`：输出列号（从 1 开始）。
- 返回：偏移在有效范围内返回 true。
## ASL/Text/LineDiffStat.h

#### `LineDiffStat`（类型）

```cpp
class LineDiffStat final {
```

行级差异统计工具。

#### `LineDiffStat::LineDiffStat`（方法）

```cpp
LineDiffStat()
```

静态类，禁止实例化。

#### `LineDiffStat::Stats`（类型）

```cpp
struct Stats {
```

行级差异统计结果。

#### `LineDiffStat::Stats::Added`（字段）

```cpp
SizeType Added
```

新增行数。

#### `LineDiffStat::Stats::Removed`（字段）

```cpp
SizeType Removed
```

删除行数。

#### `LineDiffStat::Stats::Unchanged`（字段）

```cpp
SizeType Unchanged
```

未变行数。

#### `LineDiffStat::CountLines`（方法）

```cpp
static SizeType CountLines(StringView text) noexcept
```

统计文本行数（末尾换行不产生额外空行）。

- 参数 `text`：输入文本。
- 返回：行数。
#### `LineDiffStat::IsIdentical`（方法）

```cpp
static bool IsIdentical(StringView left, StringView right) noexcept
```

判断两段文本是否逐字节相同。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：相同返回 true。
#### `LineDiffStat::CommonLines`（方法）

```cpp
static SizeType CommonLines(StringView left, StringView right)
```

计算两段文本的最长公共行子序列长度。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：公共行数。
#### `LineDiffStat::Compute`（方法）

```cpp
static bool Compute(StringView left, StringView right, Stats& stats)
```

计算完整的行级差异统计。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 参数 `stats`：输出统计。
- 返回：计算成功返回 true。
## ASL/Text/LineIndex.h

#### `LineIndex`（类型）

```cpp
class LineIndex final {
```

行号索引。

#### `LineIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引。

#### `LineIndex::Build`（方法）

```cpp
void Build(StringView text)
```

扫描文本并建立行首索引。

- 参数 `text`：文本。
#### `LineIndex::LineCount`（方法）

```cpp
SizeType LineCount() const noexcept
```

行数。

- 返回：行数（空文本为 0）。
#### `LineIndex::Starts`（方法）

```cpp
const Collections::List<SizeType>& Starts() const noexcept
```

行首偏移表。

- 返回：行首偏移列表。
#### `LineIndex::LineStart`（方法）

```cpp
SizeType LineStart(SizeType line) const noexcept
```

第 N 行的起始字节偏移。

- 参数 `line`：行号（0 起）。
- 返回：偏移；越界返回 InvalidIndex。
#### `LineIndex::LineEnd`（方法）

```cpp
SizeType LineEnd(SizeType line, StringView text) const noexcept
```

第 N 行的结束偏移（不含换行符）。

- 参数 `line`：行号（0 起）。
- 参数 `text`：构建索引时的文本。
- 返回：结束偏移；越界返回 InvalidIndex。
#### `LineIndex::Line`（方法）

```cpp
StringView Line(SizeType line, StringView text) const noexcept
```

第 N 行的视图（不含换行符）。

- 参数 `line`：行号（0 起）。
- 参数 `text`：构建索引时的文本。
- 返回：行视图；越界返回空视图。
#### `LineIndex::FindLine`（方法）

```cpp
SizeType FindLine(SizeType offset) const noexcept
```

字节偏移落在第几行（二分查找）。

- 参数 `offset`：字节偏移。
- 返回：行号；空索引返回 InvalidIndex。
#### `LineIndex::Column`（方法）

```cpp
SizeType Column(SizeType offset) const noexcept
```

字节偏移在该行内的列号。

- 参数 `offset`：字节偏移。
- 返回：列号；越界返回 InvalidIndex。
## ASL/Text/LineReverse.h

#### `LineReverse`（类型）

```cpp
class LineReverse final {
```

行顺序反转工具。

#### `LineReverse::LineReverse`（方法）

```cpp
LineReverse()
```

静态类，禁止实例化。

#### `LineReverse::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

反转文本中各行的顺序，保留末尾换行状态，行数不设上限。

- 参数 `text`：输入多行文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/LineScanKernels.h

#### `LineScanKernels`（类型）

```cpp
class LineScanKernels final {
```

多行文本扫描内核工具。

#### `LineScanKernels::LineScanKernels`（方法）

```cpp
LineScanKernels()
```

静态类，禁止实例化。

#### `LineScanKernels::CountLines`（方法）

```cpp
static SizeType CountLines(StringView text) noexcept
```

统计行数（空文本为 0；末尾换行不产生额外行）。

- 参数 `text`：输入文本。
- 返回：行数。
#### `LineScanKernels::FirstLine`（方法）

```cpp
static StringView FirstLine(StringView text) noexcept
```

返回首行内容（不含换行符）。

- 参数 `text`：输入文本。
- 返回：首行视图。
#### `LineScanKernels::LastLine`（方法）

```cpp
static StringView LastLine(StringView text) noexcept
```

返回末行内容（若以换行结尾则为空）。

- 参数 `text`：输入文本。
- 返回：末行视图。
#### `LineScanKernels::CollectStarts`（方法）

```cpp
static SizeType CollectStarts(StringView text, SizeType* offsets, SizeType capacity) noexcept
```

收集每行起始偏移（不超过缓冲区容量）。

- 参数 `text`：输入文本。
- 参数 `offsets`：输出数组。
- 参数 `capacity`：数组容量。
- 返回：实际写入的起始偏移个数。
#### `LineScanKernels::ColumnOf`（方法）

```cpp
static SizeType ColumnOf(StringView text, SizeType offset) noexcept
```

计算偏移所在行的列号（0 起算，按字节）。

- 参数 `text`：输入文本。
- 参数 `offset`：字节偏移。
- 返回：列号；偏移越界返回 0。
#### `LineScanKernels::Crc32Bitwise`（方法）

```cpp
static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-32 校验值。
#### `LineScanKernels::Crc16Bitwise`（方法）

```cpp
static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-16/IBM（反射多项式 0xA001）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-16 校验值。
#### `LineScanKernels::Adler32Lite`（方法）

```cpp
static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
```

Adler-32 滚动校验（模 65521）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Adler-32 校验值。
#### `LineScanKernels::Fletcher16Lite`（方法）

```cpp
static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
```

Fletcher-16 校验（模 255）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Fletcher-16 校验值。
#### `LineScanKernels::Xor8Lite`（方法）

```cpp
static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
```

8 位异或折叠校验（极简完整性检测）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：异或校验字节。
## ASL/Text/LineSliceKernels.h

#### `LineSliceKernels`（类型）

```cpp
class LineSliceKernels final {
```

行边界扫描与切片内核内核。

#### `LineSliceKernels::LineSliceKernels`（方法）

```cpp
LineSliceKernels()
```

静态类，禁止实例化。

#### `LineSliceKernels::CountLines`（方法）

```cpp
static SizeType CountLines(StringView text) noexcept
```

统计文本行数，末尾换行不额外计行。

- 参数 `text`：输入文本。
- 返回：行数，空文本返回 0。
#### `LineSliceKernels::LineBounds`（方法）

```cpp
static bool LineBounds(StringView text, SizeType index, SizeType& start, SizeType& length) noexcept
```

查询指定行的起始偏移与长度（不含换行符）。

- 参数 `text`：输入文本。
- 参数 `index`：零基行号。
- 参数 `start`：输出起始偏移。
- 参数 `length`：输出行长度。
- 返回：行号有效返回 true。
#### `LineSliceKernels::LineAt`（方法）

```cpp
static bool LineAt(StringView text, SizeType index, String& output)
```

提取指定行内容到输出字符串。

- 参数 `text`：输入文本。
- 参数 `index`：零基行号。
- 参数 `output`：输出字符串（先清空）。
- 返回：行号有效返回 true。
#### `LineSliceKernels::MaxLineLength`（方法）

```cpp
static SizeType MaxLineLength(StringView text) noexcept
```

求最长行长度（不含换行符）。

- 参数 `text`：输入文本。
- 返回：最长行字节数。
## ASL/Text/LineStartsScan.h

#### `LineStartsScan`（类型）

```cpp
class LineStartsScan final {
```

行首偏移表与偏移→行号定位。

- 说明：行首数组以 0 开始、以换行后的位置递增；CRLF 只记一次， 因此行号 = 行的上界（二分），偏移到行号的查询是 O(log 行数)。
#### `LineStartsScan::LineStartsScan`（方法）

```cpp
LineStartsScan()
```

静态类，禁止实例化。

#### `LineStartsScan::Build`（方法）

```cpp
static SizeType Build(const char* text, SizeType length, SizeType* starts, SizeType capacity) noexcept
```

构建行首偏移表。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `starts`：输出数组。
- 参数 `capacity`：数组容量。
- 返回：写入的行数（至少 1 行；容量为 0 返回 0）。
#### `LineStartsScan::LineOf`（方法）

```cpp
static SizeType LineOf(const SizeType* starts, SizeType lines, SizeType offset) noexcept
```

把偏移换算为 0 基行号。

- 参数 `starts`：行首表。
- 参数 `lines`：行数。
- 参数 `offset`：字节偏移。
- 返回：行号；空表返回 0。
#### `LineStartsScan::LineRange`（方法）

```cpp
static bool LineRange(const SizeType* starts, SizeType lines, SizeType totalLength, SizeType line, SizeType& begin, SizeType& end) noexcept
```

取指定行的字节范围。

- 参数 `starts`：行首表。
- 参数 `lines`：行数。
- 参数 `totalLength`：文本总长度。
- 参数 `line`：行号。
- 参数 `begin`：输出行起点。
- 参数 `end`：输出行终点（不含换行符）。
- 返回：行存在返回 true。
## ASL/Text/LineTokenSplit.h

#### `LineTokenSplit`（类型）

```cpp
class LineTokenSplit final {
```

按换行符切分与归一化词元。

#### `LineTokenSplit::LineTokenSplit`（方法）

```cpp
LineTokenSplit()
```

静态类，禁止实例化。

#### `LineTokenSplit::Split`（方法）

```cpp
static Collections::List<StringView> Split(StringView text) noexcept
```

按分隔符切分并返回非空词元视图列表（零拷贝）。

- 参数 `text`：输入文本。
- 返回：词元视图列表。
#### `LineTokenSplit::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计按分隔符切分后的非空词元个数。

- 参数 `text`：输入文本。
- 返回：词元个数。
#### `LineTokenSplit::First`（方法）

```cpp
static StringView First(StringView text) noexcept
```

取首个非空词元；没有时返回空视图。

- 参数 `text`：输入文本。
- 返回：首个词元视图。
#### `LineTokenSplit::Longest`（方法）

```cpp
static StringView Longest(StringView text) noexcept
```

取最长的非空词元；长度相同时取最早出现者。

- 参数 `text`：输入文本。
- 返回：最长词元视图。
#### `LineTokenSplit::Normalize`（方法）

```cpp
static String Normalize(StringView text, char joiner) noexcept
```

把词元用指定连接符重新拼接。

- 参数 `text`：输入文本。
- 参数 `joiner`：连接字符。
- 返回：拼接后的新字符串。
## ASL/Text/LineWrapGreedy.h

#### `LineWrapGreedy`（类型）

```cpp
class LineWrapGreedy final {
```

贪心按词换行排版工具内核。

#### `LineWrapGreedy::LineWrapGreedy`（方法）

```cpp
LineWrapGreedy()
```

静态类，禁止实例化。

#### `LineWrapGreedy::IsSpace`（方法）

```cpp
static bool IsSpace(char ch) noexcept
```

判断空白字符。

- 参数 `ch`：输入字符。
- 返回：为空白返回 true。
#### `LineWrapGreedy::Wrap`（方法）

```cpp
static SizeType Wrap(StringView text, SizeType maxWidth, String& output)
```

按最大宽度贪心换行，超长单词整词独占一行。

- 参数 `text`：输入文本。
- 参数 `maxWidth`：最大行宽（至少 1）。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数，maxWidth 为 0 返回 0。
#### `LineWrapGreedy::CountLines`（方法）

```cpp
static SizeType CountLines(StringView text) noexcept
```

统计输出文本行数。

- 参数 `text`：输入文本。
- 返回：行数。
## ASL/Text/MarkdownRenderer.h

#### `MarkdownRenderer`（类型）

```cpp
class MarkdownRenderer final {
```

Markdown（CommonMark 子集）→ HTML 渲染器。

- 说明：纯静态工具类，无可变状态，线程安全（所有中间状态都在调用栈上）。 输入按 UTF-8 字节处理：本渲染器只识别 ASCII 标记字符，多字节字符 原样透传并参与 HTML 转义，因此中文、Emoji 不会被破坏。
#### `MarkdownRenderer::Options`（类型）

```cpp
struct Options final {
```

渲染行为开关。

#### `MarkdownRenderer::Options::AllowRawHtml`（字段）

```cpp
bool AllowRawHtml = false
```

是否允许块级 HTML 原样透传。默认 false。

- 说明：这是本模块最重要的安全开关。Markdown 渲染结果通常直接插入 网页，若允许原始 HTML，输入方就能写入 <script>、 <img onerror=...>、<iframe> 等主动内容，等价于 把 XSS 能力交给任何能提交 Markdown 的人。因此默认关闭： 关闭时 < 与 > 一律转义为文本。只有输入完全可信（例如 本地文档、已过白名单清洗的内容）时才建议打开。
#### `MarkdownRenderer::Options::BreaksAsHardBreak`（字段）

```cpp
bool BreaksAsHardBreak = false
```

单个换行是否渲染为硬换行（<br />）。默认 false。

- 说明：CommonMark 默认把段落内换行视为"软换行"（输出换行符，由 CSS 决定是否折行）。聊天、评论等场景通常希望"回车即换行"，此时 打开本开关即可，无需用户每行补两个空格。
#### `MarkdownRenderer::Options::XhtmlSelfClosing`（字段）

```cpp
bool XhtmlSelfClosing = true
```

空元素是否使用 XHTML 自闭合形式（<hr /> / <br /> / <img ... />）。默认 true。

- 说明：需要嵌入 XHTML 文档或做 XML 解析时保持 true；纯 HTML5 且 介意多余斜杠时设为 false，输出 <hr> / <br> / <img ...>。
#### `MarkdownRenderer::Options::FootnotesEnabled`（字段）

```cpp
bool FootnotesEnabled = true
```

是否启用脚注语法（第 133 轮）。默认 true。

- 说明：启用时：定义行 `[^label]: 内容` 从正文块流中摘除， 行内引用 `[^label]` 渲染为上标编号回链，文档尾部追加 <hr /> + <section class="footnotes"> 编号列表。 关闭时脚注机件不参与解析：定义行由 CommonMark **链接定义** 规则接管（label 为 "^1" 这类原文），引用按 shortcut 引用 链接渲染——与主流 CommonMark 渲染器的行为一致，不是字面 文本。需要"彻底没有脚注语义"的下游用本开关。
#### `MarkdownRenderer::MarkdownRenderer`（方法）

```cpp
MarkdownRenderer()
```

禁用实例化：全部能力都是静态函数。

#### `MarkdownRenderer::ToHtml`（方法）

```cpp
static String ToHtml(StringView markdown, const Options& options)
```

把 Markdown 文本渲染为 HTML。

- 参数 `markdown`：输入文本（UTF-8）。
- 参数 `options`：渲染开关；默认禁止原始 HTML。
- 返回：HTML 片段；空输入返回空串，不包裹额外容器。
- 说明：支持的块级语法：ATX / Setext 标题、段落、水平线、引用（可嵌套）、 围栏与缩进代码块、无序 / 有序列表（可嵌套、可混排）、块级 HTML （仅 AllowRawHtml）、脚注定义（[^label]:，第 133 轮）、定义列表 （term + ": 定义"，第 134 轮）。行内语法：强调、加粗、行内代码、 链接、图片、自动链接、反斜杠转义、硬换行、脚注引用（[^label]， 第 133 轮）。
#### `MarkdownRenderer::EscapeHtml`（方法）

```cpp
static String EscapeHtml(StringView text)
```

仅做 HTML 文本转义：& < > " '。

- 参数 `text`：原始文本。
- 返回：可直接放入 HTML 文本节点或双引号属性值的字符串。
- 说明：供上层复用（例如自行渲染代码块、拼装属性）。五个字符全部转义是 为了让结果同时适用于文本节点与属性值：文本节点里多转义引号无害， 属性值里少转义引号则会闭合属性、引入注入。
#### `MarkdownEngine`（类型）

```cpp
struct MarkdownEngine final {
```

Markdown 渲染引擎：块级扫描 + 行内分隔符栈的全部实现。

- 说明：放在 `Implementation` 下仅为避免污染公共 API；所有成员都是 静态 / 栈上对象，不持有跨调用状态，因此可重入。
#### `MarkdownEngine::Chunk`（类型）

```cpp
struct Chunk {
```

行内输出片段：前缀标签 + 字面内容 + 后缀标签。

- 说明：强调配对时不给每个分隔符单独建标签，而是把 <em> 追加到 开启片段的 Suffix、把 </em> 前插到闭合片段的 Prefix， 这样无需在 vector 中间插入元素，索引也不会失效。
#### `MarkdownEngine::Chunk::Html`（字段）

```cpp
std::string Html
```

片段自身的字面内容（普通文本已转义，分隔符保持原样）。

#### `MarkdownEngine::Chunk::Prefix`（字段）

```cpp
std::string Prefix
```

该片段之前要输出的闭合标签。

#### `MarkdownEngine::Chunk::Suffix`（字段）

```cpp
std::string Suffix
```

该片段之后要输出的开启标签。

#### `MarkdownEngine::Delimiter`（类型）

```cpp
struct Delimiter {
```

* / _ 分隔符运行（run）的配对信息。

#### `MarkdownEngine::Delimiter::Marker`（字段）

```cpp
char Marker
```

标记字符：'*' 或 '_'。

#### `MarkdownEngine::Delimiter::ChunkIndex`（字段）

```cpp
std::size_t ChunkIndex
```

对应片段在 Chunks 中的下标。

#### `MarkdownEngine::Delimiter::Count`（字段）

```cpp
int Count
```

尚未配对的字符数。

#### `MarkdownEngine::Delimiter::CanOpen`（字段）

```cpp
bool CanOpen
```

按左右侧翼规则是否可开启强调。

#### `MarkdownEngine::Delimiter::CanClose`（字段）

```cpp
bool CanClose
```

按左右侧翼规则是否可闭合强调。

#### `MarkdownEngine::ListMarker`（类型）

```cpp
struct ListMarker {
```

列表标记解析结果。

#### `MarkdownEngine::ListMarker::Indent`（字段）

```cpp
std::size_t Indent
```

标记前的空格数（0..3 才是本层的列表）。

#### `MarkdownEngine::ListMarker::Ordered`（字段）

```cpp
bool Ordered
```

是否有序列表。

#### `MarkdownEngine::ListMarker::Start`（字段）

```cpp
int Start
```

有序列表起始编号。

#### `MarkdownEngine::ListMarker::Bullet`（字段）

```cpp
char Bullet
```

无序列表的标记字符（'-' / '+' / '*'）。

#### `MarkdownEngine::ListMarker::Delimiter`（字段）

```cpp
char Delimiter
```

有序列表的分隔符（'.' / ')'）。

#### `MarkdownEngine::ListMarker::ContentOffset`（字段）

```cpp
std::size_t ContentOffset
```

首行内容起始偏移（字符下标）。

#### `MarkdownEngine::FenceInfo`（类型）

```cpp
struct FenceInfo {
```

围栏代码块起始信息。

#### `MarkdownEngine::FenceInfo::Marker`（字段）

```cpp
char Marker
```

围栏字符：'`' 或 '~'。

#### `MarkdownEngine::FenceInfo::Length`（字段）

```cpp
std::size_t Length
```

围栏长度（至少 3）。

#### `MarkdownEngine::FenceInfo::Indent`（字段）

```cpp
std::size_t Indent
```

起始围栏的缩进空格数。

#### `MarkdownEngine::FenceInfo::Info`（字段）

```cpp
std::string Info
```

info string（已去首尾空白）。

#### `MarkdownEngine::AppendEscaped`（方法）

```cpp
static void AppendEscaped(std::string& output, char value)
```

转义单个字符并追加到输出。

- 参数 `output`：目标缓冲。
- 参数 `value`：字符。
- 说明：五个字符：& 必须最先处理（否则会二次转义）；< > 阻断 标签；双引号阻断属性闭合；单引号兼顾使用单引号包裹属性的下游。
#### `MarkdownEngine::EscapeText`（方法）

```cpp
static std::string EscapeText(const char* data, std::size_t length)
```

转义一段字节。

- 参数 `data`：起始位置。
- 参数 `length`：字节数。
- 返回：转义后的字符串。
#### `MarkdownEngine::EscapeText`（方法）

```cpp
static std::string EscapeText(const std::string& text)
```

转义 std::string。

- 参数 `text`：源文本。
- 返回：转义后的字符串。
#### `MarkdownEngine::IsInlineWhitespace`（方法）

```cpp
static bool IsInlineWhitespace(char value)
```

是否为行内空白（CommonMark 的 Unicode 空白按 ASCII 近似）。

- 参数 `value`：字符。
- 返回：空格 / 制表 / 换行 / 回车 / 换页 / 垂直制表时为 true。
#### `MarkdownEngine::IsAsciiPunctuation`（方法）

```cpp
static bool IsAsciiPunctuation(char value)
```

是否为 CommonMark 定义的 ASCII 标点。

- 参数 `value`：字符。
- 返回：属于 `!"#$%&'()*+,-./:;<=>?@[\]^_`{|}~` 时为 true。
#### `MarkdownEngine::IsAsciiDigit`（方法）

```cpp
static bool IsAsciiDigit(char value)
```

是否 ASCII 数字。

- 参数 `value`：字符。
- 返回：属于 '0'..'9' 时为 true。
#### `MarkdownEngine::IsAsciiAlpha`（方法）

```cpp
static bool IsAsciiAlpha(char value)
```

是否 ASCII 字母。

- 参数 `value`：字符。
- 返回：属于 A-Z / a-z 时为 true。
#### `MarkdownEngine::IsAsciiAlphaNumeric`（方法）

```cpp
static bool IsAsciiAlphaNumeric(char value)
```

是否 ASCII 字母或数字。

- 参数 `value`：字符。
- 返回：字母或数字时为 true。
#### `MarkdownEngine::TrimLeft`（方法）

```cpp
static std::string TrimLeft(const std::string& text)
```

去除行首空格 / 制表符。

- 参数 `text`：源行。
- 返回：去掉缩进后的副本。
#### `MarkdownEngine::TrimRight`（方法）

```cpp
static std::string TrimRight(const std::string& text)
```

去除行尾空格 / 制表符。

- 参数 `text`：源行。
- 返回：去掉行尾空白的副本。
#### `MarkdownEngine::IsBlankLine`（方法）

```cpp
static bool IsBlankLine(const std::string& text)
```

是否空行（只含空格 / 制表符）。

- 参数 `text`：一行文本。
- 返回：无可见字符时为 true。
#### `MarkdownEngine::LeadingSpaces`（方法）

```cpp
static std::size_t LeadingSpaces(const std::string& text)
```

行首空格数量。

- 参数 `text`：一行文本。
- 返回：连续半角空格的数量（Tab 不计入，见文件头的未支持列表）。
#### `MarkdownEngine::FirstWord`（方法）

```cpp
static std::string FirstWord(const std::string& text)
```

取第一个空白分隔的词。

- 参数 `text`：源文本。
- 返回：第一个词。
#### `MarkdownEngine::JoinBlocks`（方法）

```cpp
static std::string JoinBlocks(const std::vector<std::string>& blocks)
```

把多个块用 '\n' 连接成一个字符串。

- 参数 `blocks`：块列表。
- 返回：连接结果。
#### `MarkdownEngine::SplitLines`（方法）

```cpp
static std::vector<std::string> SplitLines(StringView markdown)
```

按行切分输入，并把 CRLF / CR 统一成 LF。

- 参数 `markdown`：输入视图。
- 返回：行列表（不含换行符）。
- 说明：统一换行是块解析的前提：标题下划线、围栏闭合都按"行"判断， 残留的 '\r' 会让 "---\r" 匹配失败。末尾换行不产生额外空行， 因为空行在块解析中本来就会被跳过。
#### `MarkdownEngine::TryParseAtxHeading`（方法）

```cpp
static bool TryParseAtxHeading(const std::string& line, int& level, std::string& content)
```

解析 ATX 标题（# 到 ######）。

- 参数 `line`：一行文本。
- 参数 `level`：输出标题级别 1..6。
- 参数 `content`：输出标题内容（已去掉闭合 # 序列）。
- 返回：匹配时为 true。
- 说明：CommonMark 要求 # 后必须是空白或行尾；闭合 # 序列只有在前面 是空白（或整行都是 #）时才被剥离，"C#" 不会被误剥。
#### `MarkdownEngine::TryParseSetext`（方法）

```cpp
static bool TryParseSetext(const std::string& line, int& level)
```

解析 Setext 标题下划线（=== 或 ---）。

- 参数 `line`：一行文本。
- 参数 `level`：输出标题级别：1 或 2。
- 返回：匹配时为 true。
- 说明：只能在"已有段落"时调用：单独一行 --- 是水平线，不是标题。
#### `MarkdownEngine::IsThematicBreak`（方法）

```cpp
static bool IsThematicBreak(const std::string& line)
```

是否为水平线（--- / *** / ___，允许空格分隔）。

- 参数 `line`：一行文本。
- 返回：匹配时为 true。
- 说明：要求至少 3 个同一标记字符，且行内不能出现其他非空白字符， 因此 "* * *" 是水平线，而 "* item" 不是。
#### `MarkdownEngine::TryParseFenceStart`（方法）

```cpp
static bool TryParseFenceStart(const std::string& line, FenceInfo& fence)
```

解析围栏代码块起始行。

- 参数 `line`：一行文本。
- 参数 `fence`：输出围栏信息。
- 返回：匹配时为 true。
- 说明：反引号围栏的 info string 不允许再出现反引号（CommonMark 规定）， 否则 "```a`b" 会被误判为围栏；~~~ 无此限制。
#### `MarkdownEngine::IsFenceClose`（方法）

```cpp
static bool IsFenceClose(const std::string& line, char marker, std::size_t minimumLength)
```

是否为指定围栏的闭合行。

- 参数 `line`：一行文本。
- 参数 `marker`：围栏字符。
- 参数 `minimumLength`：起始围栏长度。
- 返回：闭合行只能由同种字符（长度不小于起始）和空白组成。
#### `MarkdownEngine::TryParseListMarker`（方法）

```cpp
static bool TryParseListMarker(const std::string& line, ListMarker& marker)
```

解析列表项标记。

- 参数 `line`：一行文本。
- 参数 `marker`：输出标记信息。
- 返回：匹配时为 true。
- 说明：只接受 0..3 空格缩进的标记（更深的缩进属于上一层的续行）。 标记后必须是空白或行尾；有序列表编号最多 9 位，超出按普通 段落处理，避免溢出。内容缩进遵循 CommonMark：标记后 1..4 个 空格算内容缩进，5 个以上只吃掉 1 个（其余属于代码块缩进）。
#### `MarkdownEngine::LooksLikeHtmlBlock`（方法）

```cpp
static bool LooksLikeHtmlBlock(const std::string& line)
```

是否看起来像块级 HTML 起始行。

- 参数 `line`：一行文本。
- 返回：以 < 开始且形态像标签 / 注释 / 声明时为 true。
- 说明：只用于 AllowRawHtml=true 时的透传判定。特意排除 <scheme:...> 形式，否则 "<http://a>" 独占一行时会被 误当成 HTML 块，而 CommonMark 把它当自动链接段落。 真正的标签合法性不做完整校验：本开关只应在可信输入上打开。
#### `MarkdownEngine::IsBlockStartLine`（方法）

```cpp
static bool IsBlockStartLine(const std::string& line, const MarkdownRenderer::Options& options)
```

当前行是否会中断段落（块级起始行）。

- 参数 `line`：一行文本。
- 参数 `options`：渲染开关。
- 返回：会开始新块时为 true。
- 说明：Setext 下划线故意不算"中断"：段落扫描时先检查它并转成标题， 若这里返回 true，"Title\n-----" 会被拆成段落 + 水平线。
#### `MarkdownEngine::ParseCodeSpan`（方法）

```cpp
static bool ParseCodeSpan(const std::string& text, std::size_t start, std::string& content, std::size_t& endIndex)
```

解析行内代码 span（反引号）。

- 参数 `text`：行内源文本。
- 参数 `start`：起始反引号下标。
- 参数 `content`：输出代码内容（换行已换成空格、已按规范去掉一对边界空格）。
- 参数 `endIndex`：输出结束下标（闭合反引号之后）。
- 返回：找到同长度闭合运行时为 true。
- 说明：CommonMark 要求闭合运行长度与开启完全相同：`` `a`` 里的两个 反引号不能闭合单个反引号。因此这里先数开启长度，再按"整段运行" 跳过不匹配的反引号。
#### `MarkdownEngine::ParseDestination`（方法）

```cpp
static bool ParseDestination(const std::string& text, std::size_t& cursor, std::string& destination, std::string& title, bool& hasTitle)
```

解析链接 / 图片的目标部分：(url "title")。

- 参数 `text`：行内源文本。
- 参数 `cursor`：输入输出游标，进入时指向 '(' 之后。
- 参数 `destination`：输出 URL。
- 参数 `title`：输出标题。
- 参数 `hasTitle`：输出是否存在标题。
- 返回：语法完整时 true，且游标停在 ')' 之后。
- 说明：支持 <url> 形式、反斜杠转义、括号成对嵌套（URL 里可以有 括号）；标题支持 "..." / '...' / (...) 三种引法。
#### `MarkdownEngine::ParseLinkAt`（方法）

```cpp
static bool ParseLinkAt(const std::string& text, std::size_t start, bool& isImage, std::string& label, std::string& destination, std::string& title, bool& hasTitle, std::size_t& endIndex)
```

解析链接或图片的完整结构。

- 参数 `text`：行内源文本。
- 参数 `start`：起始下标，指向 '[' 或 '![' 的 '!'。
- 参数 `isImage`：输出是否为图片。
- 参数 `label`：输出方括号内的标签原文。
- 参数 `destination`：输出 URL。
- 参数 `title`：输出标题。
- 参数 `hasTitle`：输出是否存在标题。
- 参数 `endIndex`：输出结束下标（')' 之后）。
- 返回：结构完整时为 true。
- 说明：方括号按深度配对，跳过转义与行内代码，因此 [a [b] c](url) 的 标签是 "a [b] c"；不匹配时调用方按普通 '[' 文本处理。 本实现只支持行内链接，引用式链接未实现（见文件头）。
#### `MarkdownEngine::IsUriAutolink`（方法）

```cpp
static bool IsUriAutolink(const std::string& value)
```

URI 自动链接的 scheme 判定。

- 参数 `value`：<...> 内的文本。
- 返回：形如 scheme:... 时为 true（scheme 2..32 字符）。
#### `MarkdownEngine::IsEmailAutolink`（方法）

```cpp
static bool IsEmailAutolink(const std::string& value)
```

电子邮件自动链接判定（简化：单个 @、域名含点）。

- 参数 `value`：<...> 内的文本。
- 返回：形如 local@domain.tld 时为 true。
#### `MarkdownEngine::ParseAutolink`（方法）

```cpp
static bool ParseAutolink(const std::string& text, std::size_t start, std::size_t& endIndex, std::string& href, std::string& label)
```

解析 <...> 自动链接。

- 参数 `text`：行内源文本。
- 参数 `start`：起始 '<' 下标。
- 参数 `endIndex`：输出结束下标（'>' 之后）。
- 参数 `href`：输出 href 值（邮件带 mailto:）。
- 参数 `label`：输出可见文本。
- 返回：是 URI / 邮件自动链接时为 true。
#### `MarkdownEngine::StripInlineMarkup`（方法）

```cpp
static std::string StripInlineMarkup(const std::string& text)
```

把行内 Markdown 压成纯文本（用于图片 alt）。

- 参数 `text`：标签原文。
- 返回：去掉强调 / 代码定界符、链接目标后的文本。
- 说明：alt 是属性值，不能包含标签；这里只保留可见文字，最后统一由 EscapeText 转义。图片嵌套图片时递归取内层 alt。
#### `MarkdownEngine::LinkDefinition`（类型）

```cpp
struct LinkDefinition final {
```

一条引用式链接定义（CommonMark link reference definition）。

#### `MarkdownEngine::LinkDefinition::Destination`（字段）

```cpp
std::string Destination
```

目标地址。

#### `MarkdownEngine::LinkDefinition::Title`（字段）

```cpp
std::string Title
```

标题（可选）。

#### `MarkdownEngine::LinkDefinition::HasTitle`（字段）

```cpp
bool HasTitle = false
```

是否带有标题。

#### `MarkdownEngine::LinkDefinitionMap`（别名）

```cpp
using LinkDefinitionMap = std::map<std::string, LinkDefinition>
```

引用式链接定义表：规范化标签 → 定义。

#### `MarkdownEngine::FootnoteDefinition`（类型）

```cpp
struct FootnoteDefinition final {
```

单条脚注定义：内容行（已摘掉 `[^label]:` 前缀与缩进）。

#### `MarkdownEngine::FootnoteDefinition::Lines`（字段）

```cpp
std::vector<std::string> Lines
```

内容行（可多段：缩进延续行 + 中间空行）。

#### `MarkdownEngine::FootnoteDefinitionMap`（别名）

```cpp
using FootnoteDefinitionMap = std::map<std::string, FootnoteDefinition>
```

脚注定义表：标签原文 → 定义（标签**区分大小写**，见下）。

#### `MarkdownEngine::FootnoteRegistry`（类型）

```cpp
struct FootnoteRegistry final {
```

脚注注册表：定义表（预扫描收集）+ 引用顺序（行内渲染期填充）。

- 说明：编号 = 首次引用顺序（1 起），与 Pandoc 一致；只渲染**被引用过** 的定义，未被引用的定义静默丢弃。标签匹配是原文精确比较—— 链接标签的"小写 + 空白折叠"规范化是 CommonMark 给链接的规则， 脚注扩展（Pandoc / PHP-Markdown-Extra）没有规定，保持原样最不 意外。整个注册表随一次 RenderDocument 调用生灭，不跨调用持有。
#### `MarkdownEngine::FootnoteRegistry::Definitions`（字段）

```cpp
FootnoteDefinitionMap Definitions
```

定义表（预扫描收集）。

#### `MarkdownEngine::FootnoteRegistry::Order`（字段）

```cpp
std::vector<std::string> Order
```

被引用过的标签，按首次引用顺序。

#### `MarkdownEngine::FootnoteRegistry::Numbers`（字段）

```cpp
std::map<std::string, std::size_t> Numbers
```

标签 → 1 起编号。

#### `MarkdownEngine::FootnoteRegistry::NumberFor`（方法）

```cpp
std::size_t NumberFor(const std::string& label)
```

取标签的编号；首次出现时分配下一个编号。

- 参数 `label`：脚注标签原文。
- 返回：1 起的编号。
#### `MarkdownEngine::TryParseFootnoteDefinitionLine`（方法）

```cpp
static bool TryParseFootnoteDefinitionLine( const std::string& line, std::string& label, std::string& rest)
```

解析一行是否为脚注定义起始：`^ {0,3}[^label]:`。

- 参数 `line`：输入行。
- 参数 `label`：输出标签（[ ] 之间的原文）。
- 参数 `rest`：输出 ":" 之后的行内剩余文本。
- 返回：是脚注定义返回 true。
- 说明：与链接定义 `[label]:` 的区别只在 `^` 前缀；缩进上限 3 空格与 CommonMark 块级结构一致。代码围栏内的同名行不算 （调用方负责围栏状态）。
#### `MarkdownEngine::CollectFootnoteDefinitions`（方法）

```cpp
static void CollectFootnoteDefinitions(const std::vector<std::string>& lines, std::vector<std::string>& bodyLines, FootnoteRegistry& footnotes)
```

预扫描脚注定义：收集定义内容并产出**摘除了定义块**的正文行流。

- 参数 `lines`：全部输入行。
- 参数 `bodyLines`：输出：摘除脚注定义块后的正文行流。
- 参数 `footnotes`：定义写入的注册表。
- 说明：定义块 = 定义行 + 后续"缩进 ≥4 空格或空白"的延续行（Pandoc 的延续规则）；遇到首个非空白且缩进不足的行即结束。延续行统一 剥掉 4 空格基准缩进，使多段内容走普通块渲染。围栏内的 `[^x]:` 不算定义（与 CollectLinkDefinitions 同一围栏状态机）。
#### `MarkdownEngine::NormalizeLinkLabel`（方法）

```cpp
static std::string NormalizeLinkLabel(const std::string& label)
```

规范化链接标签：小写 + 空白折叠 + 去首尾（CommonMark 规则）。

- 参数 `label`：原始标签。
- 返回：规范化后的标签。
#### `MarkdownEngine::TryParseLinkDefinitionLine`（方法）

```cpp
static bool TryParseLinkDefinitionLine(const std::string& line, std::string& label, LinkDefinition& definition)
```

解析引用式链接定义行：` {0,3}[label]: destination ["title"]`。

- 参数 `line`：候选行。
- 参数 `label`：输出规范化标签。
- 参数 `definition`：输出去义（目标 + 标题）。
- 返回：是定义行时为 true。
- 说明：标题与目标只认**同一行**内的写法（CommonMark 允许标题换行的多行 定义，此处不支持，已列入边界清单）；标签内容须非空。
#### `MarkdownEngine::CollectLinkDefinitions`（方法）

```cpp
static void CollectLinkDefinitions(const std::vector<std::string>& lines, LinkDefinitionMap& links)
```

预扫描：收集全部引用式链接定义。

- 参数 `lines`：全文档行。
- 参数 `links`：输出定义表（已按规范化标签去重，首个生效）。
- 说明：围栏代码块内的行跳过（fence 跟踪）；缩进 4+ 的行天然不匹配 定义行模式（缩进代码块）。CommonMark 允许定义出现在容器 （引用/列表）内——这里按"任意非围栏行"近似，已列入边界清单。
#### `MarkdownEngine::InlineRenderer`（类型）

```cpp
struct InlineRenderer final {
```

行内渲染器：一次扫描产出片段，再统一配对强调分隔符。

#### `MarkdownEngine::InlineRenderer::Text`（字段）

```cpp
const std::string Text
```

源文本。

#### `MarkdownEngine::InlineRenderer::Config`（字段）

```cpp
const MarkdownRenderer::Options& Config
```

渲染开关。

#### `MarkdownEngine::InlineRenderer::Links`（字段）

```cpp
const LinkDefinitionMap& Links
```

引用式链接定义表（文档级，只读）。

#### `MarkdownEngine::InlineRenderer::Footnotes`（字段）

```cpp
FootnoteRegistry* Footnotes
```

脚注注册表（文档级；编号在这里按首次引用分配）。

#### `MarkdownEngine::InlineRenderer::Chunks`（字段）

```cpp
std::vector<Chunk> Chunks
```

输出片段。

#### `MarkdownEngine::InlineRenderer::Markers`（字段）

```cpp
std::vector<Delimiter> Markers
```

待配对的 * / _ 运行。

#### `MarkdownEngine::InlineRenderer::Pending`（字段）

```cpp
std::string Pending
```

尚未落片的普通文本（保持原文，落片时统一转义）。

#### `MarkdownEngine::InlineRenderer::InlineRenderer`（方法）

```cpp
InlineRenderer(const std::string& text, const MarkdownRenderer::Options& options, const LinkDefinitionMap& links, FootnoteRegistry* footnotes) : Text(text) , Config(options) , Links(links) , Footnotes(footnotes)
```

构造。

- 参数 `text`：行内源文本。
- 参数 `options`：渲染开关。
- 参数 `links`：引用式链接定义表。
- 参数 `footnotes`：脚注注册表（可为 nullptr = 语法关闭）。
#### `MarkdownEngine::InlineRenderer::Flush`（方法）

```cpp
void Flush()
```

把待处理文本转义后落成一个片段。

#### `MarkdownEngine::InlineRenderer::PushHtml`（方法）

```cpp
void PushHtml(const std::string& html)
```

追加一段已构造好的 HTML 片段。

- 参数 `html`：HTML（调用方保证其中动态内容已转义）。
#### `MarkdownEngine::InlineRenderer::PushLineBreak`（方法）

```cpp
void PushLineBreak()
```

追加一个硬换行标签（受 XhtmlSelfClosing 影响）。

#### `MarkdownEngine::InlineRenderer::ConsumeCodeSpan`（方法）

```cpp
bool ConsumeCodeSpan(std::size_t& index)
```

处理行内代码；不是完整代码 span 时按字面反引号处理。

- 参数 `index`：输入输出下标。
- 返回：总是 true（消费了至少一个字符）。
#### `MarkdownEngine::InlineRenderer::ParseReferenceShape`（方法）

```cpp
bool ParseReferenceShape(std::size_t& index, bool& isImage, std::string& textLabel, std::string& refLabel, std::size_t& endIndex) const
```

解析引用式链接/图片的形状（CommonMark full / collapsed / shortcut 三种），不查表。

- 参数 `index`：输入输出下标。
- 参数 `isImage`：输出是否图片（`![...]`）。
- 参数 `textLabel`：输出方括号内的文本。
- 参数 `refLabel`：输出用于查表的标签（collapsed 时 = 文本）。
- 参数 `endIndex`：输出消费结束的下标。
- 返回：形状成立时为 true（查表失败仍可能返回 true）。
#### `MarkdownEngine::InlineRenderer::ConsumeFootnoteRef`（方法）

```cpp
bool ConsumeFootnoteRef(std::size_t& index)
```

尝试把 `[^label]` 解析为脚注引用。

- 参数 `index`：输入输出下标。
- 返回：命中已定义的脚注并渲染时为 true；否则调用方按普通 字符继续（最终输出字面文本）。
- 说明：输出形态（Pandoc 风格）： <sup class="footnote-ref"><a href="#fn-N" id="fnref-N">[N]</a></sup>，N 由注册表按首次 引用顺序分配。标签未定义时返回 false，让链接解析器接手 ——最坏情况下输出转义后的字面 [^label]，绝不吞内容。
#### `MarkdownEngine::InlineRenderer::ConsumeReferenceLink`（方法）

```cpp
bool ConsumeReferenceLink(std::size_t& index)
```

尝试以**引用式**解析链接/图片（full / collapsed / shortcut）。

- 参数 `index`：输入输出下标。
- 返回：查表命中并渲染时为 true；否则调用方按普通字符继续。
#### `MarkdownEngine::InlineRenderer::ConsumeLink`（方法）

```cpp
bool ConsumeLink(std::size_t& index)
```

尝试处理链接或图片。

- 参数 `index`：输入输出下标。
- 返回：成功解析时为 true；否则调用方按普通字符继续。
#### `MarkdownEngine::InlineRenderer::ConsumeAutolink`（方法）

```cpp
bool ConsumeAutolink(std::size_t& index)
```

尝试处理 <...> 自动链接。

- 参数 `index`：输入输出下标。
- 返回：成功解析时为 true；否则调用方按普通字符继续。
#### `MarkdownEngine::InlineRenderer::FindStrikethroughClose`（方法）

```cpp
bool FindStrikethroughClose(std::size_t startIndex, std::size_t& closeIndex)
```

从 之后寻找成对的关闭 ~~（GFM 删除线）。 跳过代码段与反斜杠转义；~~ 嵌套不做递归配对（简化，见边界清单）。

- 参数 `startIndex`：开启 ~~ 之后的下标。
- 参数 `closeIndex`：输出关闭 ~~ 的下标。
- 返回：找到时为 true。
#### `MarkdownEngine::InlineRenderer::ConsumeStrikethrough`（方法）

```cpp
bool ConsumeStrikethrough(std::size_t& index)
```

尝试处理 GFM 删除线 ~~text~~。

- 参数 `index`：输入输出下标。
- 返回：成功解析成对时为 true；否则调用方按普通字符继续。
- 说明：只处理恰好两个波浪线（`~~~x~~~` 等更长运行保持字面量，简化 处理已在文件头边界清单注明）；开启与关闭之间不跨段落—— 行内渲染以段落为单位，天然满足 GFM "删除线不跨段" 规则。
#### `MarkdownEngine::InlineRenderer::IsRuleOfThree`（方法）

```cpp
static bool IsRuleOfThree(const Delimiter& opener, const Delimiter& closer)
```

CommonMark "rule of 3"：避免把 **a* 之类的运行错配。

- 参数 `opener`：候选开启运行。
- 参数 `closer`：当前闭合运行。
- 返回：本对应当跳过时为 true。
#### `MarkdownEngine::InlineRenderer::ResolveMarkers`（方法）

```cpp
void ResolveMarkers()
```

配对全部强调分隔符。

- 说明：对每个可闭合运行，向左寻找最近的同字符可开启运行；每轮消耗 2 个（<strong>）或 1 个（<em>）字符。标签挂在片段 的 Prefix / Suffix 上，因此同一对分隔符剩余字符还能继续配对 （***both*** → <strong><em>...</em></strong>）。
#### `MarkdownEngine::InlineRenderer::Run`（方法）

```cpp
std::string Run()
```

执行扫描、配对并序列化。

- 返回：HTML 片段。
#### `MarkdownEngine::RenderInline`（方法）

```cpp
static std::string RenderInline(const std::string& text, const MarkdownRenderer::Options& options, const LinkDefinitionMap& links, FootnoteRegistry* footnotes)
```

渲染一段行内文本。

- 参数 `text`：源文本（可含 '\n' 作为软换行）。
- 参数 `options`：渲染开关。
- 参数 `links`：引用式链接定义表（文档级）。
- 参数 `footnotes`：脚注注册表（引用编号在这里分配；可为 nullptr）。
- 返回：HTML。
#### `MarkdownEngine::RenderList`（方法）

```cpp
static void RenderList(const std::vector<std::string>& lines, std::size_t& index, std::size_t end, const MarkdownRenderer::Options& options, const LinkDefinitionMap& links, FootnoteRegistry* footnotes, std::vector<std::string>& blocks)
```

渲染一个列表（含全部同层项），并把 index 推到列表之后。

- 参数 `lines`：当前容器的行集合。
- 参数 `index`：输入输出行下标。
- 参数 `end`：行集合结束位置。
- 参数 `options`：渲染开关。
- 参数 `blocks`：输出块列表。
- 说明：每个列表项把自己"去掉内容缩进"后的子行交给 RenderBlocks 递归， 因此嵌套列表、引用、代码块无需特殊分支。紧凑列表（tight） 会剥掉顶层段落的 <p>，与 CommonMark 的 <li>a</li> 形态一致；出现空行则整表转 loose，保留 <p>。
#### `MarkdownEngine::RenderQuote`（方法）

```cpp
static void RenderQuote(const std::vector<std::string>& lines, std::size_t& index, std::size_t end, const MarkdownRenderer::Options& options, const LinkDefinitionMap& links, FootnoteRegistry* footnotes, std::vector<std::string>& blocks)
```

渲染引用块，并把 index 推到引用之后。

- 参数 `lines`：当前容器的行集合。
- 参数 `index`：输入输出行下标。
- 参数 `end`：行集合结束位置。
- 参数 `options`：渲染开关。
- 参数 `blocks`：输出块列表。
- 说明：每行剥掉一层 '>'（以及其后的一个空格）后递归渲染，嵌套引用 由此自然成立。允许 CommonMark 的惰性续行：无 '>' 且不是新块 起始的非空行归入引用；但空行会终止引用（简化点，见文件头）。
#### `MarkdownEngine::TableColumnAlign`（类型）

```cpp
enum class TableColumnAlign {
```

GFM 表格单元格的对齐方式。

#### `MarkdownEngine::None`（枚举值）

```cpp
None
```

未指定（不输出 align 属性）。

#### `MarkdownEngine::Left`（枚举值）

```cpp
Left
```

:--- 左对齐。

#### `MarkdownEngine::Center`（枚举值）

```cpp
Center
```

:---: 居中。

#### `MarkdownEngine::Right`（枚举值）

```cpp
Right
```

---: 右对齐。

#### `MarkdownEngine::TrimRightSpaces`（方法）

```cpp
static std::string TrimRightSpaces(const std::string& text)
```

去掉行尾空白。

#### `MarkdownEngine::SplitTableRow`（方法）

```cpp
static void SplitTableRow(const std::string& row, std::vector<std::string>& cells)
```

按 GFM 规则切分表格行：管道分隔（\| 转义不切分、反引号代码段内 不切分），行首/行尾的单根管道可省略，省略时去掉对应的空端格。

- 参数 `row`：表格行。
- 参数 `cells`：输出切分后的单元格（已去转义与首尾空白）。
#### `MarkdownEngine::TryParseTableDelimiter`（方法）

```cpp
static bool TryParseTableDelimiter(const std::string& row, std::vector<TableColumnAlign>& aligns)
```

解析 GFM 分隔行（:--- / :---: / --- 等），失败返回 false。

- 参数 `row`：候选行。
- 参数 `aligns`：输出每列对齐方式。
- 返回：是分隔行时为 true。
#### `MarkdownEngine::RenderTable`（方法）

```cpp
static std::size_t RenderTable(const std::vector<std::string>& lines, std::size_t headerIndex, std::size_t end, const MarkdownRenderer::Options& options, const LinkDefinitionMap& links, FootnoteRegistry* footnotes, std::vector<std::string>& blocks)
```

渲染 GFM 表格并把行号推到表格之后。

- 参数 `lines`：行集合。
- 参数 `headerIndex`：表头行下标。
- 参数 `end`：行集合结束位置。
- 参数 `options`：渲染开关。
- 参数 `blocks`：输出块列表。
- 返回：表格结束后的行下标（下一条待处理行）。
- 说明：对齐按 GFM 规范输出 `align` 属性；表头单元格 <th>， 表体 <td>。单元格数与分隔行列数对齐：不足补空格、超出截断 （GFM 规范行为）。表体行持续到空行或无管道的行。
#### `MarkdownEngine::TryParseTaskMarker`（方法）

```cpp
static bool TryParseTaskMarker(const std::string& line, bool& checked, std::size_t& restStart)
```

识别列表项首部的任务列表标记（GFM task list）： [ ] / [x] / [X] + 至少一个空格。

- 参数 `line`：列表项首行（前导空白已去除）。
- 参数 `checked`：输出是否勾选。
- 参数 `restStart`：输出正文的起始下标。
- 返回：是任务列表标记时为 true。
#### `MarkdownEngine::IsDefinitionMarkerLine`（方法）

```cpp
static bool IsDefinitionMarkerLine(const std::string& line)
```

判断一行是否为定义列表的定义行：`^ {0,3}:(空白|行尾)`。

- 参数 `line`：输入行。
- 返回：是定义行返回 true。
- 说明：":" 之后必须紧跟空白或行尾——冒号开头的普通文本（":abc"）不算， 避免误吞正文。缩进上限 3 空格与 CommonMark 块级结构一致。
#### `MarkdownEngine::IsDefinitionTermLine`（方法）

```cpp
static bool IsDefinitionTermLine(const std::string& line, const MarkdownRenderer::Options& options)
```

判断一行是否可作定义列表的 **term** 行。

- 参数 `line`：输入行。
- 参数 `options`：渲染开关（块起始判定需要）。
- 返回：可作 term 返回 true。
- 说明：排除三类：空白/缩进 ≥4（那是代码块）、定义行自身、链接定义行 与其他块级结构（标题/围栏/引用/列表……）。term 组的前瞻扫描 会用同一判定保证"组内行"都是纯文本。
#### `MarkdownEngine::IsDefinitionListStart`（方法）

```cpp
static bool IsDefinitionListStart(const std::vector<std::string>& lines, std::size_t index, std::size_t end, const MarkdownRenderer::Options& options)
```

判断 lines[index] 起是否构成定义列表。

- 参数 `lines`：行集合。
- 参数 `index`：候选 term 行下标。
- 参数 `end`：结束下标。
- 参数 `options`：渲染开关。
- 返回：构成定义列表返回 true。
- 说明：形态：**连续** term 行（term 之间不掺空行）→ 可选空行（松散 形态）→ 定义行。前瞻越过整个 term 组是必须的——两个 term 共享 一条定义时，index+1 是第二个 term 而非定义行。
#### `MarkdownEngine::RenderDefinitionList`（方法）

```cpp
static void RenderDefinitionList(const std::vector<std::string>& lines, std::size_t& index, std::size_t end, const MarkdownRenderer::Options& options, const LinkDefinitionMap& links, FootnoteRegistry* footnotes, std::vector<std::string>& blocks)
```

渲染定义列表（PHP Markdown Extra / Pandoc 语义）。

- 参数 `lines`：行集合。
- 参数 `index`：输入输出下标（推到列表之后）。
- 参数 `end`：结束下标。
- 参数 `options`：渲染开关。
- 参数 `links`：引用式链接定义表。
- 参数 `footnotes`：脚注注册表（term/dd 里的引用照常编号）。
- 参数 `blocks`：输出块列表。
- 说明：结构：`term 行(可多条)` + `: 定义(可多条)`，渲染为 <dl> / <dt> / <dd>。延续行缩进 ≥4 空格并剥掉 基准缩进；dd 内容与脚注定义同一套子块渲染。松散判定：item 之间出现空行 → 单段 dd 也保留 <p> 包装；紧凑时剥掉唯一 的外层 <p>（与列表的 tight 语义一致）。新 term 组的 前瞻失败（后面不是 ": " 行）即结束列表，剩余行交还主循环。
#### `MarkdownEngine::RenderBlocks`（方法）

```cpp
static void RenderBlocks(const std::vector<std::string>& lines, std::size_t begin, std::size_t end, const MarkdownRenderer::Options& options, const LinkDefinitionMap& links, FootnoteRegistry* footnotes, std::vector<std::string>& blocks)
```

渲染一组行（容器的块序列）。

- 参数 `lines`：行集合。
- 参数 `begin`：起始下标。
- 参数 `end`：结束下标。
- 参数 `options`：渲染开关。
- 参数 `blocks`：输出块列表（每项是完整 HTML 块）。
- 说明：优先级按 CommonMark 的块起始顺序：空行 → ATX → 围栏 → 引用 → 水平线 → HTML 块 → 列表 → 缩进代码 → 表格 → 定义列表（第 134 轮） → 段落（含 Setext）。 水平线必须早于列表：`* * *` 既像列表又像水平线，规范判为后者。 表格只在块起始位置识别（不打断已开始的段落）。
#### `MarkdownEngine::RenderDocument`（方法）

```cpp
static String RenderDocument(StringView markdown, const MarkdownRenderer::Options& options)
```

入口：把 Markdown 视图渲染为 ASL 字符串。

- 参数 `markdown`：输入视图。
- 参数 `options`：渲染开关。
- 返回：HTML；空输入为空串。
#### `ToHtml`（方法）

```cpp
inline String MarkdownRenderer::ToHtml(StringView markdown, const Options& options = {})
```

函数 `ToHtml`：按参数完成对应操作。

- 参数 `markdown`：输入参数 `markdown`。
- 参数 `options`：输入参数 `options`。
- 返回：操作结果。
#### `EscapeHtml`（方法）

```cpp
inline String MarkdownRenderer::EscapeHtml(StringView text)
```

函数 `EscapeHtml`：按参数完成对应操作。

- 参数 `text`：输入参数 `text`。
- 返回：操作结果。
## ASL/Text/NaturalSort.h

#### `NaturalSortOptions`（类型）

```cpp
struct NaturalSortOptions final {
```

自然序比较的可选开关。

#### `NaturalSortOptions::CaseInsensitive`（字段）

```cpp
bool CaseInsensitive = true
```

是否忽略 ASCII 大小写（只折叠 'A'-'Z'，不影响其他字节）。

#### `NaturalSortOptions::DigitsOnly`（字段）

```cpp
bool DigitsOnly = true
```

是否识别数字段：true 时只有十进制数字段（'0'-'9'）参与数值比较； false 时关闭数字段识别，整体退化为「按字节序（可选大小写折叠）」比较。

#### `NaturalSort`（类型）

```cpp
class NaturalSort final {
```

自然序比较与排序工具。

#### `NaturalSort::NaturalSort`（方法）

```cpp
NaturalSort()
```

禁用实例化，全部是静态函数。

#### `NaturalSort::Compare`（方法）

```cpp
static Int32 Compare(StringView left, StringView right, const NaturalSortOptions& options = {})
```

自然序比较：把连续数字段按数值比较，其余按字节比较。

- 参数 `left`：左串。
- 参数 `right`：右串。
- 参数 `options`：比较选项。
- 返回：小于 0、等于 0、大于 0 三种结果之一；只有两串完全等价时才返回 0。
- 说明：「完全等价」在 `NaturalSortOptions::CaseInsensitive` 为真时 指忽略 ASCII 大小写后相同（例如 "Alpha" 与 "alpha"），否则指逐字节相同。
#### `NaturalSort::Less`（方法）

```cpp
static bool Less(StringView left, StringView right, const NaturalSortOptions& options = {})
```

是否位于前面（用于排序谓词，严格弱序）。

- 参数 `left`：左串。
- 参数 `right`：右串。
- 参数 `options`：比较选项。
- 返回：应排在 之前时为 true。
#### `NaturalSort::Sort`（方法）

```cpp
static void Sort(Collections::List<String>& values, const NaturalSortOptions& options = {})
```

就地排序（按 `Less` 的自然序）。

- 参数 `values`：待排序的字符串列表。
- 参数 `options`：比较选项。
- 说明：比较器版本：额外内存近似 O(1)，每次比较都重新扫描字符串。 小列表或内存紧张时优先用它。
#### `NaturalSort::SortByKey`（方法）

```cpp
static void SortByKey(Collections::List<String>& values, const NaturalSortOptions& options = {})
```

按键排序：先为每个元素生成一次键，再按键排序。

- 参数 `values`：待排序的字符串列表。
- 参数 `options`：比较选项。
- 说明：decorate-sort-undecorate 版本：键只生成一次，比较变成纯字节比较， 大列表通常显著快于比较器版本；代价是额外 O(总字节数) 的键内存。 稳定并列：键相同的元素按原下标升序，结果确定。
#### `NaturalSort::Key`（方法）

```cpp
static String Key(StringView value, [[maybe_unused]] UInt32 digitWidth = 20, const NaturalSortOptions& options = {})
```

生成与 `Compare` 同序的二进制键，用于索引和反复比较。

- 参数 `value`：源字符串，可以包含 NUL。
- 参数 `digitWidth`：保留旧调用的参数；变长编码不再使用固定宽度。
- 参数 `options`：与比较时一致的大小写及数字识别选项。
- 返回：按无符号字节比较的键；可能含 NUL 和非 UTF-8 字节。
- 说明：数字段使用 '0' 作标签，后跟有效位数、有效数字、反序编码的前导零数。 长度字段是自定界的，支持 SizeType 的完整范围。不要与旧版本生成的键混排； 若持久化，应重新生成并使用二进制排序规则。
## ASL/Text/NewlineCountScan.h

#### `NewlineCountScan`（类型）

```cpp
class NewlineCountScan final {
```

行数与换行风格统计（单遍扫描）。

- 说明：CRLF 需要回退判断，用"上一个字节是否为 CR"的状态位代替回溯， 因此整段文本只读一遍即可得到行数、CR/LF/CRLF 三种换行各自的计数。
#### `NewlineCountScan::Result`（类型）

```cpp
struct Result {
```

换行统计结果。

#### `NewlineCountScan::Result::Lines`（字段）

```cpp
SizeType Lines
```

行数（末行无换行也算一行）。

#### `NewlineCountScan::Result::Crlf`（字段）

```cpp
SizeType Crlf
```

CRLF 序列个数。

#### `NewlineCountScan::Result::Lf`（字段）

```cpp
SizeType Lf
```

孤立 LF 个数。

#### `NewlineCountScan::Result::Cr`（字段）

```cpp
SizeType Cr
```

孤立 CR 个数。

#### `NewlineCountScan::Result::IsPureCrlf`（方法）

```cpp
bool IsPureCrlf() const noexcept
```

是否全部为 CRLF。

#### `NewlineCountScan::NewlineCountScan`（方法）

```cpp
NewlineCountScan()
```

静态类，禁止实例化。

#### `NewlineCountScan::Scan`（方法）

```cpp
static Result Scan(const char* text, SizeType length) noexcept
```

扫描文本的换行信息。

- 参数 `text`：文本。
- 参数 `length`：长度。
- 返回：统计结果；空文本行数为 0。
## ASL/Text/Normalization.h

#### `NormalizationForm`（类型）

```cpp
enum class NormalizationForm : UInt8 {
```

Unicode 规范化形式（UAX #15 定义的四种形式）。

- 说明：取值低位表示"是否组合"（0 组合、1 不组合），高位表示"是否应用兼容分解" （0 规范、1 兼容），实现里按位判断即可。
#### `NFC`（枚举值）

```cpp
NFC = 0
```

规范分解后重新组合；U+00E9 与 "e" + U+0301 会得到同一个字节序列。

#### `NFD`（枚举值）

```cpp
NFD = 1
```

规范分解但不组合；每个组合附加符号都单独保留。

#### `NFKC`（枚举值）

```cpp
NFKC = 2
```

兼容分解后重新组合；连字与全角形式会被展开成基本字符。

#### `NFKD`（枚举值）

```cpp
NFKD = 3
```

兼容分解但不组合；上标、连字、全角、圆圈数字都会展开成基本字符。

#### `UnicodeNormalizer`（类型）

```cpp
class UnicodeNormalizer final {
```

UTF-8 文本的 Unicode 规范化，以及规范化感知的简单大小写折叠。

- 说明：无状态类，接口全部静态；输入输出都是 UTF-8 字节串（与库内 String 一致）。 表由 Unicode 16.0.0 生成并直接编在本文件里，不依赖 ICU 或外部数据文件。 覆盖范围与未覆盖部分的完整说明见文件头注释——简言之：拉丁 / 希腊 / 西里尔 / 常用标点 / 全角半角 / 假名 / 连字是完整的，CJK 兼容表意文字与 增补平面的表现形不展开（原样保留）。
#### `UnicodeNormalizer::Normalize`（方法）

```cpp
static String Normalize(StringView utf8, NormalizationForm form)
```

把 UTF-8 文本规范化为指定形式（宽容模式，永不失败）。

- 参数 `utf8`：输入文本，UTF-8 字节串。
- 参数 `form`：目标规范化形式。
- 返回：规范化后的 UTF-8 文本；非法字节各被替换成一个 U+FFFD。
- 说明：需要"输入必须是合法 UTF-8，否则明确失败"时请用 TryNormalize；本函数 按库约定静默替换，适合展示前的宽松清洗。覆盖范围之外的码点在 NFKC/NFKD 下原样保留（见文件头"未覆盖"一节）。
#### `UnicodeNormalizer::TryNormalize`（方法）

```cpp
static bool TryNormalize(StringView utf8, NormalizationForm form, String& output, String& error)
```

严格规范化：输入含非法 UTF-8 时直接失败，不做静默替换。

- 参数 `utf8`：输入文本，UTF-8 字节串。
- 参数 `form`：目标规范化形式。
- 参数 `output`：输出串；失败时清空。
- 参数 `error`：失败原因与字节偏移；成功时清空。
- 返回：成功返回 true；含非法或截断的 UTF-8 序列时返回 false。
- 说明：与 Normalize 的唯一差别就是这段坏字节的处理：这里宁可把 false 和偏移 交给调用方，也不让损坏数据混进规范化结果。主键、去重、摘要这类场景 应当用本函数，因为"悄悄替换成 U+FFFD"会让两个不同的坏输入撞成同一个 键值。
#### `UnicodeNormalizer::IsNormalized`（方法）

```cpp
static bool IsNormalized(StringView utf8, NormalizationForm form)
```

判断文本是否已经处于指定的规范化形式。

- 参数 `utf8`：输入文本，UTF-8 字节串。
- 参数 `form`：要检查的规范化形式。
- 返回：已经是该形式返回 true；含非法 UTF-8 时返回 false。
- 说明：语义等价于"Normalize(utf8, form) 与原字节逐一相等"，但实现会先做严格 解码，因此含非法序列的输入一律返回 false，不会被替换后的文本蒙混过关。 内部需要一次完整规范化，会分配。
#### `UnicodeNormalizer::CanonicalCaseFold`（方法）

```cpp
static String CanonicalCaseFold(StringView utf8)
```

规范化感知的简单大小写折叠，可用于大小写不敏感的去重与搜索。

- 参数 `utf8`：输入文本，UTF-8 字节串。
- 返回：折叠后的 UTF-8 文本；规范等价且仅大小写不同的文本会得到同一结果。
- 说明：流程是"规范分解 → 逐码点简单折叠 → 规范重排 → 规范组合"，所以同一个 字符的 NFD 写法与 NFC 写法折叠结果相同——这正是普通 Rune::ToLowerInvariant 做不到的。 这里用的是 CaseFolding.txt 的**简单**折叠，只做 1 对 1 映射：Unicode 有 104 个码点的**完整**折叠是 1 对多（U+00DF ß、U+0130 İ、U+0149、 U+01F0、U+0390、U+03B0、U+0587、U+1E96..U+1E9A、U+1F50 等希腊语 组合、U+1FB2..U+1FFC、U+FB00..U+FB06 与 U+FB13..U+FB17 连字）， 这些在本函数里保持原样，因此 "STRASSE" 与 "straße" **不会**折叠成同一串。 需要完整折叠请先用 NFKC 展开连字，再对 ß、İ 之类做业务层等价替换。 唯一的 1 对多例外是 U+1E9E（大写 ẞ）：按其 CaseFolding.txt 的 S 状态 折成 U+00DF。
## ASL/Text/NumberFormatKernels.h

#### `NumberFormatKernels`（类型）

```cpp
class NumberFormatKernels final {
```

整数快速格式化与分组内核内核。

#### `NumberFormatKernels::NumberFormatKernels`（方法）

```cpp
NumberFormatKernels()
```

静态类，禁止实例化。

#### `NumberFormatKernels::FormatUInt`（方法）

```cpp
static SizeType FormatUInt(UInt64 value, UInt32 base, String& output)
```

按 2 至 16 进制格式化无符号整数。

- 参数 `value`：待格式化数值。
- 参数 `base`：进制。
- 参数 `output`：输出字符串（追加）。
- 返回：追加字符数，进制非法返回 0。
#### `NumberFormatKernels::FormatPadded`（方法）

```cpp
static SizeType FormatPadded(UInt64 value, SizeType width, char pad, String& output)
```

定宽右对齐格式化十进制整数。

- 参数 `value`：待格式化数值。
- 参数 `width`：最小宽度。
- 参数 `pad`：填充字符。
- 参数 `output`：输出字符串（追加）。
- 返回：追加字符数。
#### `NumberFormatKernels::ThousandsGroup`（方法）

```cpp
static SizeType ThousandsGroup(UInt64 value, char separator, String& output)
```

按千位分组格式化十进制整数。

- 参数 `value`：待格式化数值。
- 参数 `separator`：分组分隔符。
- 参数 `output`：输出字符串（追加）。
- 返回：追加字符数。
## ASL/Text/NumberScanKernels.h

#### `NumberScanKernels`（类型）

```cpp
class NumberScanKernels final {
```

十进制数字扫描与格式化内核工具。

#### `NumberScanKernels::NumberScanKernels`（方法）

```cpp
NumberScanKernels()
```

静态类，禁止实例化。

#### `NumberScanKernels::ParseUInt64`（方法）

```cpp
static bool ParseUInt64(StringView text, UInt64& value) noexcept
```

解析无符号 64 位十进制整数（仅数字、溢出检查）。

- 参数 `text`：输入文本。
- 参数 `value`：输出数值。
- 返回：成功返回 true。
#### `NumberScanKernels::ParseInt64`（方法）

```cpp
static bool ParseInt64(StringView text, Int64& value) noexcept
```

解析有符号 64 位十进制整数（可选正负号）。

- 参数 `text`：输入文本。
- 参数 `value`：输出数值。
- 返回：成功返回 true。
#### `NumberScanKernels::DigitCount`（方法）

```cpp
static SizeType DigitCount(UInt64 value) noexcept
```

返回无符号十进制数字位数（0 为 1 位）。

- 参数 `value`：输入数值。
- 返回：位数。
#### `NumberScanKernels::FormatUInt64`（方法）

```cpp
static SizeType FormatUInt64(UInt64 value, String& output)
```

把无符号 64 位整数格式化为十进制文本。

- 参数 `value`：输入数值。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `NumberScanKernels::IsAllDigits`（方法）

```cpp
static bool IsAllDigits(StringView text) noexcept
```

判断文本非空且全部为十进制数字。

- 参数 `text`：输入文本。
- 返回：全为数字返回 true。
## ASL/Text/OrdinalFormat.h

#### `OrdinalFormat`（类型）

```cpp
class OrdinalFormat final {
```

英文序数词格式化工具。

#### `OrdinalFormat::OrdinalFormat`（方法）

```cpp
OrdinalFormat()
```

静态类，禁止实例化。

#### `OrdinalFormat::Suffix`（方法）

```cpp
static const char* Suffix(UInt32 number) noexcept
```

返回序数后缀 st/nd/rd/th。

- 参数 `number`：非负整数。
- 返回：静态后缀字符串。
#### `OrdinalFormat::Append`（方法）

```cpp
static SizeType Append(UInt32 number, String& output)
```

把序号与后缀追加到输出。

- 参数 `number`：非负整数。
- 参数 `output`：输出字符串（追加写入）。
- 返回：追加字节数。
#### `OrdinalFormat::Format`（方法）

```cpp
static String Format(UInt32 number)
```

格式化为序数文本。

- 参数 `number`：非负整数。
- 返回：如 "1st"、"12th"。
## ASL/Text/PadLeft.h

#### `PadLeft`（类型）

```cpp
class PadLeft final {
```

左侧填充到指定宽度工具。

#### `PadLeft::PadLeft`（方法）

```cpp
PadLeft()
```

静态类，禁止实例化。

#### `PadLeft::Apply`（方法）

```cpp
static SizeType Apply(StringView text, SizeType width, char fill, String& output)
```

当文本长度不足时在左侧填充指定字符至目标长度。

- 参数 `text`：输入文本。
- 参数 `width`：目标最小长度。
- 参数 `fill`：填充字符。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/PhoneticCodes.h

#### `PhoneticCodes`（类型）

```cpp
class PhoneticCodes final {
```

语音编码工具：无状态，所有成员均为静态。

#### `PhoneticCodes::PhoneticCodes`（方法）

```cpp
PhoneticCodes()
```

构造 `PhoneticCodes`：按参数初始化实例。

#### `PhoneticCodes::Soundex`（方法）

```cpp
static String Soundex(const String& name, SizeType digits = 3) noexcept
```

计算 Soundex 键。

- 参数 `name`：人名或英文词。
- 参数 `digits`：保留的数字码位数，通常 3；至少 1。
- 返回：大写首字母加数字码；空输入返回空串。
- 说明：h/w 不打断重复码合并，元音与 y 会打断：这是 Tymczak → T522 与 Ashcraft → A261 的关键（后者开头的 h 不额外产生码）。
#### `PhoneticCodes::Metaphone`（方法）

```cpp
static String Metaphone(const String& word, SizeType maxLength = 0) noexcept
```

计算简化 Metaphone 键。

- 参数 `word`：英文单词或人名。
- 参数 `maxLength`：输出长度上限，0 表示不截断。
- 返回：大写辅音骨架；空输入返回空串。
- 说明：按经典规则逐字符转换；元音只在词首保留，重复辅音压缩为一个。 输出长度上限用于建立固定长度的搜索键，默认不截断。
#### `PhoneticCodes::SoundexEquals`（方法）

```cpp
static bool SoundexEquals(const String& first, const String& second) noexcept
```

判断两个名字的 Soundex 键是否相同。

- 参数 `first`：第一个名字。
- 参数 `second`：第二个名字。
- 返回：读音键相同返回 true；空串之间不算相同。
#### `PhoneticCodes::MetaphoneEquals`（方法）

```cpp
static bool MetaphoneEquals(const String& first, const String& second) noexcept
```

判断两个词的简化 Metaphone 键是否相同。

- 参数 `first`：第一个词。
- 参数 `second`：第二个词。
- 返回：读音键相同返回 true；空串之间不算相同。
## ASL/Text/PorterStemmer.h

#### `PorterStemmer`（类型）

```cpp
class PorterStemmer final {
```

Porter 英文词干提取器。

#### `PorterStemmer::PorterStemmer`（方法）

```cpp
PorterStemmer()
```

构造 `PorterStemmer`：按参数初始化实例。

#### `PorterStemmer::Stem`（方法）

```cpp
static std::string Stem(const std::string& word)
```

返回 word 的词干。

## ASL/Text/PunctuationStrip.h

#### `PunctuationStrip`（类型）

```cpp
class PunctuationStrip final {
```

ASCII 标点剔除工具。

#### `PunctuationStrip::PunctuationStrip`（方法）

```cpp
PunctuationStrip()
```

静态类，禁止实例化。

#### `PunctuationStrip::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

剔除文本中的 ASCII 可打印标点字符，保留字母、数字、空白与其他字节。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/QuoteAwareSplit.h

#### `QuoteAwareSplit`（类型）

```cpp
class QuoteAwareSplit final {
```

引号感知首次分割工具。

#### `QuoteAwareSplit::QuoteAwareSplit`（方法）

```cpp
QuoteAwareSplit()
```

静态类，禁止实例化。

#### `QuoteAwareSplit::Split`（方法）

```cpp
static bool Split(StringView text, char delimiter, String& left, String& right)
```

在双引号之外查找首个分隔符并将文本拆成两段。

- 参数 `text`：输入文本。
- 参数 `delimiter`：分隔字符。
- 参数 `left`：输出左段（先清空）。
- 参数 `right`：输出右段（先清空）。
- 返回：找到分隔符返回 true，引号内或不存在时返回 false。
## ASL/Text/QuoteScanKernels.h

#### `QuoteScanKernels`（类型）

```cpp
class QuoteScanKernels final {
```

引号感知扫描与去引号内核内核。

#### `QuoteScanKernels::QuoteScanKernels`（方法）

```cpp
QuoteScanKernels()
```

静态类，禁止实例化。

#### `QuoteScanKernels::FindUnquoted`（方法）

```cpp
static SizeType FindUnquoted(StringView text, char needle, bool& quoted) noexcept
```

查找不在引号内的目标字符。

- 参数 `text`：输入文本。
- 参数 `needle`：目标字符。
- 参数 `quoted`：输出结尾是否仍处于引号内。
- 返回：命中下标，未找到时返回文本长度。
#### `QuoteScanKernels::CountUnquoted`（方法）

```cpp
static SizeType CountUnquoted(StringView text, char needle) noexcept
```

统计不在引号内的目标字符数量。

- 参数 `text`：输入文本。
- 参数 `needle`：目标字符。
- 返回：命中数量。
#### `QuoteScanKernels::Unquote`（方法）

```cpp
static bool Unquote(StringView text, String& output)
```

移除首尾成对引号并还原转义字符。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：首尾引号匹配返回 true。
## ASL/Text/ReadableDuration.h

#### `ReadableDuration`（类型）

```cpp
class ReadableDuration final {
```

可读时长格式化工具内核。

#### `ReadableDuration::ReadableDuration`（方法）

```cpp
ReadableDuration()
```

静态类，禁止实例化。

#### `ReadableDuration::Format`（方法）

```cpp
static SizeType Format(UInt64 millis, String& output)
```

把毫秒格式化为由天/时/分/秒组成的紧凑文本。

- 参数 `millis`：时长毫秒数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `ReadableDuration::ParseUnit`（方法）

```cpp
static bool ParseUnit(StringView text, UInt64& millis)
```

解析类似 2d3h4m5s 的紧凑时长文本。

- 参数 `text`：输入文本。
- 参数 `millis`：输出毫秒数。
- 返回：格式合法返回 true。
## ASL/Text/ReadingTime.h

#### `ReadingTime`（类型）

```cpp
class ReadingTime final {
```

阅读时长估算工具工具。

#### `ReadingTime::ReadingTime`（方法）

```cpp
ReadingTime()
```

静态类，禁止实例化。

#### `ReadingTime::WordCount`（方法）

```cpp
static SizeType WordCount(StringView text) noexcept
```

统计文本中的单词数量。

- 参数 `text`：输入文本。
- 返回：单词数。
#### `ReadingTime::CharacterCount`（方法）

```cpp
static SizeType CharacterCount(StringView text, bool includeSpaces = true) noexcept
```

统计字符数量（可选是否计入空白）。

- 参数 `text`：输入文本。
- 参数 `includeSpaces`：是否计入空白。
- 返回：字符数。
#### `ReadingTime::EstimateMinutes`（方法）

```cpp
static UInt32 EstimateMinutes(StringView text, UInt32 wordsPerMinute = 200) noexcept
```

按词速估算阅读分钟数（向上取整）。

- 参数 `text`：输入文本。
- 参数 `wordsPerMinute`：每分钟阅读词数。
- 返回：分钟数；无词或词速为 0 返回 0。
#### `ReadingTime::Format`（方法）

```cpp
static SizeType Format(UInt32 minutes, String& output)
```

把分钟数格式化为英文文本。

- 参数 `minutes`：分钟数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `ReadingTime::WordsPerMinute`（方法）

```cpp
static UInt32 WordsPerMinute(SizeType words, UInt64 elapsedMillis) noexcept
```

按词数与耗时计算每分钟词数。

- 参数 `words`：词数。
- 参数 `elapsedMillis`：耗时毫秒数。
- 返回：每分钟词数；耗时为 0 返回 0。
## ASL/Text/RegularExpressions.h

#### `RegexOptions`（类型）

```cpp
enum class RegexOptions : UInt32 {
```

类型 `RegexOptions`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `IgnoreCase`（枚举值）

```cpp
IgnoreCase = 1u << 0
```

枚举值 `IgnoreCase`。

#### `Multiline`（枚举值）

```cpp
Multiline = 1u << 1
```

枚举值 `Multiline`。

#### `ExplicitCapture`（枚举值）

```cpp
ExplicitCapture = 1u << 2
```

枚举值 `ExplicitCapture`。

#### `Singleline`（枚举值）

```cpp
Singleline = 1u << 3
```

枚举值 `Singleline`。

#### `IgnorePatternWhitespace`（枚举值）

```cpp
IgnorePatternWhitespace = 1u << 4
```

枚举值 `IgnorePatternWhitespace`。

#### `CultureInvariant`（枚举值）

```cpp
CultureInvariant = 1u << 5
```

枚举值 `CultureInvariant`。

#### `operator`（方法）

```cpp
constexpr RegexOptions operator|(RegexOptions left, RegexOptions right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `operator`（方法）

```cpp
constexpr RegexOptions operator&(RegexOptions left, RegexOptions right) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `left`：输入参数 `left`。
- 参数 `right`：输入参数 `right`。
- 返回：操作结果。
#### `RegexOptionsExtensions`（类型）

```cpp
class RegexOptionsExtensions {
```

类型 `RegexOptionsExtensions`：职责与用法见下列公开成员。

#### `RegexOptionsExtensions::HasOption`（方法）

```cpp
static constexpr bool HasOption(RegexOptions value, RegexOptions flag) noexcept
```

判断当前对象是否具有 `HasOption` 描述的特征或成员。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `flag`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Group`（类型）

```cpp
class Group {
```

一个捕获组的一次匹配

#### `Group::Group`（方法）

```cpp
Group() noexcept : index(0) , length(InvalidIndex)
```

提供 `Group` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Group::Group`（方法）

```cpp
Group(String value, SizeType byteIndex, SizeType byteLength) : text(std::move(value)) , index(byteIndex) , length(byteLength)
```

提供 `Group` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 参数 `byteIndex`：其类型与用途由方法签名决定。
- 参数 `byteLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Group::Success`（方法）

```cpp
bool Success() const noexcept
```

提供 `Success` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Group::Index`（方法）

```cpp
SizeType Index() const noexcept
```

在原始输入中的字节偏移

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Group::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Group::Value`（方法）

```cpp
const String& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match`（类型）

```cpp
class Match {
```

一次整体匹配

#### `Match::Match`（方法）

```cpp
Match() noexcept : index(0) , length(InvalidIndex)
```

提供 `Match` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::Match`（方法）

```cpp
Match(String value, SizeType byteIndex, Collections::List<Group> capturedGroups, Collections::List<String> names) : text(std::move(value)) , index(byteIndex) , length(InvalidIndex) , groups(std::move(capturedGroups)) , groupNames(std::move(names))
```

构造 `Match`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
- 参数 `byteIndex`：输入参数 `byteIndex`。
- 参数 `capturedGroups`：输入参数 `capturedGroups`。
- 参数 `names`：输入参数 `names`。
#### `Match::Success`（方法）

```cpp
bool Success() const noexcept
```

提供 `Success` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::Index`（方法）

```cpp
SizeType Index() const noexcept
```

提供 `Index` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回 `Length` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `Match::Value`（方法）

```cpp
const String& Value() const noexcept
```

提供 `Value` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::Groups`（方法）

```cpp
const Group& Groups(SizeType groupIndex) const
```

第 groupIndex 组（0 是整体匹配）

- 参数 `groupIndex`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::GroupCount`（方法）

```cpp
SizeType GroupCount() const noexcept
```

提供 `GroupCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::Groups`（方法）

```cpp
const Group& Groups(Int32 groupIndex) const
```

Int32 重载：避免 Groups(0) 在 SizeType 与 const char* 之间产生二义性

- 参数 `groupIndex`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::Groups`（方法）

```cpp
const Group& Groups(const char* name) const
```

按名字取组；不存在抛 ArgumentException

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Match::HasGroup`（方法）

```cpp
bool HasGroup(const char* name) const noexcept
```

判断当前对象是否具有 `HasGroup` 描述的特征或成员。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `RegexOp`（类型）

```cpp
enum class RegexOp : UInt8 {
```

类型 `RegexOp`：职责与用法见下列公开成员。

#### `Char`（枚举值）

```cpp
Char,                  // a = 码点
```

枚举值 `Char`。

#### `Any`（枚举值）

```cpp
Any,                   // a = 1 表示允许换行
```

枚举值 `Any`。

#### `Class`（枚举值）

```cpp
Class,                 // a = 字符类下标
```

枚举值 `Class`。

#### `Split`（枚举值）

```cpp
Split,                 // a = 优先分支, b = 备选分支
```

枚举值 `Split`。

#### `Jump`（枚举值）

```cpp
Jump,                  // a = 目标
```

枚举值 `Jump`。

#### `Save`（枚举值）

```cpp
Save,                  // a = 捕获槽位
```

枚举值 `Save`。

#### `AssertBegin`（枚举值）

```cpp
AssertBegin,           // \A 或非多行的 ^
```

枚举值 `AssertBegin`。

#### `AssertEnd`（枚举值）

```cpp
AssertEnd,             // \z
```

枚举值 `AssertEnd`。

#### `AssertBeginLine`（枚举值）

```cpp
AssertBeginLine,       // 多行 ^
```

枚举值 `AssertBeginLine`。

#### `AssertEndLine`（枚举值）

```cpp
AssertEndLine,         // 多行 $
```

枚举值 `AssertEndLine`。

#### `AssertWordBoundary`（枚举值）

```cpp
AssertWordBoundary,    // \b
```

枚举值 `AssertWordBoundary`。

#### `AssertNotWordBoundary`（枚举值）

```cpp
AssertNotWordBoundary, // \B
```

枚举值 `AssertNotWordBoundary`。

#### `Backref`（枚举值）

```cpp
Backref,               // a = 组号
```

枚举值 `Backref`。

#### `Look`（枚举值）

```cpp
Look,                  // a = 子程序结束位置, b: bit0=否定 bit1=后视
```

枚举值 `Look`。

#### `Progress`（枚举值）

```cpp
Progress,              // a = 循环槽位, b = 回跳目标
```

枚举值 `Progress`。

#### `Match`（枚举值）

```cpp
Match                  // 成功
```

枚举值 `Match`。

#### `RegexInstruction`（类型）

```cpp
struct RegexInstruction {
```

类型 `RegexInstruction`：职责与用法见下列公开成员。

#### `RegexInstruction::code`（字段）

```cpp
RegexOp code
```

保存 `code` 的状态；类型与取值范围见声明。

#### `RegexInstruction::a`（字段）

```cpp
UInt32 a
```

保存 `a` 的状态；类型与取值范围见声明。

#### `RegexInstruction::b`（字段）

```cpp
UInt32 b
```

保存 `b` 的状态；类型与取值范围见声明。

#### `RegexRange`（类型）

```cpp
struct RegexRange {
```

类型 `RegexRange`：职责与用法见下列公开成员。

#### `RegexRange::low`（字段）

```cpp
UInt32 low
```

保存 `low` 的状态；类型与取值范围见声明。

#### `RegexRange::high`（字段）

```cpp
UInt32 high
```

保存 `high` 的状态；类型与取值范围见声明。

#### `RegexCharClass`（类型）

```cpp
struct RegexCharClass {
```

类型 `RegexCharClass`：职责与用法见下列公开成员。

#### `RegexCharClass::negated`（字段）

```cpp
bool negated
```

保存 `negated` 的状态；类型与取值范围见声明。

#### `RegexCharClass::digit`（字段）

```cpp
bool digit
```

保存 `digit` 的状态；类型与取值范围见声明。

#### `RegexCharClass::word`（字段）

```cpp
bool word
```

保存 `word` 的状态；类型与取值范围见声明。

#### `RegexCharClass::space`（字段）

```cpp
bool space
```

保存 `space` 的状态；类型与取值范围见声明。

#### `RegexCharClass::ranges`（字段）

```cpp
Collections::List<RegexRange> ranges
```

保存 `ranges` 的状态；类型与取值范围见声明。

#### `DecodeUtf8`（方法）

```cpp
inline void DecodeUtf8(const String& text, Collections::List<UInt32>& codePoints, Collections::List<SizeType>& byteOffsets)
```

UTF-8 -> 码点数组；byteOffsets 末尾多一项表示总字节数

#### `FoldCase`（方法）

```cpp
inline UInt32 FoldCase(UInt32 codePoint) noexcept
```

ASCII 大小写折叠

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsDigitCodePoint`（方法）

```cpp
inline bool IsDigitCodePoint(UInt32 codePoint) noexcept
```

判断 `IsDigitCodePoint` 描述的条件是否成立。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsWordCodePoint`（方法）

```cpp
inline bool IsWordCodePoint(UInt32 codePoint) noexcept
```

判断 `IsWordCodePoint` 描述的条件是否成立。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsSpaceCodePoint`（方法）

```cpp
inline bool IsSpaceCodePoint(UInt32 codePoint) noexcept
```

判断 `IsSpaceCodePoint` 描述的条件是否成立。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ClassContains`（方法）

```cpp
inline bool ClassContains(const RegexCharClass& charClass, UInt32 codePoint) noexcept
```

执行 `ClassContains` 定义的操作；具体语义见实现。

- 参数 `charClass`：其类型与用途由方法签名决定。
- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Regex`（类型）

```cpp
class Regex {
```

类型 `Regex`：职责与用法见下列公开成员。

#### `Regex::Regex`（方法）

```cpp
explicit Regex(const String& pattern, RegexOptions regexOptions = RegexOptions::None) : patternText(pattern) , options(regexOptions) , groupCount(1) // 0 号组代表整体匹配 , loopSlotCount(1) // 0 号槽位留给"未使用" , parseIndex(0)
```

构造 `Regex`：按参数初始化实例。

- 参数 `pattern`：输入参数 `pattern`。
- 参数 `regexOptions`：输入参数 `regexOptions`。
#### `Regex::Pattern`（方法）

```cpp
const String& Pattern() const noexcept
```

函数 `Pattern`：按参数完成对应操作。

- 返回：操作结果。
#### `Regex::Options`（方法）

```cpp
RegexOptions Options() const noexcept
```

函数 `Options`：按参数完成对应操作。

- 返回：操作结果。
#### `Regex::GroupCount`（方法）

```cpp
SizeType GroupCount() const noexcept
```

函数 `GroupCount`：按参数完成对应操作。

- 返回：操作结果。
#### `Regex::Match`（方法）

```cpp
MatchResult Match(const String& input, SizeType startAt = 0) const
```

从 startAt（字节偏移）开始找第一个匹配

- 参数 `input`：输入数据。
- 参数 `startAt`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Regex::IsMatch`（方法）

```cpp
bool IsMatch(const String& input, SizeType startAt = 0) const
```

函数 `IsMatch`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `startAt`：输入参数 `startAt`。
- 返回：操作结果。
#### `Regex::Matches`（方法）

```cpp
Collections::List<MatchResult> Matches(const String& input) const
```

全部匹配（不重叠；空匹配会强制前进一个码点）

- 参数 `input`：输入数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Regex::Replace`（方法）

```cpp
String Replace(const String& input, const String& replacement) const
```

函数 `Replace`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `replacement`：输入参数 `replacement`。
- 返回：操作结果。
#### `Regex::AppendReplacement`（方法）

```cpp
static void AppendReplacement(StringBuilder& builder, const MatchResult& match, const String& replacement)
```

展开替换串中的 $1 / ${name} / $& / $$

#### `Regex::Split`（方法）

```cpp
Collections::List<String> Split(const String& input) const
```

函数 `Split`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 返回：操作结果。
#### `Regex::IsMatch`（方法）

```cpp
static bool IsMatch(const String& input, const String& pattern, RegexOptions regexOptions = RegexOptions::None)
```

函数 `IsMatch`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `regexOptions`：输入参数 `regexOptions`。
- 返回：操作结果。
#### `Regex::Match`（方法）

```cpp
static MatchResult Match(const String& input, const String& pattern, RegexOptions regexOptions = RegexOptions::None)
```

函数 `Match`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `regexOptions`：输入参数 `regexOptions`。
- 返回：操作结果。
#### `Regex::Matches`（方法）

```cpp
static Collections::List<MatchResult> Matches(const String& input, const String& pattern, RegexOptions regexOptions = RegexOptions::None)
```

函数 `Matches`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `regexOptions`：输入参数 `regexOptions`。
- 返回：操作结果。
#### `Regex::Replace`（方法）

```cpp
static String Replace(const String& input, const String& pattern, const String& replacement, RegexOptions regexOptions = RegexOptions::None)
```

函数 `Replace`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `replacement`：输入参数 `replacement`。
- 参数 `regexOptions`：输入参数 `regexOptions`。
- 返回：操作结果。
#### `Regex::Split`（方法）

```cpp
static Collections::List<String> Split(const String& input, const String& pattern, RegexOptions regexOptions = RegexOptions::None)
```

函数 `Split`：按参数完成对应操作。

- 参数 `input`：输入参数 `input`。
- 参数 `pattern`：输入参数 `pattern`。
- 参数 `regexOptions`：输入参数 `regexOptions`。
- 返回：操作结果。
#### `Regex::Escape`（方法）

```cpp
static String Escape(const String& text)
```

把文本中的正则元字符全部转义

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Regex::Unescape`（方法）

```cpp
static String Unescape(const String& text)
```

反转义：把 "\x" 还原成 "x"

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Text/ReverseWords.h

#### `ReverseWords`（类型）

```cpp
class ReverseWords final {
```

词序反转工具。

#### `ReverseWords::ReverseWords`（方法）

```cpp
ReverseWords()
```

静态类，禁止实例化。

#### `ReverseWords::Reverse`（方法）

```cpp
static SizeType Reverse(StringView text, String& output)
```

把文本按词逆序重组。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/RunLengthEncode.h

#### `RunLengthEncode`（类型）

```cpp
class RunLengthEncode final {
```

游程长度编码工具。

#### `RunLengthEncode::RunLengthEncode`（方法）

```cpp
RunLengthEncode()
```

静态类，禁止实例化。

#### `RunLengthEncode::Encode`（方法）

```cpp
static SizeType Encode(StringView text, String& output)
```

将连续相同字节编码为“字符 + 十进制重复次数”。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/SecretMasking.h

#### `SecretMasking`（类型）

```cpp
class SecretMasking final {
```

敏感信息脱敏工具；所有入口都是静态函数，无状态且线程安全。

#### `SecretMasking::Options`（类型）

```cpp
struct Options final {
```

脱敏选项；默认开启全部类别，掩码为三个星号。

#### `SecretMasking::Options::String`（方法）

```cpp
String Mask = String("***")
```

替换敏感片段所用的掩码文本，默认 "***"。

#### `SecretMasking::Options::MaskEmail`（字段）

```cpp
bool MaskEmail = true
```

是否脱敏邮箱，默认开启。

#### `SecretMasking::Options::MaskPhone`（字段）

```cpp
bool MaskPhone = true
```

是否脱敏中国大陆手机号（1 开头、第二位 3 至 9、共 11 位数字）。

#### `SecretMasking::Options::MaskCard`（字段）

```cpp
bool MaskCard = true
```

是否脱敏 13 至 19 位银行卡号；不强制 Luhn 校验。

#### `SecretMasking::Options::MaskBearerToken`（字段）

```cpp
bool MaskBearerToken = true
```

是否脱敏 Bearer 与 token 形式的凭据，默认开启。

#### `SecretMasking::Apply`（方法）

```cpp
static String Apply(StringView text, const Options& options)
```

对整段文本应用脱敏，返回新字符串，不修改入参。

- 参数 `text`：输入文本。
- 参数 `options`：脱敏选项；省略时全部类别开启、掩码为三个星号。
- 返回：脱敏后的字符串；空串或无命中时内容与原串一致。
#### `SecretMasking::MaskEmail`（方法）

```cpp
static String MaskEmail(StringView email, StringView mask = StringView("***"))
```

单独脱敏一个邮箱地址：保留本地部分首字符与完整域名。

- 参数 `email`：邮箱地址。
- 参数 `mask`：替换本地部分其余字符的掩码，默认 "***"。
- 返回：脱敏后的邮箱；不构成合法邮箱时原样返回。
#### `Apply`（方法）

```cpp
inline String SecretMasking::Apply(StringView text, const Options& options = {})
```

对整段文本应用脱敏，返回新字符串，不修改入参。

- 参数 `text`：输入文本。
- 参数 `options`：脱敏选项；省略时全部类别开启、掩码为三个星号。
- 返回：脱敏后的字符串；空串或无命中时内容与原串一致。
- 说明：默认实参置于类外定义：嵌套聚合类的默认成员初始化器不能在该类体作用域内被默认实参求值。
## ASL/Text/SentenceCase.h

#### `SentenceCase`（类型）

```cpp
class SentenceCase final {
```

英文句首大写转换。

#### `SentenceCase::SentenceCase`（方法）

```cpp
SentenceCase()
```

静态类，禁止实例化。

#### `SentenceCase::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

把每个句子首个 ASCII 字母转为大写。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/Slugify.h

#### `SlugifyOptions`（类型）

```cpp
struct SlugifyOptions final {
```

slug 生成选项；默认值等价于"小写、连字符分隔、转写拉丁扩展字母、最多 80 字符"。

#### `SlugifyOptions::Separator`（字段）

```cpp
char Separator = '-'
```

分隔符；为 '\0' 时按 '-' 处理（避免把 NUL 写进字符串正文）。

#### `SlugifyOptions::Lowercase`（字段）

```cpp
bool Lowercase = true
```

是否把 ASCII 大写字母转为小写；只影响 ASCII，不影响分隔符。

#### `SlugifyOptions::Transliterate`（字段）

```cpp
bool Transliterate = true
```

是否把拉丁扩展字母转写为 ASCII（à→a、ß→ss、æ→ae ...）。

#### `SlugifyOptions::MaxLength`（字段）

```cpp
SizeType MaxLength = 80
```

最大长度（字节数，输出恒为 ASCII 故等于字符数）；0 表示不限。

#### `SlugifyOptions::StripDiacritics`（字段）

```cpp
bool StripDiacritics = true
```

是否剥离变音符号（é→e、ü→u 等）。

- 说明：与 `Transliterate` 合并语义：两者共用同一张转写表， 任一为 true 即启用查表，二者都为 false 时非 ASCII 字母一律丢弃。 分开保留两个开关是为了让调用方的意图可读，行为上没有差异。
#### `Slugify`（类型）

```cpp
class Slugify final {
```

ASCII slug 生成器；全部为静态函数，无状态且线程安全。

## ASL/Text/SlugifySuite.h

#### `SlugifySuite`（类型）

```cpp
class SlugifySuite final {
```

URL 短横线标识与反转工具。

#### `SlugifySuite::SlugifySuite`（方法）

```cpp
SlugifySuite()
```

静态类，禁止实例化。

#### `SlugifySuite::Slugify`（方法）

```cpp
static SizeType Slugify(StringView text, String& output)
```

生成小写字母数字短横线 slug。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `SlugifySuite::IsSlug`（方法）

```cpp
static bool IsSlug(StringView text) noexcept
```

判断是否为合法 slug。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
#### `SlugifySuite::TitleFromSlug`（方法）

```cpp
static SizeType TitleFromSlug(StringView slug, String& output)
```

把 slug 转为首字母大写标题。

- 参数 `slug`：输入 slug。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/SnakeToCamel.h

#### `SnakeToCamel`（类型）

```cpp
class SnakeToCamel final {
```

下划线命名转驼峰命名工具。

#### `SnakeToCamel::SnakeToCamel`（方法）

```cpp
SnakeToCamel()
```

静态类，禁止实例化。

#### `SnakeToCamel::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output, bool upperFirst = false)
```

将下划线分词标识符转换为小驼峰或大驼峰命名。

- 参数 `text`：输入标识符。
- 参数 `output`：输出字符串（先清空）。
- 参数 `upperFirst`：为 true 时首字母大写。
- 返回：输出字节数。
## ASL/Text/SpaceCollapseScan.h

#### `SpaceCollapseScan`（类型）

```cpp
class SpaceCollapseScan final {
```

把连续空白折叠为单个空格（就地）。

- 说明：读写下标分离，单遍扫描即可完成；不分配内存， 折叠结果始终不长于输入，因此可以直接写回原缓冲。
#### `SpaceCollapseScan::SpaceCollapseScan`（方法）

```cpp
SpaceCollapseScan()
```

静态类，禁止实例化。

#### `SpaceCollapseScan::Collapse`（方法）

```cpp
static SizeType Collapse(char* data, SizeType length, bool trimEnds) noexcept
```

就地折叠空白，返回新长度。

- 参数 `data`：字符缓冲。
- 参数 `length`：字节数。
- 参数 `trimEnds`：是否同时去掉首尾空白。
- 返回：折叠后的长度。
#### `SpaceCollapseScan::CollapsedLength`（方法）

```cpp
static SizeType CollapsedLength(const char* data, SizeType length, bool trimEnds) noexcept
```

统计折叠后需要的字节数（不修改输入）。

- 参数 `data`：字符缓冲。
- 参数 `length`：字节数。
- 参数 `trimEnds`：是否去掉首尾空白。
- 返回：折叠后的长度。
## ASL/Text/SpaceTokenSplit.h

#### `SpaceTokenSplit`（类型）

```cpp
class SpaceTokenSplit final {
```

按空格切分与归一化词元。

#### `SpaceTokenSplit::SpaceTokenSplit`（方法）

```cpp
SpaceTokenSplit()
```

静态类，禁止实例化。

#### `SpaceTokenSplit::Split`（方法）

```cpp
static Collections::List<StringView> Split(StringView text) noexcept
```

按分隔符切分并返回非空词元视图列表（零拷贝）。

- 参数 `text`：输入文本。
- 返回：词元视图列表。
#### `SpaceTokenSplit::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计按分隔符切分后的非空词元个数。

- 参数 `text`：输入文本。
- 返回：词元个数。
#### `SpaceTokenSplit::First`（方法）

```cpp
static StringView First(StringView text) noexcept
```

取首个非空词元；没有时返回空视图。

- 参数 `text`：输入文本。
- 返回：首个词元视图。
#### `SpaceTokenSplit::Longest`（方法）

```cpp
static StringView Longest(StringView text) noexcept
```

取最长的非空词元；长度相同时取最早出现者。

- 参数 `text`：输入文本。
- 返回：最长词元视图。
#### `SpaceTokenSplit::Normalize`（方法）

```cpp
static String Normalize(StringView text, char joiner) noexcept
```

把词元用指定连接符重新拼接。

- 参数 `text`：输入文本。
- 参数 `joiner`：连接字符。
- 返回：拼接后的新字符串。
## ASL/Text/SqlLikeMatch.h

#### `SqlLikeMatch`（类型）

```cpp
class SqlLikeMatch final {
```

SQL LIKE 模式匹配工具内核。

#### `SqlLikeMatch::SqlLikeMatch`（方法）

```cpp
SqlLikeMatch()
```

静态类，禁止实例化。

#### `SqlLikeMatch::Match`（方法）

```cpp
static bool Match(StringView pattern, StringView text, char escape = '\\') noexcept
```

匹配 %（任意串）与 _（单字符）模式，支持转义。

- 参数 `pattern`：LIKE 模式。
- 参数 `text`：待匹配文本。
- 参数 `escape`：转义字符。
- 返回：匹配返回 true。
## ASL/Text/StringAlgorithms.h

#### `BasicStringAlgorithms`（类型）

```cpp
class BasicStringAlgorithms {
```

类型 `BasicStringAlgorithms`：职责与用法见下列公开成员。

#### `BasicStringAlgorithms::View`（别名）

```cpp
using View = BasicStringView<CharT, Traits>
```

别名 `View`：等价于声明中的目标类型。

#### `BasicStringAlgorithms::Text`（别名）

```cpp
using Text = BasicString<CharT, Traits>
```

别名 `Text`：等价于声明中的目标类型。

#### `BasicStringAlgorithms::ViewList`（别名）

```cpp
using ViewList = Collections::List<View>
```

别名 `ViewList`：等价于声明中的目标类型。

#### `BasicStringAlgorithms::BasicStringAlgorithms`（方法）

```cpp
BasicStringAlgorithms()
```

提供 `BasicStringAlgorithms` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::Fold`（方法）

```cpp
static CharT Fold(CharT value) noexcept
```

ASCII 大小写折叠。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::ToUpperCopy`（方法）

```cpp
static Text ToUpperCopy(View text)
```

返回转大写后的副本（boost::to_upper_copy）。

- 参数 `text`：输入视图。
- 返回：新字符串。
#### `BasicStringAlgorithms::ToLowerCopy`（方法）

```cpp
static Text ToLowerCopy(View text)
```

返回转小写后的副本（boost::to_lower_copy）。

- 参数 `text`：输入视图。
- 返回：新字符串。
#### `BasicStringAlgorithms::ToUpper`（方法）

```cpp
static void ToUpper(Text& text) noexcept
```

原地转大写（boost::to_upper）。

- 参数 `text`：可变字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::ToLower`（方法）

```cpp
static void ToLower(Text& text) noexcept
```

原地转小写（boost::to_lower）。

- 参数 `text`：可变字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::TrimCopy`（方法）

```cpp
static View TrimCopy(View text) noexcept
```

去掉首尾空白（boost::trim_copy 的零拷贝版本）。

- 参数 `text`：输入视图。
- 返回：裁剪后的视图。
#### `BasicStringAlgorithms::TrimLeftCopy`（方法）

```cpp
static View TrimLeftCopy(View text) noexcept
```

去掉首部空白。

- 参数 `text`：输入视图。
- 返回：裁剪后的视图。
#### `BasicStringAlgorithms::TrimRightCopy`（方法）

```cpp
static View TrimRightCopy(View text) noexcept
```

去掉尾部空白。

- 参数 `text`：输入视图。
- 返回：裁剪后的视图。
#### `BasicStringAlgorithms::StartsWith`（方法）

```cpp
static bool StartsWith(View text, View prefix) noexcept
```

是否以 prefix 开头（boost::starts_with）。

- 参数 `text`：输入视图。
- 参数 `prefix`：前缀。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::EndsWith`（方法）

```cpp
static bool EndsWith(View text, View suffix) noexcept
```

是否以 suffix 结尾（boost::ends_with）。

- 参数 `text`：输入视图。
- 参数 `suffix`：后缀。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::Contains`（方法）

```cpp
static bool Contains(View text, View pattern) noexcept
```

是否包含子串（boost::contains）。

- 参数 `text`：输入视图。
- 参数 `pattern`：子串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::Contains`（方法）

```cpp
static bool Contains(View text, CharT value) noexcept
```

是否包含字符。

- 参数 `text`：输入视图。
- 参数 `value`：字符。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::Equals`（方法）

```cpp
static bool Equals(View left, View right) noexcept
```

序数相等比较（boost::equals）。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::IEquals`（方法）

```cpp
static bool IEquals(View left, View right) noexcept
```

忽略大小写的序数相等比较（boost::iequals）。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::IStartsWith`（方法）

```cpp
static bool IStartsWith(View text, View prefix) noexcept
```

忽略大小写的前缀判断。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `prefix`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::IEndsWith`（方法）

```cpp
static bool IEndsWith(View text, View suffix) noexcept
```

忽略大小写的后缀判断。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `suffix`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::IContains`（方法）

```cpp
static bool IContains(View text, View pattern) noexcept
```

忽略大小写的子串查找（boost::icontains）。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `pattern`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::LexicographicalCompare`（方法）

```cpp
static int LexicographicalCompare(View left, View right, bool ignoreCase = false) noexcept
```

字典序比较（可选择忽略大小写）。

- 参数 `left`：其类型与用途由方法签名决定。
- 参数 `right`：其类型与用途由方法签名决定。
- 参数 `ignoreCase`：是否折叠大小写。
- 返回：负数 / 0 / 正数。
#### `BasicStringAlgorithms::IsAnyOf`（方法）

```cpp
static bool IsAnyOf(CharT value, View set) noexcept
```

字符是否属于给定集合（boost::is_any_of）。

- 参数 `value`：待判断字符。
- 参数 `set`：候选字符集合。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `BasicStringAlgorithms::ReplaceAt`（方法）

```cpp
static Text ReplaceAt(View text, SizeType position, SizeType eraseLength, View replacement)
```

把 [position, position+eraseLength) 替换成 replacement。

- 参数 `text`：输入视图。
- 参数 `position`：替换起点。
- 参数 `eraseLength`：删除长度。
- 参数 `replacement`：替换文本。
- 返回：新字符串。
#### `BasicStringAlgorithms::ReplaceFirstCopy`（方法）

```cpp
static Text ReplaceFirstCopy(View text, View search, View replacement)
```

替换首个匹配（boost::replace_first_copy）。

- 参数 `text`：输入视图。
- 参数 `search`：待替换子串。
- 参数 `replacement`：替换文本。
- 返回：新字符串。
#### `BasicStringAlgorithms::ReplaceLastCopy`（方法）

```cpp
static Text ReplaceLastCopy(View text, View search, View replacement)
```

替换最后一个匹配（boost::replace_last_copy）。

- 参数 `text`：输入视图。
- 参数 `search`：待替换子串。
- 参数 `replacement`：替换文本。
- 返回：新字符串。
#### `BasicStringAlgorithms::ReplaceAllCopy`（方法）

```cpp
static Text ReplaceAllCopy(View text, View search, View replacement)
```

替换全部非重叠匹配（boost::replace_all_copy）。

- 参数 `text`：输入视图。
- 参数 `search`：待替换子串。
- 参数 `replacement`：替换文本。
- 返回：新字符串。
#### `BasicStringAlgorithms::EraseAllCopy`（方法）

```cpp
static Text EraseAllCopy(View text, View search)
```

删除全部匹配（boost::erase_all_copy）。

- 参数 `text`：输入视图。
- 参数 `search`：待删除子串。
- 返回：新字符串。
#### `BasicStringAlgorithms::EraseFirstCopy`（方法）

```cpp
static Text EraseFirstCopy(View text, View search)
```

删除首个匹配（boost::erase_first_copy）。

- 参数 `text`：输入视图。
- 参数 `search`：待删除子串。
- 返回：新字符串。
#### `BasicStringAlgorithms::EraseLastCopy`（方法）

```cpp
static Text EraseLastCopy(View text, View search)
```

删除最后一个匹配（boost::erase_last_copy）。

- 参数 `text`：输入视图。
- 参数 `search`：待删除子串。
- 返回：新字符串。
#### `BasicStringAlgorithms::Split`（方法）

```cpp
static ViewList Split(View text, View separators, bool tokenCompress = false)
```

按分隔符集合切分（boost::split），返回零拷贝子视图。

- 参数 `text`：输入视图。
- 参数 `separators`：分隔符集合。
- 参数 `tokenCompress`：true 时把连续分隔符当作一个。
- 返回：分段视图列表。
#### `BasicStringAlgorithms::Split`（方法）

```cpp
static ViewList Split(View text, CharT separator, bool tokenCompress = false)
```

按单个字符切分。

- 参数 `text`：输入视图。
- 参数 `separator`：分隔符。
- 参数 `tokenCompress`：true 时把连续分隔符当作一个。
- 返回：分段视图列表。
- 说明：单字符是最常见的切分形式（CSV、路径、行），这里不委托给分隔符集合 版本：那个版本每字节都要调一次 IsAnyOf + 长度检查。改为用 Traits::Find 直接找下一个分隔符，2MB/20 万段实测快约 2.5 倍。 空段语义与集合版本完全一致：连续分隔符产生空段（除非压缩）。
#### `BasicStringAlgorithms::Join`（方法）

```cpp
static Text Join(View separator, const ViewList& parts)
```

用分隔符把分段视图拼成新串（boost::join）。

- 参数 `separator`：分隔符。
- 参数 `parts`：分段视图列表。
- 返回：拼接结果。
#### `BasicStringAlgorithms::Join`（方法）

```cpp
static Text Join(View separator, Collections::Span<const View> parts)
```

用分隔符把分段视图拼成新串（Span 版）。

- 参数 `separator`：分隔符。
- 参数 `parts`：分段视图。
- 返回：拼接结果。
#### `BasicStringAlgorithms::FindAll`（方法）

```cpp
static ViewList FindAll(View text, View pattern)
```

找出全部非重叠匹配（boost::find_all），返回零拷贝子视图。

- 参数 `text`：输入视图。
- 参数 `pattern`：待查找子串。
- 返回：匹配视图列表。
#### `StringAlgorithms`（别名）

```cpp
using StringAlgorithms = BasicStringAlgorithms<char>
```

char（U8String）版本的门面。

#### `WideStringAlgorithms`（别名）

```cpp
using WideStringAlgorithms = BasicStringAlgorithms<wchar_t>
```

wchar_t 版本的门面。

#### `Char16StringAlgorithms`（别名）

```cpp
using Char16StringAlgorithms = BasicStringAlgorithms<char16_t>
```

char16_t 版本的门面。

#### `Char32StringAlgorithms`（别名）

```cpp
using Char32StringAlgorithms = BasicStringAlgorithms<char32_t>
```

char32_t 版本的门面。

## ASL/Text/StringFormat.h

#### `NumericSpec`（类型）

```cpp
struct NumericSpec {
```

一个数值格式说明符：格式字符 + 精度。

#### `NumericSpec::code`（字段）

```cpp
char code = '\0'; ///< 格式字符（D/X/F/N/E/G/P），0 表示未指定
```

字段 `code`：保存所属类型的状态。

#### `NumericSpec::precision`（字段）

```cpp
int precision = -1; ///< 小数位 / 最少位数，-1 表示未指定
```

字段 `precision`：保存所属类型的状态。

#### `Slot`（类型）

```cpp
struct Slot {
```

单个参数在占位符里携带的全部信息。

#### `Slot::hasAlignment`（字段）

```cpp
bool hasAlignment = false
```

字段 `hasAlignment`：保存所属类型的状态。

#### `Slot::alignment`（字段）

```cpp
int alignment = 0; ///< 正数右对齐、负数左对齐（与 .NET 一致）
```

字段 `alignment`：保存所属类型的状态。

#### `Slot::numeric`（字段）

```cpp
NumericSpec numeric
```

字段 `numeric`：保存所属类型的状态。

#### `IsAsciiDigit`（方法）

```cpp
inline bool IsAsciiDigit(char value) noexcept
```

判断是否是 ASCII 数字（不用 <cctype>，避免 locale 依赖）。

#### `AppendAscii`（方法）

```cpp
inline void AppendAscii(BasicStringBuilder<CharT, Traits>& builder, const char* text, SizeType length)
```

把一段 ASCII 追加到构建器（字符类型可能不是 char）。

- 说明：CharT 就是 char 时直接整段追加（一次容量检查 + memcpy）； 只有宽字符才需要逐元素转换。
#### `AppendAsciiRepeated`（方法）

```cpp
inline void AppendAsciiRepeated(BasicStringBuilder<CharT, Traits>& builder, char value, SizeType count)
```

追加 count 个相同 ASCII 字符。 逐字符 `Append` 每次都要做一次容量检查与分支；这里先铺一块 32 字符的模板，再整段 `Append`，对齐填充与补零都走这条路径。

#### `AppendUnsigned`（方法）

```cpp
inline void AppendUnsigned(BasicStringBuilder<CharT, Traits>& builder, UInt64 value, unsigned radix, bool upperCase, int minDigits)
```

把无符号整数按指定进制追加，可选补零到最少位数。

#### `AppendWithExponent`（方法）

```cpp
inline void AppendWithExponent(BasicStringBuilder<CharT, Traits>& builder, const char* text, SizeType length, bool upperCase, int minExponentDigits)
```

追加一段可能含指数的 ASCII 数字，并把指数改写成 .NET 的样子： 大写 E、指数至少 minExponentDigits 位（to_chars 只保证 2 位）。

#### `AppendGroupedFixed`（方法）

```cpp
inline void AppendGroupedFixed(BasicStringBuilder<CharT, Traits>& builder, const char* text, SizeType length)
```

追加定点数字并在整数部分插入千位分隔（N / P 共用）。

#### `DecimalDigits`（方法）

```cpp
inline SizeType DecimalDigits(UInt64 value, char* digits) noexcept
```

无符号整数 → 十进制数字串（无符号、无补零），返回位数。

#### `RenderFixed`（方法）

```cpp
inline SizeType RenderFixed(char* out, bool negative, const char* digits, SizeType count, int pointPos) noexcept
```

定点渲染： 的小数点位于第 位数字之后（<=0 表示前导零、>=count 表示尾部补零）。 写出含符号的文本，返回长度。

#### `RenderScientific`（方法）

```cpp
inline SizeType RenderScientific(char* out, bool negative, const char* digits, SizeType count, int exponent, bool upperCase, int minExponentDigits) noexcept
```

科学计数法渲染：`[-]d[.ddd]E±ddd`，指数至少 位（.NET 的 E 是 3 位、G/默认是 2 位）。

#### `RoundDigitsHalfUp`（方法）

```cpp
inline bool RoundDigitsHalfUp(char* digits, SizeType& count, SizeType significant) noexcept
```

四舍五入到 位有效数字，**半值远离零**。 这是 .NET 整数格式的舍入方向；浮点走 `std::to_chars` 的半偶舍入， 两者确实不同（1250.ToString("G2") 是 1.3E+03，2.5.ToString("G1") 是 2）。

- 返回：是否因为全是 9 而进位多出一位（调用方需把指数加 1）。
#### `StripTrailingZeros`（方法）

```cpp
inline void StripTrailingZeros(const char* digits, SizeType& count) noexcept
```

去掉数字串尾部的 0（至少保留一位）。

#### `ShiftDecimalPointRight`（方法）

```cpp
inline void ShiftDecimalPointRight(char* text, SizeType length, SizeType places) noexcept
```

把定点文本的小数点向右移 位（就地，长度不变）。 P 格式的 ×100 靠它完成：`value * 100.0` 会二次舍入，1e307 以上还会溢出成 inf。

#### `NormalizeFixedText`（方法）

```cpp
inline SizeType NormalizeFixedText(char* text, SizeType length) noexcept
```

去掉定点文本整数部分的前导 0（至少保留一位），返回新长度。

#### `RenderFixedSafe`（方法）

```cpp
inline SizeType RenderFixedSafe(char* buffer, SizeType capacity, Float value, int precision, bool& usedScientific) noexcept
```

定点渲染到 ，返回长度。 `std::to_chars` 的定点形式会把数值整段铺开：double 最多 309 位整数 + 100 位小数，512 字节够用；但 long double（x86 80 位扩展精度）的指数能到 4932，缓冲区装不下。这种情况下**退化成科学计数法**——格式不同，但绝不越界写。

#### `AppendInteger`（方法）

```cpp
inline void AppendInteger(BasicStringBuilder<CharT, Traits>& builder, Integer value, const NumericSpec& spec)
```

整数格式化（D / X / N / F / E / G / P 与默认）。

#### `AppendFloating`（方法）

```cpp
inline void AppendFloating(BasicStringBuilder<CharT, Traits>& builder, Float value, const NumericSpec& spec)
```

浮点格式化（F / N / E / G / P / R 与最短往返默认）。

#### `ParseNumericSpec`（方法）

```cpp
inline void ParseNumericSpec(BasicStringView<CharT, Traits> text, NumericSpec& spec) noexcept
```

解析 `:...` 之后的格式文本（只认单个字母 + 可选数字）。

#### `AppendValue`（方法）

```cpp
inline void AppendValue(BasicStringBuilder<CharT, Traits>& builder, const Value& value, const NumericSpec& spec)
```

任意值 → 文本（按类型分流）。

#### `AppendIndexed`（方法）

```cpp
inline void AppendIndexed(BasicStringBuilder<CharT, Traits>& builder, SizeType wanted, const Tuple& values, const NumericSpec& spec)
```

按下标取参数并格式化（编译期递归展开）。

#### `AppendSlot`（方法）

```cpp
inline void AppendSlot(BasicStringBuilder<CharT, Traits>& builder, SizeType index, const Tuple& values, const Slot& slot)
```

带对齐的单槽输出。

#### `AppendComposite`（方法）

```cpp
inline void AppendComposite(BasicStringBuilder<CharT, Traits>& builder, BasicStringView<CharT, Traits> format, const Args&... args)
```

复合格式串的解释器。

#### `Format`（方法）

```cpp
BasicString<CharT, Traits> BasicString<CharT, Traits>::Format(ViewType format, const Args&... args)
```

函数 `Format`：按参数完成对应操作。

- 参数 `format`：输入参数 `format`。
- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
#### `AppendFormat`（方法）

```cpp
BasicStringBuilder<CharT, Traits>& BasicStringBuilder<CharT, Traits>::AppendFormat( ViewType format, const Args&... args)
```

函数 `AppendFormat`：按参数完成对应操作。

- 参数 `format`：输入参数 `format`。
- 参数 `args`：输入参数 `args`。
- 返回：操作结果。
## ASL/Text/StringSimilarity.h

#### `StringSimilarity`（类型）

```cpp
class StringSimilarity final {
```

字符串编辑距离与相似系数算法集合。全部按字节比较（见文件头「字节语义」）。

- 说明：无状态工具类：禁止构造，所有成员均可用 `StringSimilarity::Levenshtein(a, b)` 直接调用。
#### `StringSimilarity::StringSimilarity`（方法）

```cpp
StringSimilarity()
```

提供 `StringSimilarity` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `StringSimilarity::InlineDpCapacity`（字段）

```cpp
static constexpr SizeType InlineDpCapacity = 64
```

DP 滚动行的内联容量：覆盖姓名/单词/短句的绝大多数长度。

- 说明：编辑距离族（Levenshtein / Damerau / LCS / 码点级 / 字素簇级）都用「滚动行」 把空间压到 O(min(m,n))。这些行的长度就是较短串的长度，而短串去重、拼写纠错、 联系人匹配等主力场景几乎总在 64 以内；把行缓冲放在栈上可以完全省掉每次调用的 堆分配。超过 64 时 SmallVector 自动退回堆，长串行为与之前一致。 实测 len=4 的 200000 次调用 12.10 ms → 4.07 ms（2.98x）。
#### `StringSimilarity::Levenshtein`（方法）

```cpp
static SizeType Levenshtein(StringView a, StringView b)
```

Levenshtein 编辑距离：插入 / 删除 / 替换的单次代价均为 1（Levenshtein 1966）。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：把 变成 所需的最少操作数。
- 说明：经典动态规划 `d[i][j] = min(d[i-1][j] + 1, d[i][j-1] + 1, d[i-1][j-1] + (a[i-1] != b[j-1]))`。 只保留相邻两行即可推出下一行，因此空间压到 O(min(m,n))： 把较短串放在「列」方向，滚动数组长度就等于短串长度，长串再长也不涨内存， 这对比较「一整个文件 vs 一个短查询」的场景差别很大。 时间复杂度 O(m*n)，空间复杂度 O(min(m,n))。
#### `StringSimilarity::DecodeCodepoints`（方法）

```cpp
static void DecodeCodepoints(StringView text, std::vector<UInt32>& output)
```

解码 UTF-8 为 Unicode 码点序列。

- 参数 `text`：UTF-8 字节串。
- 参数 `output`：输出码点数组（追加；调用前可自行 Clear）。
- 说明：解码复用 `CharWidth::DecodeUtf8`：拒绝 overlong / 代理区 / 超出 Unicode 上限的编码；非法序列以 U+FFFD 计**一个** 码点并只前进 1 字节——这意味着「单个坏字节」与「标准替换字符 EF BF BD」在码点级比较中等价，符合容错比较的直觉。
#### `StringSimilarity::CodepointCount`（方法）

```cpp
static SizeType CodepointCount(StringView text)
```

码点数量（合法 UTF-8 序列按码点计，非法序列按 U+FFFD 计）。

- 参数 `text`：UTF-8 字节串。
- 返回：码点数。
#### `StringSimilarity::LevenshteinCodepoints`（方法）

```cpp
static SizeType LevenshteinCodepoints(StringView a, StringView b)
```

Levenshtein 编辑距离的 **Unicode 码点级**变体：多字节字符（CJK、 带变音符的拉丁字母、emoji）按一个"字符"计，而不是按 UTF-8 字节计。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：码点级编辑距离。
- 说明：与按字节的 `Levenshtein` 的差异："héllo" vs "hello" 字节距离是 2（é 占 2 字节），码点距离是 1（é 是一个码点）—— 用户感知的"错了一个字符"应当报告 1。先解码成码点数组再跑同一套 滚动数组 DP，复杂度 O(m*n)（m、n 为码点数），空间 O(min(m,n))。 组合字符（NFD 的 combining accent）按独立码点计——需要 NFC 归一 后比较的场景应先归一化再调用（本库不做 Unicode 归一化）。
#### `StringSimilarity::LevenshteinGraphemes`（方法）

```cpp
static SizeType LevenshteinGraphemes(StringView a, StringView b)
```

Levenshtein 编辑距离的**字素簇级**变体：用户感知的一个"字符" （含 emoji ZWJ 组合、NFD 组合序列、地区旗标对）按一个元素计。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：字素簇级编辑距离。
- 说明：三层语义的关系："👨‍👩‍👦"（家庭 emoji）按字节 12 字节、按码点 5 个、按字素簇 **1 个**——用户眼里它是"一个字符"。切分复用 `GraphemeClusters::Segment`（Unicode UAX #29 规则）， 每个簇的码点子序列映射为元素 id（相同子序列共享同一 id）， 再跑滚动数组 DP。复杂度 O(gm*gn)（g 为簇数），空间 O(min(gm,gn))。
#### `StringSimilarity::JaroGraphemes`（方法）

```cpp
static Float64 JaroGraphemes(StringView a, StringView b)
```

Jaro 相似度的**字素簇级**变体：元素是用户感知的一个"字符" （UAX #29 簇：emoji ZWJ 组合、NFD 组合序列、地区旗标对等）。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：[0,1] 区间内的相似度；两串都空 → 1.0，仅一侧空 → 0.0。
- 说明：码点版把家庭 emoji 拆成 5 个独立码点，簇与簇之间隔着 3 个 ZWJ—— 匹配窗口与换位统计全被非字符码点扭曲；簇级版把整个组合序列当 一个元素，"👨‍👩‍👧‍👦" 与另一个家庭 emoji 的比较才是 用户感知的"完全相同/完全不同"。簇经共享 id 表映射后走与 码点版同一个 `JaroFromElements` 核心。
#### `StringSimilarity::JaroWinklerGraphemes`（方法）

```cpp
static Float64 JaroWinklerGraphemes(StringView a, StringView b, Float64 prefixScale = 0.1, SizeType maxPrefix = 4)
```

Jaro-Winkler 相似度的字素簇级变体：前缀奖励按**簇**计数。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 参数 `prefixScale`：前缀奖励系数 p，经典取值 0.1。
- 参数 `maxPrefix`：参与奖励的最大前缀长度，经典取值 4。
- 返回：[0,1] 区间内的相似度。
- 说明：前缀相等判定基于簇（同一组合序列才算相等）："👨‍👩‍👧‍👦ab" 与 "👨‍👩‍👧‍👦ac" 的共同前缀是 2 个簇（emoji 与 'a'）， 码点版只会数出 emoji 的第一个码点。0.7 门槛与 maxPrefix=4 上限同字节版/码点版。
#### `StringSimilarity::DiceCoefficientGraphemes`（方法）

```cpp
static Float64 DiceCoefficientGraphemes(StringView a, StringView b, SizeType gramSize = 2)
```

Dice 系数的**字素簇级**变体：n-gram 按**簇**切分（组合序列 不会被从中间拆开）。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 参数 `gramSize`：n-gram 长度（≥1）。
- 返回：[0,1] 区间内的重叠度。
- 说明：码点版对 "👨‍👩‍👧‍👦ab" 的二元 gram 会把 ZWJ 与相邻 码点拼成无意义的组合；簇级版的 gram 是完整的用户感知字符序列。 语义与码点版一致：gram 集合取多重交集，Dice = 2·交集/(lenA+lenB)。
#### `StringSimilarity::DamerauLevenshtein`（方法）

```cpp
static SizeType DamerauLevenshtein(StringView a, StringView b)
```

Damerau-Levenshtein 距离的 OSA（optimal string alignment）变体： 在插入 / 删除 / 替换之外，额外允许「相邻两字节互换」，代价为 1。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：受限编辑距离。
- 说明：与完整 Damerau-Levenshtein 的区别：OSA 不允许「同一段子串被编辑两次」。 例如 "CA" → "ABC"：完整算法给出 2（先换位成 "AC"，再插入 'B'）， 但换位之后再插入已经触碰了同一段子串，OSA 会禁止这条路径而给出 3。 选择 OSA 是因为它只需常数行的滚动数组，能做到 O(min(m,n)) 空间； 完整算法的 last-seen 表实现更繁琐，且对拼写纠错的实际收益很小。 时间复杂度 O(m*n)，空间复杂度 O(min(m,n))（需要保留前两行以支持换位）。
#### `StringSimilarity::Hamming`（方法）

```cpp
static SizeType Hamming(StringView a, StringView b)
```

Hamming 距离：仅统计对应位置上不同字节的个数。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：不同字节的个数。
- 说明：Hamming 距离只对等长序列有定义（编码理论里的定长码字、DNA 等长片段）。 长度不等时「哪个位置对齐」本身就没有答案，与其返回一个会被误读的数字， 不如让调用方显式处理：需要容忍长度差异请改用 Levenshtein。 时间复杂度 O(min(m,n))，空间复杂度 O(1)。
- 异常 `ArgumentException`：两个视图长度不等时抛出。
#### `StringSimilarity::LongestCommonSubsequence`（方法）

```cpp
static SizeType LongestCommonSubsequence(StringView a, StringView b)
```

最长公共子序列（LCS）的长度。与 Levenshtein 互补： `LCS = (m + n - InsertDeleteDistance) / 2`，本题只暴露长度本身。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：最长公共子序列的字节长度。
- 说明：动态规划 `l[i][j] = a[i-1] == b[j-1] ? l[i-1][j-1] + 1 : max(l[i-1][j], l[i][j-1])`， 同样只依赖上一行，滚动数组压到 O(min(m,n))。 用途：diff 的「相同部分」度量、抄袭检测的连续片段长度、以及由 `m + n - 2*LCS` 反推只含插入/删除的编辑距离。 时间复杂度 O(m*n)，空间复杂度 O(min(m,n))。
#### `StringSimilarity::Jaro`（方法）

```cpp
static Float64 Jaro(StringView a, StringView b)
```

Jaro 相似度（Jaro 1989）：统计「匹配窗口内」的匹配字节数与换位次数。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：[0,1] 区间内的相似度；两串都为空时为 1，仅一侧为空时为 0。
- 说明：匹配窗口 `w = max(0, floor(max(m,n)/2) - 1)`：位置 i 的字节只能在 b 的 [i-w, i+w] 内寻找匹配，这样允许「局部错位」而不像 Hamming 那样 逐位对齐。匹配后再按顺序比较两边的匹配序列，错位对数除以 2 即换位数 t （一对互换的字节会在两个方向各被计一次）。最终 `(m/|a| + m/|b| + (m - t/2)/m) / 3`，三项分别衡量 「a 被覆盖的比例」「b 被覆盖的比例」「匹配的顺序一致性」。 选择 Jaro 而不是纯编辑距离：它对换位、以及长度差异大的短串更宽容， 适合人名 / 地址这类「顺序可能颠倒」的记录匹配。 时间复杂度最坏 O(m*n)（窗口受限时约 O(m*w)），空间复杂度 O(m+n)。
#### `StringSimilarity::JaroCodepoints`（方法）

```cpp
static Float64 JaroCodepoints(StringView a, StringView b)
```

Jaro 相似度的 **Unicode 码点级**变体（第 58 轮码点化工作的延续）。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：Jaro 相似度。
- 说明：字节版对多字节 UTF-8 的匹配窗口和换位统计都被字节边界扭曲； 码点版把多字节字符当一个"元素"。两串都空 → 1.0；仅一侧空 → 0.0。
#### `StringSimilarity::JaroWinklerCodepoints`（方法）

```cpp
static Float64 JaroWinklerCodepoints(StringView a, StringView b, Float64 prefixScale = 0.1, SizeType maxPrefix = 4)
```

Jaro-Winkler 相似度的码点级变体：前缀奖励按**码点**计数。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 参数 `prefixScale`：前缀奖励系数 p，经典取值 0.1。
- 参数 `maxPrefix`：参与奖励的最大前缀长度，经典取值 4。
- 返回：[0,1] 区间内的相似度。
- 说明："héllo" vs "hello"：码点版共同前缀是 1（h 之后 é≠e），字节版会把 é 的首字节也算进前缀——多字节字符的 Winkler 加成应当按码点计。 0.7 门槛与 maxPrefix=4 上限同字节版。
#### `StringSimilarity::DiceCoefficientCodepoints`（方法）

```cpp
static Float64 DiceCoefficientCodepoints(StringView a, StringView b, SizeType gramSize = 2)
```

Dice 系数的码点级变体：n-gram 按**码点**切分（字节版的"日本語"二元 gram 会切出跨字符的错位组合）。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 参数 `gramSize`：n-gram 长度（≥1）。
- 返回：[0,1] 区间内的重叠度。
#### `StringSimilarity::JaroWinkler`（方法）

```cpp
static Float64 JaroWinkler(StringView a, StringView b, Float64 prefixScale = 0.1, SizeType maxPrefix = 4)
```

Jaro-Winkler 相似度（Winkler 1990）：在 Jaro 之上奖励共同前缀。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 参数 `prefixScale`：前缀奖励系数 p，经典取值 0.1。
- 参数 `maxPrefix`：参与奖励的最大前缀长度，经典取值 4。
- 返回：[0,1] 区间内的相似度。
- 说明：`jw = jaro + prefix * p * (1 - jaro)`，其中 prefix 是两串从头开始 相同的字节数（上限 ）。 只在 `jaro > 0.7` 时应用：这是 Winkler 原始定义里的门槛， 因为低相似度的串即便前缀相同也不足采信（典型如 "AB..." vs "AC..."）， 强行加成会把一批本来不像的记录推过判定阈值。上限 4 同理， 长共同前缀更多来自命名模板而非真实相似性。 时间复杂度同 Jaro 再加 O(min(m,n,maxPrefix))，空间复杂度 O(m+n)。
#### `StringSimilarity::DiceCoefficient`（方法）

```cpp
static Float64 DiceCoefficient(StringView a, StringView b, SizeType gramSize = 2)
```

Dice 系数（Dice 1945）：两个字节 n-gram 多重集合的重叠度， `2 * |交集| / (|A| + |B|)`。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 参数 `gramSize`：n-gram 长度，默认 2（bigram）。
- 返回：[0,1] 区间内的相似度。
- 说明：用「多重集合」而不是集合：重复出现的 bigram 必须重复计数，否则 "aaaa" 与 "aa" 会被判成完全相似。实现上把每个 gram 的起始指针收集起来， 按 gramSize 个字节排序后双指针求交，避免为每个 gram 分配一个 std::string； 时间复杂度 O(k log k)（k = 各串 gram 数），空间复杂度 O(k)。 串长不足 gramSize 时产生不了任何 gram：两串相等（含都为空）返回 1， 否则返回 0 —— 这样 "a" vs "a" 不会被误判成 0 分。
- 异常 `ArgumentException`：为 0 时抛出。
#### `StringSimilarity::NormalizedLevenshtein`（方法）

```cpp
static Float64 NormalizedLevenshtein(StringView a, StringView b)
```

归一化 Levenshtein 相似度：`1 - distance / max(|a|, |b|)`。

- 参数 `a`：第一个视图。
- 参数 `b`：第二个视图。
- 返回：[0,1] 区间内的相似度；两串都为空时为 1。
- 说明：距离本身无上界（随串长增长），无法跨记录比较；除以最长串长度把它拉回 [0,1]，等价于「编辑代价占串长的比例」。除以 max 而不是 min 是为了让 「空串 vs 任意串」得到 0 而不是除零或负值。 时间复杂度同 Levenshtein，空间复杂度 O(min(m,n))。
## ASL/Text/StripAffix.h

#### `StripAffix`（类型）

```cpp
class StripAffix final {
```

前后缀剥离工具。

#### `StripAffix::StripAffix`（方法）

```cpp
StripAffix()
```

静态类，禁止实例化。

#### `StripAffix::Strip`（方法）

```cpp
static bool Strip(StringView text, StringView prefix, StringView suffix, StringView& inner)
```

剥离文本首部匹配的前缀与尾部匹配的后缀，返回剩余视图。

- 参数 `text`：输入文本。
- 参数 `prefix`：前缀，空串表示不处理前缀。
- 参数 `suffix`：后缀，空串表示不处理后缀。
- 参数 `inner`：输出剩余视图。
- 返回：至少剥离了一侧返回 true。
## ASL/Text/StructuredFormats.h

#### `StructuredFormats`（类型）

```cpp
class StructuredFormats final {
```

结构化文本工具集。

#### `StructuredFormats::StructuredFormats`（方法）

```cpp
StructuredFormats()
```

构造 `StructuredFormats`：按参数初始化实例。

#### `StructuredFormats::ParseCsvLine`（方法）

```cpp
static std::vector<String> ParseCsvLine(StringView line)
```

解析一行 CSV（支持引号与 "" 转义）。

- 参数 `line`：行文本。
- 返回：字段列表。
#### `StructuredFormats::ParseFixedWidth`（方法）

```cpp
static std::vector<String> ParseFixedWidth(StringView line, const SizeType* widths, SizeType count)
```

按列宽解析定宽文本。

- 参数 `line`：行文本。
- 参数 `widths`：列宽数组。
- 参数 `count`：列数。
- 返回：字段列表（已去首尾空白）。
#### `StructuredFormats::IniLookup`（方法）

```cpp
static bool IniLookup(const char* const* lines, SizeType lineCount, StringView sectionName, StringView key, String& value)
```

INI 查找（section + key）。

- 参数 `lines`：行数组。
- 参数 `lineCount`：行数。
- 参数 `sectionName`：section 名。
- 参数 `key`：键。
- 参数 `value`：输出值。
- 返回：找到返回 true。
#### `StructuredFormats::JsonNode`（类型）

```cpp
struct JsonNode {
```

极简 JSON 节点（Pointer 用）。

#### `StructuredFormats::JsonNode::Type`（字段）

```cpp
UInt8 Type = 3
```

类型：0=整数 1=对象 2=数组 3=其他。

#### `StructuredFormats::JsonNode::Number`（字段）

```cpp
Int64 Number
```

整数值。

#### `StructuredFormats::JsonNode::Members`（字段）

```cpp
std::vector<std::pair<String, std::shared_ptr<JsonNode>>> Members
```

对象成员。

#### `StructuredFormats::JsonNode::Items`（字段）

```cpp
std::vector<std::shared_ptr<JsonNode>> Items
```

数组元素。

#### `StructuredFormats::ParseJson`（方法）

```cpp
static std::shared_ptr<JsonNode> ParseJson(StringView text)
```

解析极简 JSON（对象/数组/整数/字符串/字面量）。

- 参数 `text`：文本。
- 返回：根节点；失败返回 nullptr。
#### `StructuredFormats::JsonPointerResolve`（方法）

```cpp
static bool JsonPointerResolve(StringView document, StringView pointer, Int64& output)
```

按 RFC 6901 解析 Pointer 并取整数。

- 参数 `document`：JSON 文本。
- 参数 `pointer`：如 /a/b/0。
- 参数 `output`：输出整数。
- 返回：命中返回 true。
#### `StructuredFormats::EvalSExpression`（方法）

```cpp
static bool EvalSExpression(StringView expression, Int64& output)
```

求值 S 表达式（+ - *）。

- 参数 `expression`：表达式。
- 参数 `output`：输出值。
- 返回：成功返回 true。
#### `StructuredFormats::RenderTable`（方法）

```cpp
static String RenderTable(const std::vector<std::vector<String>>& rows, const SizeType* widths, SizeType columnCount)
```

渲染等宽表格。

- 参数 `rows`：行数据（每行字段数一致）。
- 参数 `widths`：列宽。
- 参数 `columnCount`：列数。
- 返回：渲染文本（含分隔线）。
## ASL/Text/SubsequenceMatch.h

#### `SubsequenceMatch`（类型）

```cpp
class SubsequenceMatch final {
```

子序列匹配工具。

#### `SubsequenceMatch::SubsequenceMatch`（方法）

```cpp
SubsequenceMatch()
```

静态类，禁止实例化。

#### `SubsequenceMatch::IsSubsequence`（方法）

```cpp
static bool IsSubsequence(StringView pattern, StringView text)
```

判断模式串是否为文本串的子序列（字符顺序一致，允许跳过）。

- 参数 `pattern`：模式串，空串视为任意文本的子序列。
- 参数 `text`：目标文本。
- 返回：匹配成功返回 true。
## ASL/Text/SuffixMatchScan.h

#### `SuffixMatchScan`（类型）

```cpp
class SuffixMatchScan final {
```

公共后缀长度与后缀判定。

- 说明：从尾部反向比较，长度差决定上限；用于扩展名、版本号与路径后缀的快速比对。
#### `SuffixMatchScan::SuffixMatchScan`（方法）

```cpp
SuffixMatchScan()
```

静态类，禁止实例化。

#### `SuffixMatchScan::Length`（方法）

```cpp
static SizeType Length(StringView left, StringView right) noexcept
```

求两个文本的公共后缀长度。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：公共后缀字节数。
#### `SuffixMatchScan::EndsWithIgnoreCase`（方法）

```cpp
static bool EndsWithIgnoreCase(StringView text, StringView suffix) noexcept
```

判断文本是否以给定后缀结尾（大小写不敏感）。

- 参数 `text`：文本。
- 参数 `suffix`：后缀。
- 返回：匹配返回 true。
#### `SuffixMatchScan::EndsWithAny`（方法）

```cpp
static bool EndsWithAny(StringView text, const StringView* suffixes, SizeType count) noexcept
```

判断文本是否以给定集合中任一后缀结尾。

- 参数 `text`：文本。
- 参数 `suffixes`：后缀数组。
- 参数 `count`：后缀个数。
- 返回：命中返回 true。
#### `SuffixMatchScan::LastSegment`（方法）

```cpp
static StringView LastSegment(StringView text, char separator) noexcept
```

取最后一个分隔符之后的视图。

- 参数 `text`：文本。
- 参数 `separator`：分隔符。
- 返回：最后一段视图（无分隔符时为原文）。
## ASL/Text/SwapCase.h

#### `SwapCase`（类型）

```cpp
class SwapCase final {
```

ASCII 大小写互换工具。

#### `SwapCase::SwapCase`（方法）

```cpp
SwapCase()
```

静态类，禁止实例化。

#### `SwapCase::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

交换 ASCII 字母的大小写，其他字节保持不变。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/TabExpand.h

#### `TabExpand`（类型）

```cpp
class TabExpand final {
```

制表符按停靠位展开工具内核。

#### `TabExpand::TabExpand`（方法）

```cpp
TabExpand()
```

静态类，禁止实例化。

#### `TabExpand::Expand`（方法）

```cpp
static SizeType Expand(StringView text, SizeType tabStop, String& output)
```

按固定制表宽度展开制表符。

- 参数 `text`：输入文本。
- 参数 `tabStop`：制表宽度。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数，tabStop 为 0 返回 0。
#### `TabExpand::VisualColumn`（方法）

```cpp
static SizeType VisualColumn(StringView text, SizeType tabStop) noexcept
```

计算展开后的末尾列号。

- 参数 `text`：输入文本。
- 参数 `tabStop`：制表宽度。
- 返回：末尾列号。
#### `TabExpand::ExpandedLength`（方法）

```cpp
static SizeType ExpandedLength(const char* text, SizeType length, SizeType tabWidth) noexcept
```

计算展开后的长度。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `tabWidth`：制表宽度，至少为 1。
- 返回：展开后的字符数。
#### `TabExpand::Expand`（方法）

```cpp
static SizeType Expand(const char* text, SizeType length, char* output, SizeType capacity, SizeType tabWidth) noexcept
```

展开制表符并写入输出缓冲。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `output`：输出缓冲。
- 参数 `capacity`：输出容量。
- 参数 `tabWidth`：制表宽度，至少为 1。
- 返回：实际写入的字符数；容量不足时返回 0。
#### `TabExpand::CountTabs`（方法）

```cpp
static SizeType CountTabs(const char* text, SizeType length) noexcept
```

统计制表符个数。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：制表符个数。
## ASL/Text/Text.h

#### `Affix`（类型）

```cpp
class Affix final {
```

字符串前后缀判定与剥离工具。

#### `Affix::Affix`（方法）

```cpp
Affix()
```

静态类，禁止实例化。

#### `Affix::StartsWith`（方法）

```cpp
static bool StartsWith(StringView text, StringView prefix) noexcept
```

判断文本是否以指定前缀开头（区分大小写）。

- 参数 `text`：输入文本。
- 参数 `prefix`：前缀。
- 返回：以 prefix 开头返回 true；空前缀恒为 true。
#### `Affix::EndsWith`（方法）

```cpp
static bool EndsWith(StringView text, StringView suffix) noexcept
```

判断文本是否以指定后缀结尾（区分大小写）。

- 参数 `text`：输入文本。
- 参数 `suffix`：后缀。
- 返回：以 suffix 结尾返回 true；空后缀恒为 true。
#### `Affix::StartsWithIgnoreCase`（方法）

```cpp
static bool StartsWithIgnoreCase(StringView text, StringView prefix) noexcept
```

判断文本是否以指定前缀开头（ASCII 忽略大小写）。

- 参数 `text`：输入文本。
- 参数 `prefix`：前缀。
- 返回：忽略 ASCII 大小写后匹配返回 true。
#### `Affix::EndsWithIgnoreCase`（方法）

```cpp
static bool EndsWithIgnoreCase(StringView text, StringView suffix) noexcept
```

判断文本是否以指定后缀结尾（ASCII 忽略大小写）。

- 参数 `text`：输入文本。
- 参数 `suffix`：后缀。
- 返回：忽略 ASCII 大小写后匹配返回 true。
#### `Affix::CommonPrefixLength`（方法）

```cpp
static SizeType CommonPrefixLength(StringView left, StringView right) noexcept
```

计算两个视图从首部开始的最长公共字节数。

- 参数 `left`：第一个视图。
- 参数 `right`：第二个视图。
- 返回：公共前缀长度。
#### `Affix::CommonSuffixLength`（方法）

```cpp
static SizeType CommonSuffixLength(StringView left, StringView right) noexcept
```

计算两个视图从尾部开始的最长公共字节数。

- 参数 `left`：第一个视图。
- 参数 `right`：第二个视图。
- 返回：公共后缀长度。
#### `Affix::StripPrefix`（方法）

```cpp
static StringView StripPrefix(StringView text, StringView prefix) noexcept
```

若文本以指定前缀开头则返回去掉前缀的视图。

- 参数 `text`：输入文本。
- 参数 `prefix`：待剥离前缀。
- 返回：剥离后的视图；不匹配时原样返回。
#### `Affix::StripSuffix`（方法）

```cpp
static StringView StripSuffix(StringView text, StringView suffix) noexcept
```

若文本以指定后缀结尾则返回去掉后缀的视图。

- 参数 `text`：输入文本。
- 参数 `suffix`：待剥离后缀。
- 返回：剥离后的视图；不匹配时原样返回。
#### `AnsiStrip`（类型）

```cpp
class AnsiStrip final {
```

ANSI 终端转义序列剥离与可见长度工具。

#### `AnsiStrip::AnsiStrip`（方法）

```cpp
AnsiStrip()
```

静态类，禁止实例化。

#### `AnsiStrip::Strip`（方法）

```cpp
static SizeType Strip(StringView text, String& output)
```

剥离 ANSI 转义序列。

- 参数 `text`：含终端控制序列的文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：可见字节数。
#### `AnsiStrip::HasAnsi`（方法）

```cpp
static bool HasAnsi(StringView text) noexcept
```

判断文本是否包含 ANSI 转义序列。

- 参数 `text`：输入文本。
- 返回：存在至少一个转义序列返回 true。
#### `AnsiStrip::VisibleLength`（方法）

```cpp
static SizeType VisibleLength(StringView text) noexcept
```

统计剥离转义序列后的可见字节数。

- 参数 `text`：输入文本。
- 返回：可见字节数。
#### `AsciiTransform`（类型）

```cpp
class AsciiTransform final {
```

ASCII 大小写与大小写互换工具。

#### `AsciiTransform::AsciiTransform`（方法）

```cpp
AsciiTransform()
```

静态类，禁止实例化。

#### `AsciiTransform::ToUpperInPlace`（方法）

```cpp
static SizeType ToUpperInPlace(char* data, SizeType length) noexcept
```

原地把 ASCII 小写字母转为大写。

- 参数 `data`：可写字节缓冲。
- 参数 `length`：字节数。
- 返回：发生改变的字节个数；空指针返回 0。
#### `AsciiTransform::ToLowerInPlace`（方法）

```cpp
static SizeType ToLowerInPlace(char* data, SizeType length) noexcept
```

原地把 ASCII 大写字母转为小写。

- 参数 `data`：可写字节缓冲。
- 参数 `length`：字节数。
- 返回：发生改变的字节个数；空指针返回 0。
#### `AsciiTransform::SwapCaseInPlace`（方法）

```cpp
static SizeType SwapCaseInPlace(char* data, SizeType length) noexcept
```

原地交换 ASCII 字母大小写（非字母不变）。

- 参数 `data`：可写字节缓冲。
- 参数 `length`：字节数。
- 返回：发生改变的字节个数；空指针返回 0。
#### `AsciiTransform::ToUpper`（方法）

```cpp
static SizeType ToUpper(StringView text, String& output)
```

把文本中的 ASCII 小写字母转为大写并写出。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `AsciiTransform::ToLower`（方法）

```cpp
static SizeType ToLower(StringView text, String& output)
```

把文本中的 ASCII 大写字母转为小写并写出。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `Base36`（类型）

```cpp
class Base36 final {
```

Base36 编解码器（大端字节串按无符号大整数解释）。

#### `Base36::Base36`（方法）

```cpp
Base36()
```

静态类，禁止实例化。

#### `Base36::Alphabet`（方法）

```cpp
static const char* Alphabet() noexcept
```

Base36 字符表（小写）。

- 返回：36 字符字母表指针。
#### `Base36::Encode`（方法）

```cpp
static String Encode(const UInt8* data, SizeType length)
```

把字节串编码为 Base36 文本。

- 参数 `data`：大端字节串；空或空指针返回空串。
- 参数 `length`：字节数。
- 返回：规范 Base36 文本（最小长度，零字节串为 "0"）。
#### `Base36::Decode`（方法）

```cpp
static bool Decode(StringView text, Collections::List<UInt8>& output)
```

解码 Base36 文本为大端字节串（忽略前导零）。

- 参数 `text`：Base36 文本，大小写均可。
- 参数 `output`：输出字节列表；失败时被清空。
- 返回：字符合法返回 true；空文本成功且输出为空。
#### `Base36::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

判断文本是否为合法 Base36（允许前导零）。

- 参数 `text`：待判定文本。
- 返回：非空且全部字符合法返回 true。
#### `Base36::ValueOf`（方法）

```cpp
static int ValueOf(char ch) noexcept
```

字符对应的 36 进制数值。

- 参数 `ch`：输入字符。
- 返回：0..35；非法字符返回 -1。
#### `TextBomKind`（类型）

```cpp
enum class TextBomKind : UInt8 {
```

文本字节序标记类型。

#### `None`（枚举值）

```cpp
None = 0
```

无 BOM。

#### `Utf8`（枚举值）

```cpp
Utf8 = 1
```

UTF-8 BOM（EF BB BF）。

#### `Utf16LE`（枚举值）

```cpp
Utf16LE = 2
```

UTF-16 小端（FF FE）。

#### `Utf16BE`（枚举值）

```cpp
Utf16BE = 3
```

UTF-16 大端（FE FF）。

#### `Utf32LE`（枚举值）

```cpp
Utf32LE = 4
```

UTF-32 小端（FF FE 00 00）。

#### `Utf32BE`（枚举值）

```cpp
Utf32BE = 5
```

UTF-32 大端（00 00 FE FF）。

#### `Bom`（类型）

```cpp
class Bom final {
```

Unicode BOM 识别、剥离与写出工具。

#### `Bom::Bom`（方法）

```cpp
Bom()
```

静态类，禁止实例化。

#### `Bom::Detect`（方法）

```cpp
static TextBomKind Detect(StringView text) noexcept
```

识别字节串开头的 BOM，按最长匹配优先。

- 参数 `text`：输入字节视图。
- 返回：识别出的 BOM 类型；无匹配返回 None。
#### `Bom::PrefixLength`（方法）

```cpp
static SizeType PrefixLength(TextBomKind kind) noexcept
```

返回指定 BOM 类型的字节长度。

- 参数 `kind`：BOM 类型。
- 返回：字节数；None 返回 0。
#### `Bom::Strip`（方法）

```cpp
static StringView Strip(StringView text, TextBomKind& kind) noexcept
```

剥离开头 BOM 并返回剩余视图。

- 参数 `text`：输入字节视图。
- 参数 `kind`：输出识别到的 BOM 类型。
- 返回：去掉 BOM 后的视图；无 BOM 时原样返回。
#### `Bom::Strip`（方法）

```cpp
static StringView Strip(StringView text) noexcept
```

剥离开头 BOM 并返回剩余视图。

- 参数 `text`：输入字节视图。
- 返回：去掉 BOM 后的视图；无 BOM 时原样返回。
#### `Bom::Prepend`（方法）

```cpp
static SizeType Prepend(TextBomKind kind, String& output)
```

把指定 BOM 的字节前缀写入输出字符串。

- 参数 `kind`：要写入的 BOM 类型。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：写出的字节数；None 输出空串并返回 0。
#### `CaseFold`（类型）

```cpp
class CaseFold final {
```

ASCII 大小写折叠工具。

#### `CaseFold::CaseFold`（方法）

```cpp
CaseFold()
```

静态类，禁止实例化。

#### `CaseFold::LowerTable`（方法）

```cpp
static const UInt8* LowerTable() noexcept
```

小写查表（256 项，非字母项映射到自身）。

- 返回：表指针。
#### `CaseFold::UpperTable`（方法）

```cpp
static const UInt8* UpperTable() noexcept
```

大写查表（256 项）。

- 返回：表指针。
#### `CaseFold::ToLower`（方法）

```cpp
static String ToLower(StringView text)
```

转小写（返回新字符串）。

- 参数 `text`：输入。
- 返回：折叠结果。
#### `CaseFold::ToUpper`（方法）

```cpp
static String ToUpper(StringView text)
```

转大写（返回新字符串）。

- 参数 `text`：输入。
- 返回：折叠结果。
#### `CaseFold::ToLowerInPlace`（方法）

```cpp
static void ToLowerInPlace(char* data, SizeType length) noexcept
```

原地转小写。

- 参数 `data`：可写缓冲区。
- 参数 `length`：字节数。
#### `CaseFold::ToUpperInPlace`（方法）

```cpp
static void ToUpperInPlace(char* data, SizeType length) noexcept
```

原地转大写。

- 参数 `data`：可写缓冲区。
- 参数 `length`：字节数。
#### `CaseFold::EqualsIgnoreCase`（方法）

```cpp
static bool EqualsIgnoreCase(StringView left, StringView right) noexcept
```

ASCII 不敏感相等比较（零分配）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：相等返回 true。
#### `CaseFold::IndexOfIgnoreCase`（方法）

```cpp
static SizeType IndexOfIgnoreCase(StringView text, StringView pattern, SizeType start = 0) noexcept
```

ASCII 不敏感子串查找。

- 参数 `text`：文本。
- 参数 `pattern`：模式。
- 参数 `start`：起始下标。
- 返回：下标；未找到返回 InvalidIndex。
#### `CaseFold::IsUpper`（方法）

```cpp
static bool IsUpper(StringView text) noexcept
```

是否全为 ASCII 大写字面量。

- 参数 `text`：文本。
- 返回：全是大写返回 true（空串返回 false）。
#### `CharClass`（类型）

```cpp
class CharClass final {
```

ASCII 字符类别位掩码快速判定。

#### `CharClass::Flags`（类型）

```cpp
enum class Flags : UInt16 {
```

字符属性位（可按位或组合）。

#### `CharClass::Space`（枚举值）

```cpp
Space = 1u << 0
```

ASCII 空白（0x09–0x0D 与空格）。

#### `CharClass::Digit`（枚举值）

```cpp
Digit = 1u << 1
```

十进制数字 0–9。

#### `CharClass::Lower`（枚举值）

```cpp
Lower = 1u << 2
```

小写字母 a–z。

#### `CharClass::Upper`（枚举值）

```cpp
Upper = 1u << 3
```

大写字母 A–Z。

#### `CharClass::Alpha`（枚举值）

```cpp
Alpha = 1u << 4
```

ASCII 字母。

#### `CharClass::Alnum`（枚举值）

```cpp
Alnum = 1u << 5
```

字母或数字。

#### `CharClass::Hex`（枚举值）

```cpp
Hex = 1u << 6
```

十六进制数字。

#### `CharClass::IdentStart`（枚举值）

```cpp
IdentStart = 1u << 7
```

标识符起始字符（字母或下划线）。

#### `CharClass::IdentContinue`（枚举值）

```cpp
IdentContinue = 1u << 8
```

标识符后续字符（字母、数字或下划线）。

#### `CharClass::CharClass`（方法）

```cpp
CharClass()
```

静态类，禁止实例化。

#### `CharClass::FlagTable`（方法）

```cpp
static const UInt16* FlagTable() noexcept
```

返回 256 项字符类别位图表。

- 返回：只读 UInt16 表指针，按字节值索引。
#### `CharClass::FlagsOf`（方法）

```cpp
static UInt16 FlagsOf(char value) noexcept
```

取字节的全部类别位。

- 参数 `value`：字符字节。
- 返回：属性位掩码。
#### `CharClass::Is`（方法）

```cpp
static bool Is(char value, Flags required) noexcept
```

判断字符是否满足指定的全部类别位。

- 参数 `value`：字符字节。
- 参数 `required`：所需类别位组合。
- 返回：全部类别位均置位返回 true。
#### `CharClass::HasAll`（方法）

```cpp
static bool HasAll(StringView text, Flags required) noexcept
```

判断文本非空且每个字节都满足指定类别位。

- 参数 `text`：输入文本。
- 参数 `required`：所需类别位组合。
- 返回：全部满足返回 true；空输入返回 false。
#### `CharClass::CountWith`（方法）

```cpp
static SizeType CountWith(StringView text, Flags required) noexcept
```

统计文本中满足指定类别位的字节数。

- 参数 `text`：输入文本。
- 参数 `required`：所需类别位组合。
- 返回：命中字节数。
#### `CharClass::FindFirstWith`（方法）

```cpp
static SizeType FindFirstWith(StringView text, Flags required, SizeType start = 0) noexcept
```

查找第一个满足指定类别位的字节下标。

- 参数 `text`：输入文本。
- 参数 `required`：所需类别位组合。
- 参数 `start`：起始下标。
- 返回：命中下标；未找到返回 InvalidIndex。
#### `CharClass::FindFirstWithout`（方法）

```cpp
static SizeType FindFirstWithout(StringView text, Flags required, SizeType start = 0) noexcept
```

查找第一个不满足指定类别位的字节下标。

- 参数 `text`：输入文本。
- 参数 `required`：所需类别位组合。
- 参数 `start`：起始下标。
- 返回：首个不匹配下标；全部匹配返回 InvalidIndex。
#### `CharFrequency`（类型）

```cpp
class CharFrequency final {
```

ASCII 字节频率与字符分类统计工具。

#### `CharFrequency::CharFrequency`（方法）

```cpp
CharFrequency()
```

静态类，禁止实例化。

#### `CharFrequency::Count`（方法）

```cpp
static SizeType Count(StringView text, SizeType* counts) noexcept
```

统计每个字节出现次数，并返回不同字节数。

- 参数 `text`：输入文本。
- 参数 `counts`：调用方提供的 256 项数组，调用前清零后累加。
- 返回：非零计数项数；counts 为空指针时返回 0。
#### `CharFrequency::Distinct`（方法）

```cpp
static SizeType Distinct(StringView text) noexcept
```

统计文本中不同字节的种数。

- 参数 `text`：输入文本。
- 返回：不同字节数；空文本返回 0。
#### `CharFrequency::MaxByte`（方法）

```cpp
static SizeType MaxByte(StringView text, UInt32& byteValue) noexcept
```

查找出现次数最多的字节，并列时取字节值较小者。

- 参数 `text`：输入文本。
- 参数 `byteValue`：成功时写入最高频字节值，失败保持不变。
- 返回：最高频字节出现次数；空文本返回 0。
#### `CharFrequency::LetterCount`（方法）

```cpp
static SizeType LetterCount(StringView text) noexcept
```

统计 ASCII 字母（A-Z、a-z）个数。

- 参数 `text`：输入文本。
- 返回：字母字节数。
#### `CharFrequency::DigitCount`（方法）

```cpp
static SizeType DigitCount(StringView text) noexcept
```

统计 ASCII 数字（0-9）个数。

- 参数 `text`：输入文本。
- 返回：数字字节数。
#### `CharFrequency::WhitespaceCount`（方法）

```cpp
static SizeType WhitespaceCount(StringView text) noexcept
```

统计 ASCII 空白（空格、制表、回车、换行、换页、垂直制表）个数。

- 参数 `text`：输入文本。
- 返回：空白字节数。
#### `CharFrequency::CountChar`（方法）

```cpp
static SizeType CountChar(StringView text, char value) noexcept
```

统计指定字节出现次数。

- 参数 `text`：输入文本。
- 参数 `value`：待统计字节。
- 返回：出现次数。
#### `CharsetName`（类型）

```cpp
class CharsetName final {
```

字符集别名规范化工具。

#### `CharsetName::CharsetName`（方法）

```cpp
CharsetName()
```

静态类，禁止实例化。

#### `CharsetName::Canonical`（方法）

```cpp
static bool Canonical(StringView name, String& canonical)
```

把字符集别名规范化为标准小写名称。

- 参数 `name`：输入名称（大小写、连字符、下划线、空格不限）。
- 参数 `canonical`：输出标准名；未知时为空。
- 返回：已识别返回 true。
#### `EscapeHtml`（类型）

```cpp
class EscapeHtml final {
```

HTML 特殊字符转义快速路径。

#### `EscapeHtml::EscapeHtml`（方法）

```cpp
EscapeHtml()
```

静态类，禁止实例化。

#### `EscapeHtml::EscapeWidthTable`（方法）

```cpp
static const UInt8* EscapeWidthTable() noexcept
```

返回 256 项转义宽度表（普通字节为 1，特殊字符为实体长度）。

- 返回：只读表指针。
#### `EscapeHtml::EscapedLength`（方法）

```cpp
static SizeType EscapedLength(StringView text) noexcept
```

计算转义后的精确字节数。

- 参数 `text`：原始文本。
- 返回：转义输出长度。
#### `EscapeHtml::IsSafe`（方法）

```cpp
static bool IsSafe(StringView text) noexcept
```

判断文本是否无需转义（不含任何 HTML 特殊字符）。

- 参数 `text`：原始文本。
- 返回：无需转义返回 true（空文本返回 true）。
#### `EscapeHtml::AppendEscaped`（方法）

```cpp
static void AppendEscaped(StringView text, String& output)
```

把转义结果追加到目标字符串（一次预留精确容量）。

- 参数 `text`：原始文本。
- 参数 `output`：追加目标。
#### `EscapeHtml::Escape`（方法）

```cpp
static String Escape(StringView text)
```

转义并返回独立字符串。

- 参数 `text`：原始文本。
- 返回：转义结果。
#### `GlobMatch`（类型）

```cpp
class GlobMatch final {
```

shell 风格通配符匹配工具。

#### `GlobMatch::GlobMatch`（方法）

```cpp
GlobMatch()
```

静态类，禁止实例化。

#### `GlobMatch::Match`（方法）

```cpp
static bool Match(StringView pattern, StringView text) noexcept
```

判断文本是否匹配通配模式。

- 参数 `pattern`：模式，支持 *、?、[abc]、[a-z]、[!abc] 与反斜杠转义。
- 参数 `text`：待匹配文本。
- 返回：完全匹配返回 true。
#### `GlobMatch::HasWildcard`（方法）

```cpp
static bool HasWildcard(StringView pattern) noexcept
```

判断模式中是否含有未转义的通配符。

- 参数 `pattern`：模式文本。
- 返回：含有 *、? 或字符类返回 true。
#### `GlobMatch::CountMatches`（方法）

```cpp
static SizeType CountMatches(StringView pattern, const StringView* texts, SizeType count) noexcept
```

统计一组文本中匹配模式的数量。

- 参数 `pattern`：通配模式。
- 参数 `texts`：待匹配文本数组。
- 参数 `count`：文本个数。
- 返回：匹配成功的文本个数；texts 为空指针时返回 0。
#### `HtmlTagStrip`（类型）

```cpp
class HtmlTagStrip final {
```

HTML 标签剥离工具（不做实体解码）。

#### `HtmlTagStrip::HtmlTagStrip`（方法）

```cpp
HtmlTagStrip()
```

静态类，禁止实例化。

#### `HtmlTagStrip::Strip`（方法）

```cpp
static SizeType Strip(StringView html, String& output)
```

移除标签与注释，仅保留文本节点。

- 参数 `html`：输入 HTML 文本。
- 参数 `output`：输出文本（先清空）。
- 返回：输出字节数。
#### `HtmlTagStrip::CountTags`（方法）

```cpp
static SizeType CountTags(StringView html) noexcept
```

统计非注释标签的起始个数。

- 参数 `html`：输入 HTML 文本。
- 返回：标签数量（不含注释与未闭合的 '<'）。
#### `JoinOps`（类型）

```cpp
class JoinOps final {
```

多个字符串视图的分隔连接工具。

#### `JoinOps::JoinOps`（方法）

```cpp
JoinOps()
```

静态类，禁止实例化。

#### `JoinOps::TotalLength`（方法）

```cpp
static SizeType TotalLength(const StringView* items, SizeType count, StringView separator) noexcept
```

计算连接后的精确字节数。

- 参数 `items`：元素数组。
- 参数 `count`：元素个数。
- 参数 `separator`：元素间分隔符。
- 返回：连接结果字节数；元素为空或 items 为空指针时返回 0。
#### `JoinOps::Join`（方法）

```cpp
static SizeType Join(const StringView* items, SizeType count, StringView separator, String& output)
```

把元素数组按分隔符连接并写出。

- 参数 `items`：元素数组。
- 参数 `count`：元素个数。
- 参数 `separator`：元素间分隔符。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `JoinOps::JoinQuoted`（方法）

```cpp
static SizeType JoinQuoted(const StringView* items, SizeType count, StringView separator, char quote, String& output)
```

每项加引用符并双写内部引用符后连接（CSV 风格）。

- 参数 `items`：元素数组。
- 参数 `count`：元素个数。
- 参数 `separator`：元素间分隔符。
- 参数 `quote`：引用字符。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `LineDiff`（类型）

```cpp
class LineDiff final {
```

按行 LCS 差异计算工具。

#### `LineDiff::LineDiff`（方法）

```cpp
LineDiff()
```

静态类，禁止实例化。

#### `LineDiff::RequiredCells`（方法）

```cpp
static SizeType RequiredCells(SizeType leftCount, SizeType rightCount) noexcept
```

计算 DP 表所需 UInt32 单元数。

- 参数 `leftCount`：左行数。
- 参数 `rightCount`：右行数。
- 返回：(m+1)*(n+1)；溢出时返回 0。
#### `LineDiff::LcsLength`（方法）

```cpp
static SizeType LcsLength(const StringView* left, SizeType leftCount, const StringView* right, SizeType rightCount, UInt32* dp, SizeType dpCapacity) noexcept
```

计算两组行的 LCS 长度。

- 参数 `left`：左行数组。
- 参数 `leftCount`：左行数。
- 参数 `right`：右行数组。
- 参数 `rightCount`：右行数。
- 参数 `dp`：长度至少 RequiredCells 的 DP 数组。
- 参数 `dpCapacity`：DP 数组容量。
- 返回：公共行数；参数非法返回 0。
#### `LineDiff::Diff`（方法）

```cpp
static bool Diff(const StringView* left, SizeType leftCount, const StringView* right, SizeType rightCount, UInt32* dp, SizeType dpCapacity, UInt8* ops, SizeType opCapacity, SizeType& opCount) noexcept
```

回溯生成行级操作序列。

- 参数 `left`：左行数组。
- 参数 `leftCount`：左行数。
- 参数 `right`：右行数组。
- 参数 `rightCount`：右行数。
- 参数 `dp`：DP 数组。
- 参数 `dpCapacity`：DP 容量。
- 参数 `ops`：操作数组：1=相等，2=删除左行，3=插入右行。
- 参数 `opCapacity`：至少 leftCount+rightCount。
- 参数 `opCount`：成功时写入操作条数。
- 返回：容量足够返回 true；否则返回 false 且不改输出。
#### `LineEndingNormalizeOps`（类型）

```cpp
class LineEndingNormalizeOps final {
```

行尾归一化（CRLF / CR → LF）工具。

#### `LineEndingNormalizeOps::LineEndingNormalizeOps`（方法）

```cpp
LineEndingNormalizeOps()
```

静态类，禁止实例化。

#### `LineEndingNormalizeOps::Counts`（类型）

```cpp
struct Counts {
```

统计三类行尾出现次数。

#### `LineEndingNormalizeOps::Counts::CrLf`（字段）

```cpp
SizeType CrLf
```

CRLF 双字节行尾个数。

#### `LineEndingNormalizeOps::Counts::Lf`（字段）

```cpp
SizeType Lf
```

独立的 LF（非 CRLF）个数。

#### `LineEndingNormalizeOps::Counts::Cr`（字段）

```cpp
SizeType Cr
```

独立的 CR（非 CRLF）个数。

#### `LineEndingNormalizeOps::Counts::Total`（方法）

```cpp
SizeType Total() const noexcept
```

总行数（行尾总数）。

- 返回：CrLf + Lf + Cr。
#### `LineEndingNormalizeOps::Count`（方法）

```cpp
static Counts Count(StringView text) noexcept
```

统计文本中的行尾类别。

- 参数 `text`：输入文本。
- 返回：分类计数。
#### `LineEndingNormalizeOps::NormalizedLength`（方法）

```cpp
static SizeType NormalizedLength(StringView text) noexcept
```

计算归一化后的精确字节数。

- 参数 `text`：输入文本。
- 返回：Normalize 返回的字符串长度。
#### `LineEndingNormalizeOps::IsNormalized`（方法）

```cpp
static bool IsNormalized(StringView text) noexcept
```

判断文本是否已全部使用 LF（不含 CR 字节）。

- 参数 `text`：输入文本。
- 返回：无 CR 返回 true。
#### `LineEndingNormalizeOps::NormalizeInto`（方法）

```cpp
static void NormalizeInto(StringView text, String& output)
```

归一化并追加到目标字符串（精确预留一次）。

- 参数 `text`：输入文本。
- 参数 `output`：追加目标。
#### `LineEndingNormalizeOps::Normalize`（方法）

```cpp
static String Normalize(StringView text)
```

归一化文本为 LF 行尾。

- 参数 `text`：输入文本。
- 返回：归一化结果。
#### `LineEndingNormalizeOps::NormalizeInPlace`（方法）

```cpp
static SizeType NormalizeInPlace(char* data, SizeType length) noexcept
```

原地归一化可变缓冲区，返回新的有效长度（≤ 原长度）。

- 参数 `data`：可写字符缓冲区。
- 参数 `length`：原始有效长度。
- 返回：归一化后的有效长度；data 为空时返回 0。
#### `LineScan`（类型）

```cpp
class LineScan final {
```

零拷贝逐行扫描游标工具。

#### `LineScan::Cursor`（类型）

```cpp
struct Cursor {
```

扫描状态：源文本、当前偏移与已读行号。

#### `LineScan::Cursor::Source`（字段）

```cpp
StringView Source
```

源文本视图。

#### `LineScan::Cursor::Offset`（字段）

```cpp
SizeType Offset
```

下一行起始字节偏移。

#### `LineScan::Cursor::LineIndex`（字段）

```cpp
SizeType LineIndex
```

已返回行数（从 0 开始计数）。

#### `LineScan::LineScan`（方法）

```cpp
LineScan()
```

静态类，禁止实例化。

#### `LineScan::Begin`（方法）

```cpp
static Cursor Begin(StringView text) noexcept
```

创建指向文本起点的行游标。

- 参数 `text`：源文本。
- 返回：初始游标。
#### `LineScan::Next`（方法）

```cpp
static bool Next(Cursor& cursor, StringView& line) noexcept
```

读取下一行内容（不含行尾换行符）。

- 参数 `cursor`：读写游标，成功后推进到下一行。
- 参数 `line`：输出行视图；结束后清空。
- 返回：读到一行返回 true；到达末尾返回 false。
#### `LineScan::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计文本行数（空文本为 0，末尾换行不额外计行）。

- 参数 `text`：源文本。
- 返回：行数。
#### `LineScan::Collect`（方法）

```cpp
static Collections::List<StringView> Collect(StringView text)
```

收集全部行视图。

- 参数 `text`：源文本。
- 返回：行视图列表，生命周期与 text 一致。
#### `LineScan::LineAt`（方法）

```cpp
static bool LineAt(StringView text, SizeType lineIndex, StringView& line) noexcept
```

按零基行号取单行视图。

- 参数 `text`：源文本。
- 参数 `lineIndex`：目标行号（从 0 开始）。
- 参数 `line`：命中行视图。
- 返回：行号存在返回 true，否则 false 且不修改 line。
#### `NumberParse`（类型）

```cpp
class NumberParse final {
```

严格整数文本解析快速路径。

#### `NumberParse::NumberParse`（方法）

```cpp
NumberParse()
```

静态类，禁止实例化。

#### `NumberParse::DecimalDigitTable`（方法）

```cpp
static const UInt8* DecimalDigitTable() noexcept
```

返回 256 项十进制数字值表（非数字为 0xFF）。

- 返回：只读表指针。
#### `NumberParse::HexDigitTable`（方法）

```cpp
static const UInt8* HexDigitTable() noexcept
```

返回 256 项十六进制数字值表（非十六进制数字为 0xFF）。

- 返回：只读表指针。
#### `NumberParse::TryParseUInt64`（方法）

```cpp
static bool TryParseUInt64(StringView text, UInt64& output) noexcept
```

解析无符号十进制整数（允许前导 ASCII 空白与单个 +，与 LexicalCast 一致）。

- 参数 `text`：输入文本。
- 参数 `output`：成功时写入结果，失败保持不变。
- 返回：整串合法且未溢出返回 true。
#### `NumberParse::TryParseInt64`（方法）

```cpp
static bool TryParseInt64(StringView text, Int64& output) noexcept
```

解析有符号十进制整数（允许前导 ASCII 空白与 +/-，与 LexicalCast 一致）。

- 参数 `text`：输入文本。
- 参数 `output`：成功时写入结果，失败保持不变。
- 返回：整串合法且在 Int64 范围内返回 true。
#### `NumberParse::TryParseInt32`（方法）

```cpp
static bool TryParseInt32(StringView text, Int32& output) noexcept
```

解析 32 位有符号十进制整数。

- 参数 `text`：输入文本。
- 参数 `output`：成功时写入结果，失败保持不变。
- 返回：整串合法且在 Int32 范围内返回 true。
#### `NumberParse::TryParseHex64`（方法）

```cpp
static bool TryParseHex64(StringView text, UInt64& output) noexcept
```

解析十六进制整数（可选 0x/0X 前缀，不允许空白与符号）。

- 参数 `text`：输入文本。
- 参数 `output`：成功时写入结果，失败保持不变。
- 返回：整串合法且未溢出返回 true。
#### `NumberParse::ParseInt64Or`（方法）

```cpp
static Int64 ParseInt64Or(StringView text, Int64 fallback) noexcept
```

解析失败时返回回退值的有符号整数读取。

- 参数 `text`：输入文本。
- 参数 `fallback`：解析失败时返回的值。
- 返回：解析结果或 fallback。
#### `Padding`（类型）

```cpp
class Padding final {
```

字符串与数字填充格式化工具。

#### `Padding::Padding`（方法）

```cpp
Padding()
```

静态类，禁止实例化。

#### `Padding::AppendLeft`（方法）

```cpp
static void AppendLeft(StringView text, SizeType width, String& output, char fill = ' ')
```

左侧填充直到达到指定宽度并追加到输出。

- 参数 `text`：原始文本。
- 参数 `width`：目标字节宽度。
- 参数 `output`：追加目标。
- 参数 `fill`：填充字节，默认空格。
#### `Padding::AppendRight`（方法）

```cpp
static void AppendRight(StringView text, SizeType width, String& output, char fill = ' ')
```

右侧填充直到达到指定宽度并追加到输出。

- 参数 `text`：原始文本。
- 参数 `width`：目标字节宽度。
- 参数 `output`：追加目标。
- 参数 `fill`：填充字节。
#### `Padding::AppendCenter`（方法）

```cpp
static void AppendCenter(StringView text, SizeType width, String& output, char fill = ' ')
```

两侧填充使其居中（奇数余量右侧多 1）。

- 参数 `text`：原始文本。
- 参数 `width`：目标字节宽度。
- 参数 `output`：追加目标。
- 参数 `fill`：填充字节。
#### `Padding::Left`（方法）

```cpp
static String Left(StringView text, SizeType width, char fill = ' ')
```

左侧填充并返回新字符串。

- 参数 `text`：原始文本。
- 参数 `width`：目标宽度。
- 参数 `fill`：填充字节。
- 返回：填充结果。
#### `Padding::Right`（方法）

```cpp
static String Right(StringView text, SizeType width, char fill = ' ')
```

右侧填充并返回新字符串。

- 参数 `text`：原始文本。
- 参数 `width`：目标宽度。
- 参数 `fill`：填充字节。
- 返回：填充结果。
#### `Padding::Center`（方法）

```cpp
static String Center(StringView text, SizeType width, char fill = ' ')
```

居中填充并返回新字符串。

- 参数 `text`：原始文本。
- 参数 `width`：目标宽度。
- 参数 `fill`：填充字节。
- 返回：填充结果。
#### `Padding::AppendZeroPadded`（方法）

```cpp
static void AppendZeroPadded(Int64 value, SizeType width, String& output)
```

把有符号整数按指定最小宽度零填充并追加。

- 参数 `value`：有符号整数。
- 参数 `width`：最小总字符数（负号计入宽度）。
- 参数 `output`：追加目标。
#### `PorterStemmerMemo`（类型）

```cpp
class PorterStemmerMemo final {
```

带缓存的 Porter 词干提取器。

#### `PorterStemmerMemo::MaxCacheEntries`（字段）

```cpp
static constexpr SizeType MaxCacheEntries = 4096
```

缓存容量上限。

#### `PorterStemmerMemo::Clear`（方法）

```cpp
void Clear() noexcept
```

清空缓存与计数。

#### `PorterStemmerMemo::CacheHits`（方法）

```cpp
SizeType CacheHits() const noexcept
```

命中次数。

- 返回：缓存命中数。
#### `PorterStemmerMemo::CacheMisses`（方法）

```cpp
SizeType CacheMisses() const noexcept
```

未命中次数。

- 返回：缓存未命中数。
#### `PorterStemmerMemo::CacheSize`（方法）

```cpp
SizeType CacheSize() const noexcept
```

当前缓存条目数。

- 返回：条目数。
#### `PorterStemmerMemo::Stem`（方法）

```cpp
String Stem(StringView word)
```

取词干（带缓存）。

- 参数 `word`：单词。
- 返回：词干；非 ASCII 词原样返回。
#### `PorterStemmerMemo::StemUncached`（方法）

```cpp
static String StemUncached(StringView word)
```

取词干（不走缓存，直接调用 PorterStemmer）。

- 参数 `word`：单词。
- 返回：词干；非 ASCII 词原样返回。
#### `PorterStemmerMemo::IsAsciiWord`（方法）

```cpp
static bool IsAsciiWord(StringView word) noexcept
```

是否只含 ASCII 字母（允许结尾撇号与内部连字符由调用方过滤）。

- 参数 `word`：单词。
- 返回：全是 ASCII 字符返回 true（空词返回 false）。
#### `ReplaceAll`（类型）

```cpp
class ReplaceAll final {
```

子串非重叠替换、删除与计数工具。

#### `ReplaceAll::ReplaceAll`（方法）

```cpp
ReplaceAll()
```

静态类，禁止实例化。

#### `ReplaceAll::Count`（方法）

```cpp
static SizeType Count(StringView text, StringView from) noexcept
```

统计模式在文本中不重叠出现的次数。

- 参数 `text`：输入文本。
- 参数 `from`：待查找子串；空串返回 0。
- 返回：非重叠出现次数。
#### `ReplaceAll::Replace`（方法）

```cpp
static SizeType Replace(StringView text, StringView from, StringView to, String& output)
```

把文本中所有非重叠的 from 替换为 to 并写出。

- 参数 `text`：输入文本。
- 参数 `from`：待替换子串；空串时原样输出并返回 0。
- 参数 `to`：替换目标串。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：实际替换次数。
#### `ReplaceAll::Erase`（方法）

```cpp
static SizeType Erase(StringView text, StringView pattern, String& output)
```

删除文本中所有非重叠的 pattern 并写出。

- 参数 `text`：输入文本。
- 参数 `pattern`：待删除子串；空串时原样输出并返回 0。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：删除次数。
#### `ShellQuote`（类型）

```cpp
class ShellQuote final {
```

POSIX shell 参数引用工具。

#### `ShellQuote::ShellQuote`（方法）

```cpp
ShellQuote()
```

静态类，禁止实例化。

#### `ShellQuote::NeedsQuote`（方法）

```cpp
static bool NeedsQuote(StringView text) noexcept
```

判断文本是否需要引用。

- 参数 `text`：待判定文本。
- 返回：空串或含不安全字符返回 true。
#### `ShellQuote::Quote`（方法）

```cpp
static SizeType Quote(StringView text, String& output)
```

把文本引用为单个 shell 参数。

- 参数 `text`：原始文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `ShellQuote::QuoteAll`（方法）

```cpp
static SizeType QuoteAll(const StringView* arguments, SizeType count, String& output)
```

把参数数组引用为以空格分隔的命令行片段。

- 参数 `arguments`：参数视图数组。
- 参数 `count`：参数个数。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `SplitAny`（类型）

```cpp
class SplitAny final {
```

按任意 ASCII 分隔符集合切分的零拷贝游标。

#### `SplitAny::Cursor`（类型）

```cpp
struct Cursor {
```

分词游标：源视图、当前位置与分隔符位图。

#### `SplitAny::Cursor::Source`（字段）

```cpp
StringView Source
```

待扫描源文本。

#### `SplitAny::Cursor::Offset`（字段）

```cpp
SizeType Offset
```

当前读取偏移。

#### `SplitAny::Cursor::Separators`（字段）

```cpp
UInt8 Separators[256] = {}
```

256 项分隔符位图（1 表示该字节为分隔符）。

#### `SplitAny::Cursor::Done`（字段）

```cpp
bool Done = false
```

是否已产出最后一个片段（用于无分隔符与末尾空段）。

#### `SplitAny::SplitAny`（方法）

```cpp
SplitAny()
```

静态类，禁止实例化。

#### `SplitAny::Begin`（方法）

```cpp
static Cursor Begin(StringView text, StringView separators) noexcept
```

构建指向文本起点的分词游标。

- 参数 `text`：源文本。
- 参数 `separators`：任意字符分隔符集合；空集合视为无分隔符。
- 返回：已布置位图的游标。
#### `SplitAny::Next`（方法）

```cpp
static bool Next(Cursor& cursor, StringView& piece) noexcept
```

读取下一个字段视图。

- 参数 `cursor`：读写游标。
- 参数 `piece`：成功时写入片段视图，结束后为空；片段可为空串。
- 返回：仍有片段返回 true，读完返回 false。
#### `SplitAny::Count`（方法）

```cpp
static SizeType Count(StringView text, StringView separators) noexcept
```

统计切分后的片段总数（含空片段）。

- 参数 `text`：源文本。
- 参数 `separators`：分隔符集合。
- 返回：片段个数；空文本返回 1。
#### `SplitAny::Collect`（方法）

```cpp
static Collections::List<StringView> Collect( StringView text, StringView separators, bool removeEmpty = false, SizeType limit = 0)
```

收集全部片段视图。

- 参数 `text`：源文本。
- 参数 `separators`：分隔符集合。
- 参数 `removeEmpty`：true 时丢弃空片段。
- 参数 `limit`：最多收集片段数；0 表示不限制。
- 返回：片段视图列表，生命周期与 text 一致。
#### `SqueezeSpaces`（类型）

```cpp
class SqueezeSpaces final {
```

ASCII 空白折叠、词数统计与空文本判断。

#### `SqueezeSpaces::SqueezeSpaces`（方法）

```cpp
SqueezeSpaces()
```

静态类，禁止实例化。

#### `SqueezeSpaces::IsSpace`（方法）

```cpp
static bool IsSpace(char ch) noexcept
```

是否为 ASCII 空白（空格、制表、回车、换行、垂直制表、换页）。

- 参数 `ch`：输入字节。
- 返回：是空白返回 true。
#### `SqueezeSpaces::Squeeze`（方法）

```cpp
static SizeType Squeeze(StringView text, String& output, bool trim = true)
```

折叠连续 ASCII 空白为单个空格。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 参数 `trim`：是否去除首尾空白。
- 返回：输出字节数。
#### `SqueezeSpaces::CountWords`（方法）

```cpp
static SizeType CountWords(StringView text) noexcept
```

统计以 ASCII 空白分隔的词数量。

- 参数 `text`：输入文本。
- 返回：词数（连续空白不重复计数）。
#### `SqueezeSpaces::IsBlank`（方法）

```cpp
static bool IsBlank(StringView text) noexcept
```

判断文本是否全为空白（空串视为空白）。

- 参数 `text`：输入文本。
- 返回：全为空白返回 true。
#### `TokenScanKind`（类型）

```cpp
enum class TokenScanKind : UInt8 {
```

粗粒度词法单元类别。

#### `End`（枚举值）

```cpp
End = 0
```

输入结束标记。

#### `Identifier`（枚举值）

```cpp
Identifier = 1
```

标识符或关键字。

#### `Number`（枚举值）

```cpp
Number = 2
```

十进制数字字面量。

#### `String`（枚举值）

```cpp
String = 3
```

单引号或双引号字符串（含引号）。

#### `Operator`（枚举值）

```cpp
Operator = 4
```

单个运算符或标点字符。

#### `Unknown`（枚举值）

```cpp
Unknown = 5
```

无法识别的片段（如未闭合字符串）。

#### `TokenScanToken`（类型）

```cpp
struct TokenScanToken {
```

扫描得到的词法单元视图。

#### `TokenScanToken::Text`（字段）

```cpp
StringView Text
```

token 文本（未闭合字符串为剩余输入）。

#### `TokenScanToken::Kind`（字段）

```cpp
TokenScanKind Kind = TokenScanKind::End
```

token 类别；输入结束时为 End。

#### `TokenScan`（类型）

```cpp
class TokenScan final {
```

零拷贝词法扫描工具。

#### `TokenScan::TokenScan`（方法）

```cpp
TokenScan()
```

静态类，禁止实例化。

#### `TokenScan::Next`（方法）

```cpp
static bool Next(StringView text, SizeType& offset, TokenScanToken& token) noexcept
```

读取下一个 token。

- 参数 `text`：完整源文本。
- 参数 `offset`：读写字节偏移，成功后推进到 token 末尾。
- 参数 `token`：输出 token 视图与类别。
- 返回：读到 token 返回 true；输入空白或结束时返回 false（token.Kind 为 End）。
#### `TrimOps`（类型）

```cpp
class TrimOps final {
```

ASCII 空白裁剪快速路径。

#### `TrimOps::TrimOps`（方法）

```cpp
TrimOps()
```

静态类，禁止实例化。

#### `TrimOps::WhitespaceTable`（方法）

```cpp
static const UInt8* WhitespaceTable() noexcept
```

返回 256 项空白标记表（空格、制表、换行、回车、垂直制表、换页、NUL）。

- 返回：只读表指针，下标为字节值。
#### `TrimOps::IsWhite`（方法）

```cpp
static bool IsWhite(char value) noexcept
```

判断单个字节是否为 ASCII 空白。

- 参数 `value`：字节值。
- 返回：是空白返回 true。
#### `TrimOps::Trim`（方法）

```cpp
static StringView Trim(StringView text) noexcept
```

裁剪首尾 ASCII 空白并返回零拷贝视图。

- 参数 `text`：输入文本。
- 返回：裁剪后的视图；全空白时为空视图。
#### `TrimOps::TrimStart`（方法）

```cpp
static StringView TrimStart(StringView text) noexcept
```

裁剪首部 ASCII 空白并返回零拷贝视图。

- 参数 `text`：输入文本。
- 返回：首部非空白起始的视图。
#### `TrimOps::TrimEnd`（方法）

```cpp
static StringView TrimEnd(StringView text) noexcept
```

裁剪尾部 ASCII 空白并返回零拷贝视图。

- 参数 `text`：输入文本。
- 返回：尾部非空白结束的视图。
#### `TrimOps::TrimInPlace`（方法）

```cpp
static StringView TrimInPlace(char* data, SizeType length) noexcept
```

原地收缩可变缓冲区首尾空白，不移动任何字节。

- 参数 `data`：可写字符缓冲区。
- 参数 `length`：有效字节数。
- 返回：指向原缓冲区内部、收缩后的视图；调用方仍负责原缓冲区释放。
#### `TrimOps::IsBlank`（方法）

```cpp
static bool IsBlank(StringView text) noexcept
```

判断文本是否全部由 ASCII 空白组成（空串视为空白）。

- 参数 `text`：输入文本。
- 返回：全空白或无字符返回 true。
#### `TrimSet`（类型）

```cpp
class TrimSet final {
```

按任意 ASCII 字符集合裁剪首尾的工具。

#### `TrimSet::TrimSet`（方法）

```cpp
TrimSet()
```

静态类，禁止实例化。

#### `TrimSet::BuildTable`（方法）

```cpp
static void BuildTable(StringView chars, UInt8* table) noexcept
```

建立 256 项字符集合位图（按字节值索引，1 表示属于集合）。

- 参数 `chars`：集合字符；重复字符只置位一次。
- 参数 `table`：调用方提供的 256 字节可写位图，调用前覆盖写入。
#### `TrimSet::Trim`（方法）

```cpp
static StringView Trim(StringView text, StringView chars) noexcept
```

裁剪首尾属于集合的字节并返回零拷贝视图。

- 参数 `text`：输入文本。
- 参数 `chars`：要裁剪的字符集合。
- 返回：裁剪后的视图；全部命中时为空视图。
#### `TrimSet::TrimStart`（方法）

```cpp
static StringView TrimStart(StringView text, StringView chars) noexcept
```

裁剪首部属于集合的字节并返回零拷贝视图。

- 参数 `text`：输入文本。
- 参数 `chars`：要裁剪的字符集合。
- 返回：首部不在集合内的起始视图。
#### `TrimSet::TrimEnd`（方法）

```cpp
static StringView TrimEnd(StringView text, StringView chars) noexcept
```

裁剪尾部属于集合的字节并返回零拷贝视图。

- 参数 `text`：输入文本。
- 参数 `chars`：要裁剪的字符集合。
- 返回：尾部不在集合内的结束视图。
#### `TrimSet::TrimInPlace`（方法）

```cpp
static StringView TrimInPlace(char* data, SizeType length, StringView chars) noexcept
```

原地收缩可变缓冲区的首尾集合并返回收缩后的视图。

- 参数 `data`：可写字符缓冲。
- 参数 `length`：有效字节数。
- 参数 `chars`：要裁剪的字符集合。
- 返回：指向原缓冲内部的收缩视图；不移动任何字节。
#### `TrimSet::IsAllInSet`（方法）

```cpp
static bool IsAllInSet(StringView text, StringView chars) noexcept
```

判断文本是否全部字节都属于集合（空文本返回 true）。

- 参数 `text`：输入文本。
- 参数 `chars`：字符集合。
- 返回：全部命中或文本为空返回 true。
#### `TrimSet::CountOutside`（方法）

```cpp
static SizeType CountOutside(StringView text, StringView chars) noexcept
```

统计文本中不属于集合的字节数。

- 参数 `text`：输入文本。
- 参数 `chars`：字符集合。
- 返回：不在集合内的字节个数。
#### `Utf16Ascii`（类型）

```cpp
class Utf16Ascii final {
```

UTF-16 与 UTF-8 的 ASCII 快速转换器。

#### `Utf16Ascii::Utf16Ascii`（方法）

```cpp
Utf16Ascii()
```

静态类，禁止实例化。

#### `Utf16Ascii::IsAscii`（方法）

```cpp
static bool IsAscii(const UInt16* data, SizeType units) noexcept
```

判断 UTF-16 单元序列是否全部落在 ASCII 范围。

- 参数 `data`：UTF-16 单元指针（可为空，此时 units 必须为 0）。
- 参数 `units`：单元个数。
- 返回：全部 ≤ U+007F 返回 true；空序列返回 true。
#### `Utf16Ascii::AsciiPrefixLength`（方法）

```cpp
static SizeType AsciiPrefixLength(const UInt16* data, SizeType units) noexcept
```

计算 UTF-16 序列的连续 ASCII 前缀长度。

- 参数 `data`：UTF-16 单元指针。
- 参数 `units`：单元个数。
- 返回：首个非 ASCII 单元下标；全 ASCII 返回 units。
#### `Utf16Ascii::CountNonAscii`（方法）

```cpp
static SizeType CountNonAscii(const UInt16* data, SizeType units) noexcept
```

统计 UTF-16 序列中非 ASCII 的单元个数。

- 参数 `data`：UTF-16 单元指针。
- 参数 `units`：单元个数。
- 返回：高位非零单元个数。
#### `Utf16Ascii::AppendAsUtf8`（方法）

```cpp
static bool AppendAsUtf8(const UInt16* data, SizeType units, String& output)
```

把纯 ASCII 的 UTF-16 序列追加为 UTF-8 字节。

- 参数 `data`：UTF-16 单元指针。
- 参数 `units`：单元个数。
- 参数 `output`：字节追加目标；遇到非 ASCII 时保持不变。
- 返回：全部为 ASCII 并完成追加返回 true。
#### `Utf16Ascii::AppendUtf16`（方法）

```cpp
static bool AppendUtf16(StringView text, Collections::List<UInt16>& output)
```

把纯 ASCII 的 UTF-8 文本转换为 UTF-16 单元序列。

- 参数 `text`：UTF-8 文本；必须全部为 ASCII。
- 参数 `output`：单元追加目标；遇到非 ASCII 时保持不变。
- 返回：全部为 ASCII 并完成追加返回 true。
#### `Utf16Ascii::ToUtf8OrEmpty`（方法）

```cpp
static String ToUtf8OrEmpty(const UInt16* data, SizeType units)
```

纯 ASCII 的 UTF-16 转 UTF-8；返回新字符串，失败返回空串。

- 参数 `data`：UTF-16 单元指针。
- 参数 `units`：单元个数。
- 返回：UTF-8 字符串；含非 ASCII 时返回空串。
#### `Utf8Position`（类型）

```cpp
class Utf8Position final {
```

UTF-8 码位计数、偏移换算与切片工具。

#### `Utf8Position::Utf8Position`（方法）

```cpp
Utf8Position()
```

静态类，禁止实例化。

#### `Utf8Position::CountCodePoints`（方法）

```cpp
static SizeType CountCodePoints(StringView text) noexcept
```

统计文本中的 UTF-8 码位数。

- 参数 `text`：输入文本（预期为合法 UTF-8）。
- 返回：码位数；空文本返回 0。
#### `Utf8Position::ByteOffsetOfCodePoint`（方法）

```cpp
static SizeType ByteOffsetOfCodePoint(StringView text, SizeType index) noexcept
```

返回第 index 个码位对应的字节偏移（超出时钳制到文本长度）。

- 参数 `text`：输入文本。
- 参数 `index`：码位下标，从 0 开始。
- 返回：字节偏移；index 大于等于码位数时返回 text.Length()。
#### `Utf8Position::SliceByCodePoint`（方法）

```cpp
static StringView SliceByCodePoint(StringView text, SizeType start, SizeType count) noexcept
```

按码位下标截取子视图。

- 参数 `text`：输入文本。
- 参数 `start`：起始码位下标，超出时返回空视图。
- 参数 `count`：最多包含的码位数。
- 返回：对应字节区间视图。
#### `Utf8Position::NextCodePoint`（方法）

```cpp
static bool NextCodePoint(StringView text, SizeType& offset, UInt32& codePoint) noexcept
```

从字节偏移解码下一个 UTF-8 码位。

- 参数 `text`：输入文本。
- 参数 `offset`：读写字节偏移，成功时推进到下一码位。
- 参数 `codePoint`：成功时写入解码出的码位值。
- 返回：存在下一码位返回 true；到达末尾返回 false 且 offset 不变。
#### `Utf8Truncate`（类型）

```cpp
class Utf8Truncate final {
```

UTF-8 码点边界截断与计数工具。

#### `Utf8Truncate::Utf8Truncate`（方法）

```cpp
Utf8Truncate()
```

静态类，禁止实例化。

#### `Utf8Truncate::SequenceLength`（方法）

```cpp
static SizeType SequenceLength(UInt8 lead) noexcept
```

按首字节推断 UTF-8 序列长度。

- 参数 `lead`：首字节。
- 返回：1..4；非法前导字节返回 1。
#### `Utf8Truncate::PrefixBytes`（方法）

```cpp
static SizeType PrefixBytes(StringView text, SizeType maxBytes) noexcept
```

返回不超过 maxBytes 的最长完整码点前缀字节数。

- 参数 `text`：输入文本。
- 参数 `maxBytes`：最大字节数。
- 返回：前缀字节数（0..text.Length()）。
#### `Utf8Truncate::CodePointCount`（方法）

```cpp
static SizeType CodePointCount(StringView text) noexcept
```

统计合法码点数（非法字节按单字节计）。

- 参数 `text`：输入文本。
- 返回：码点数。
#### `Utf8Truncate::Truncate`（方法）

```cpp
static SizeType Truncate(StringView text, SizeType maxBytes, String& output, StringView suffix = StringView())
```

按最大字节数截断并在末尾追加后缀（如 "..."）。

- 参数 `text`：输入文本。
- 参数 `maxBytes`：输出最大字节数。
- 参数 `output`：输出字符串（先清空）。
- 参数 `suffix`：省略后缀；长度超过 maxBytes 时不追加。
- 返回：输出字节数。
#### `Utf8Validate`（类型）

```cpp
class Utf8Validate final {
```

UTF-8 严格校验与码点迭代快速路径。

#### `Utf8Validate::Utf8Validate`（方法）

```cpp
Utf8Validate()
```

静态类，禁止实例化。

#### `Utf8Validate::AsciiPrefixLength`（方法）

```cpp
static SizeType AsciiPrefixLength(StringView text) noexcept
```

计算从起点连续 ASCII 字节数（按 8 字节块跳读）。

- 参数 `text`：输入文本。
- 返回：首个高位为 1 的字节下标；全 ASCII 时返回文本长度。
#### `Utf8Validate::Validate`（方法）

```cpp
static bool Validate(StringView text, SizeType* codePointCount = nullptr) noexcept
```

严格验证整段文本是否为合法 UTF-8。

- 参数 `text`：输入文本。
- 参数 `codePointCount`：可选：合法时写入码点数。
- 返回：全部序列合法返回 true。
#### `Utf8Validate::FindInvalid`（方法）

```cpp
static SizeType FindInvalid(StringView text) noexcept
```

定位首个非法 UTF-8 字节偏移。

- 参数 `text`：输入文本。
- 返回：首个非法序列起始下标；完全合法返回 InvalidIndex。
#### `Utf8Validate::NextCodepoint`（方法）

```cpp
static bool NextCodepoint(StringView text, SizeType& offset, UInt32& codePoint) noexcept
```

从偏移处严格解码一个码点并前进游标。

- 参数 `text`：输入文本。
- 参数 `offset`：字节偏移；成功时推进，失败保持不变。
- 参数 `codePoint`：成功时写入解码码点。
- 返回：成功返回 true；非法或截断返回 false。
#### `WhitespaceSplit`（类型）

```cpp
class WhitespaceSplit final {
```

ASCII 空白分词的零拷贝扫描器。

#### `WhitespaceSplit::Cursor`（类型）

```cpp
struct Cursor {
```

分词游标：保存源视图与当前读取位置。

#### `WhitespaceSplit::Cursor::Source`（字段）

```cpp
StringView Source
```

待扫描的源文本视图。

#### `WhitespaceSplit::Cursor::Offset`（字段）

```cpp
SizeType Offset
```

当前字节偏移。

#### `WhitespaceSplit::WhitespaceSplit`（方法）

```cpp
WhitespaceSplit()
```

静态类，禁止实例化。

#### `WhitespaceSplit::WhitespaceTable`（方法）

```cpp
static const UInt8* WhitespaceTable() noexcept
```

返回 256 项 ASCII 空白标记表。

- 返回：只读表指针。
#### `WhitespaceSplit::Begin`（方法）

```cpp
static Cursor Begin(StringView text) noexcept
```

创建指向文本起点的游标。

- 参数 `text`：待扫描文本。
- 返回：初始游标。
#### `WhitespaceSplit::Next`（方法）

```cpp
static bool Next(Cursor& cursor, StringView& token) noexcept
```

读取下一个非空白 token（不复制字节）。

- 参数 `cursor`：读写游标，成功后推进到 token 末尾。
- 参数 `token`：输出的 token 视图；无更多 token 时清空。
- 返回：读到 token 返回 true，否则 false。
#### `WhitespaceSplit::SkipWhitespace`（方法）

```cpp
static SizeType SkipWhitespace(StringView text, SizeType start = 0) noexcept
```

跳过当前位置的空白，返回下一个非空白偏移。

- 参数 `text`：输入文本。
- 参数 `start`：起始偏移（越界时按末尾处理）。
- 返回：下一个非空白偏移；若已到末尾则返回 text.Length()。
#### `WhitespaceSplit::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计文本中非空白 token 的个数。

- 参数 `text`：输入文本。
- 返回：token 数量。
#### `WhitespaceSplit::Collect`（方法）

```cpp
static Collections::List<StringView> Collect(StringView text, SizeType limit = 0)
```

收集最多 limit 个 token 视图（limit 为 0 表示不限制）。

- 参数 `text`：输入文本。
- 参数 `limit`：最大 token 个数。
- 返回：token 视图列表，生命周期与 text 一致。
#### `WhitespaceSplit::EqualsTokens`（方法）

```cpp
static bool EqualsTokens(StringView left, StringView right) noexcept
```

逐 token 比较两个文本的空白分词结果是否一致。

- 参数 `left`：左文本。
- 参数 `right`：右文本。
- 返回：token 数量与内容逐项一致返回 true。
#### `WordMetrics`（类型）

```cpp
class WordMetrics final {
```

文本词、行与模式出现次数度量工具。

#### `WordMetrics::WordMetrics`（方法）

```cpp
WordMetrics()
```

静态类，禁止实例化。

#### `WordMetrics::CountWords`（方法）

```cpp
static SizeType CountWords(StringView text) noexcept
```

统计以 ASCII 空白分隔的词个数。

- 参数 `text`：输入文本。
- 返回：词个数；空文本返回 0。
#### `WordMetrics::CountLines`（方法）

```cpp
static SizeType CountLines(StringView text) noexcept
```

统计行数，识别 LF、CRLF 与单独 CR 行界。

- 参数 `text`：输入文本。
- 返回：行数；空文本返回 0，结尾换行会多计一个空行。
#### `WordMetrics::MaxLineLength`（方法）

```cpp
static SizeType MaxLineLength(StringView text) noexcept
```

计算最长行的字节长度（不含行界字符）。

- 参数 `text`：输入文本。
- 返回：最长行字节数；空文本返回 0。
#### `WordMetrics::LongestWordLength`（方法）

```cpp
static SizeType LongestWordLength(StringView text) noexcept
```

计算最长词的字节长度（词以 ASCII 空白分隔）。

- 参数 `text`：输入文本。
- 返回：最长词字节数；无词返回 0。
#### `WordMetrics::CountOccurrences`（方法）

```cpp
static SizeType CountOccurrences(StringView text, StringView pattern) noexcept
```

统计模式在文本中不重叠出现的次数。

- 参数 `text`：输入文本。
- 参数 `pattern`：待查找模式；空模式返回 0。
- 返回：非重叠出现次数。
#### `WordWrap`（类型）

```cpp
class WordWrap final {
```

按目标列宽的贪心单词换行工具。

#### `WordWrap::WordWrap`（方法）

```cpp
WordWrap()
```

静态类，禁止实例化。

#### `WordWrap::WrapInto`（方法）

```cpp
static void WrapInto(StringView text, SizeType width, String& output, bool breakLongWords = false)
```

把文本按列宽折行并追加到输出。

- 参数 `text`：输入文本；换行符按硬断行处理。
- 参数 `width`：每行最大列数；0 表示只保留硬断行。
- 参数 `output`：追加目标。
- 参数 `breakLongWords`：为 true 时超长单词在列宽处直接切断。
#### `WordWrap::Wrap`（方法）

```cpp
static String Wrap(StringView text, SizeType width, bool breakLongWords = false)
```

折行文本并返回新字符串。

- 参数 `text`：输入文本。
- 参数 `width`：每行最大列数；0 表示只保留硬断行。
- 参数 `breakLongWords`：是否硬切超长单词。
- 返回：折行结果。
#### `WordWrap::LineCount`（方法）

```cpp
static SizeType LineCount(StringView text, SizeType width, bool breakLongWords = false)
```

统计按指定宽度折行后的逻辑行数。

- 参数 `text`：输入文本。
- 参数 `width`：每行最大列数；0 表示只按硬断行计。
- 参数 `breakLongWords`：是否硬切超长单词。
- 返回：行数；空文本返回 1。
#### `XmlEscape`（类型）

```cpp
class XmlEscape final {
```

XML 转义与实体还原工具。

#### `XmlEscape::XmlEscape`（方法）

```cpp
XmlEscape()
```

静态类，禁止实例化。

#### `XmlEscape::EscapeText`（方法）

```cpp
static SizeType EscapeText(StringView text, String& output)
```

转义 XML 文本内容（只处理 & < >）。

- 参数 `text`：原始文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `XmlEscape::EscapeAttribute`（方法）

```cpp
static SizeType EscapeAttribute(StringView text, String& output)
```

转义 XML 属性值（额外处理双引号与单引号）。

- 参数 `text`：原始文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `XmlEscape::EscapedLength`（方法）

```cpp
static SizeType EscapedLength(StringView text, bool attribute) noexcept
```

计算转义后的精确字节长度。

- 参数 `text`：原始文本。
- 参数 `attribute`：true 时额外转义单双引号。
- 返回：输出字节数。
#### `XmlEscape::Unescape`（方法）

```cpp
static SizeType Unescape(StringView text, String& output)
```

还原 XML 实体的文本，支持命名实体与数字字符引用。

- 参数 `text`：含实体的输入文本。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数；无法识别的实体原样保留。
#### `CaseFoldHash`（类型）

```cpp
class CaseFoldHash final {
```

忽略 ASCII 大小写的文本哈希。

- 说明：逐字节折叠到小写后做 FNV-1a 乘法混合，末尾再用 splitmix64 的收尾函数打散， 因此 "Header" 与 "header" 得到同一个哈希，可直接用于不区分大小写的字典键。 非 ASCII 字节（UTF-8 续字节 ≥ 0x80）不参与折叠，折叠前后长度不变。
#### `CaseFoldHash::CaseFoldHash`（方法）

```cpp
CaseFoldHash()
```

静态类，禁止实例化。

#### `CaseFoldHash::Hash`（方法）

```cpp
static UInt64 Hash(const char* text, SizeType length, UInt64 seed = 0) noexcept
```

求忽略大小写的哈希。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `CaseFoldHash::Equals`（方法）

```cpp
static bool Equals(const char* left, SizeType leftLength, const char* right, SizeType rightLength) noexcept
```

判断两段文本折叠后是否相等。

- 参数 `left`：左串。
- 参数 `leftLength`：左串长度。
- 参数 `right`：右串。
- 参数 `rightLength`：右串长度。
- 返回：忽略大小写相等返回 true。
#### `CaseFoldHash::FoldedCount`（方法）

```cpp
static SizeType FoldedCount(const char* text, SizeType length) noexcept
```

统计折叠后发生变化的字符个数。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：大写字母个数。
#### `EscapeCount`（类型）

```cpp
class EscapeCount final {
```

统计需要转义的字符并预估转义后长度。

- 说明：转义通常会把 1 个字符变成 2 个（反斜杠 + 原字符），因此"先数再写" 可以一次性分配准确容量。判定把控制字符、反斜杠、引号与调用方给出的 额外字符统一覆盖，避免不同调用点各写一份逻辑而产生不一致。
#### `EscapeCount::EscapeCount`（方法）

```cpp
EscapeCount()
```

静态类，禁止实例化。

#### `EscapeCount::NeedsEscape`（方法）

```cpp
static bool NeedsEscape(char value, const char* extra) noexcept
```

判断字符是否需要转义。

- 参数 `value`：字符。
- 参数 `extra`：额外需要转义的字符集合，可为 nullptr。
- 返回：需要转义返回 true。
#### `EscapeCount::CountEscapes`（方法）

```cpp
static SizeType CountEscapes(const char* text, SizeType length, const char* extra = nullptr) noexcept
```

统计需要转义的字符个数。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `extra`：额外需要转义的字符集合，可为 nullptr。
- 返回：需要转义的字符个数。
#### `EscapeCount::EscapedLength`（方法）

```cpp
static SizeType EscapedLength(const char* text, SizeType length, const char* extra = nullptr) noexcept
```

预估转义后的长度。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `extra`：额外需要转义的字符集合，可为 nullptr。
- 返回：转义后的字符数（每个待转义字符记两个）。
#### `EscapeCount::CountControls`（方法）

```cpp
static SizeType CountControls(const char* text, SizeType length) noexcept
```

统计控制字符个数。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：控制字符个数。
#### `HexDumpText`（类型）

```cpp
class HexDumpText final {
```

把字节缓冲格式化成经典十六进制转储文本。

- 说明：每行形如 "00000010 DE AD BE EF\n"：先是 8 位大写偏移， 两个空格后是每字节两位大写十六进制、以单个空格分隔，行尾换行。 输出不写结尾零，容量不够时直接截断在当前行之前。 与 Serialization 域的同名工具区分：这里只做纯文本排版，不参与序列化。
#### `HexDumpText::HexDumpText`（方法）

```cpp
HexDumpText()
```

静态类，禁止实例化。

#### `HexDumpText::Dump`（方法）

```cpp
static SizeType Dump(const Byte* data, SizeType length, char* destination, SizeType capacity, SizeType bytesPerLine) noexcept
```

把数据格式化成十六进制转储。

- 参数 `data`：待转储的字节。
- 参数 `length`：字节数。
- 参数 `destination`：输出字符缓冲。
- 参数 `capacity`：输出缓冲容量（字符数）。
- 参数 `bytesPerLine`：每行字节数，0 视为 1。
- 返回：实际写入的字符数，不含结尾零。
#### `HexDumpText::BytesPerLine`（方法）

```cpp
static SizeType BytesPerLine(SizeType columns) noexcept
```

根据一行可用的字符列数推算每行字节数。

- 参数 `columns`：一行可用的字符列数。
- 返回：每行可容纳的字节数，至少为 1（每字节占 3 列）。
#### `HexDumpText::NibbleToHex`（方法）

```cpp
static char NibbleToHex(Byte value) noexcept
```

把半字节转换成大写十六进制字符。

- 参数 `value`：低 4 位有效的半字节。
- 返回：'0'..'9' 或 'A'..'F'。
#### `QuoteScan`（类型）

```cpp
class QuoteScan final {
```

带反斜杠转义的引号扫描。

- 说明：只维护"是否处于转义中"一个状态位，遇到反斜杠直接跳过下一个字符， 因此对 JSON/配置类文本可以一次扫描找到闭合引号。
#### `QuoteScan::QuoteScan`（方法）

```cpp
QuoteScan()
```

静态类，禁止实例化。

#### `QuoteScan::FindUnescaped`（方法）

```cpp
static SizeType FindUnescaped(const char* text, SizeType length, char quote, SizeType from = 0) noexcept
```

从 from 起找未转义的引号。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `quote`：引号字符。
- 参数 `from`：起始偏移。
- 返回：引号位置；未找到返回 length。
#### `QuoteScan::CountUnescaped`（方法）

```cpp
static SizeType CountUnescaped(const char* text, SizeType length, char quote) noexcept
```

统计未转义引号个数。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `quote`：引号字符。
- 返回：引号个数。
#### `QuoteScan::IsQuoted`（方法）

```cpp
static bool IsQuoted(const char* text, SizeType length, char quote) noexcept
```

判断整段是否被同一对引号完整包裹。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `quote`：引号字符。
- 返回：完整包裹返回 true。
#### `QuoteScan::InnerLength`（方法）

```cpp
static SizeType InnerLength(const char* text, SizeType length, char quote) noexcept
```

取引号内文本长度（不含引号）。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `quote`：引号字符。
- 返回：内部长度；未闭合返回 0。
#### `ReverseWordsOps`（类型）

```cpp
class ReverseWordsOps final {
```

原地翻转字符序列与单词顺序。

- 说明：先整体翻转、再逐个单词翻转，两步都是双指针向中间靠拢， 每个字符被交换一次，额外空间为零。"单词"以空格、制表、换行分隔， 连续分隔符之间的空段会被跳过而不产生空单词。
#### `ReverseWordsOps::ReverseWordsOps`（方法）

```cpp
ReverseWordsOps()
```

静态类，禁止实例化。

#### `ReverseWordsOps::ReverseChars`（方法）

```cpp
static SizeType ReverseChars(char* text, SizeType length) noexcept
```

原地翻转整段字符。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：处理的字符数。
#### `ReverseWordsOps::ReverseWords`（方法）

```cpp
static SizeType ReverseWords(char* text, SizeType length) noexcept
```

原地翻转单词顺序（单词内部字符保持原序）。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：单词个数。
#### `ReverseWordsOps::CountWords`（方法）

```cpp
static SizeType CountWords(const char* text, SizeType length) noexcept
```

统计单词个数。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：单词个数。
#### `SentenceSplit`（类型）

```cpp
class SentenceSplit final {
```

按终止符把文本切分成句子区间。

- 说明：终止符为 '.'、'!'、'?' 三种；区间包含终止符本身， 但会去掉终止符前后的空白，句首空白不进入区间。 不追求语言学意义上的正确（不识别缩写与省略号），只保证确定性。
#### `SentenceSplit::SentenceSplit`（方法）

```cpp
SentenceSplit()
```

静态类，禁止实例化。

#### `SentenceSplit::Range`（类型）

```cpp
struct Range {
```

一个句子的字节区间，End 不含。

#### `SentenceSplit::Range::Begin`（字段）

```cpp
SizeType Begin
```

起始偏移（含）。

#### `SentenceSplit::Range::End`（字段）

```cpp
SizeType End
```

结束偏移（不含）。

#### `SentenceSplit::Split`（方法）

```cpp
static SizeType Split(const Byte* data, SizeType length, Range* ranges, SizeType capacity) noexcept
```

把文本切分成句子区间。

- 参数 `data`：文本字节。
- 参数 `length`：字节数。
- 参数 `ranges`：输出区间数组，长度不小于 capacity。
- 参数 `capacity`：输出数组可容纳的区间数。
- 返回：写入的句子数，不超过 capacity。
#### `SentenceSplit::CountSentences`（方法）

```cpp
static SizeType CountSentences(const Byte* data, SizeType length) noexcept
```

统计句子数。

- 参数 `data`：文本字节。
- 参数 `length`：字节数。
- 返回：句子数；空指针返回 0。
#### `SentenceSplit::IsTerminator`（方法）

```cpp
static bool IsTerminator(Byte value) noexcept
```

判断字节是否为句子终止符。

- 参数 `value`：待判断的字节。
- 返回：是 '.'、'!' 或 '?' 时返回 true。
#### `TrimWhitespace`（类型）

```cpp
class TrimWhitespace final {
```

计算空白裁剪后的区间边界。

- 说明：裁剪本质上是"返回两个下标"而不是"改写字符串"：找到首个非空白与末个非空白， 调用方据此切片即可，不复制任何字节。两端的扫描彼此独立， 因此对"前导短、尾部长"或相反的输入都只做必要的工作。
#### `TrimWhitespace::TrimWhitespace`（方法）

```cpp
TrimWhitespace()
```

静态类，禁止实例化。

#### `TrimWhitespace::TrimStart`（方法）

```cpp
static SizeType TrimStart(const char* text, SizeType length) noexcept
```

求首个非空白字符的下标。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：下标；全为空白时返回 length。
#### `TrimWhitespace::TrimEnd`（方法）

```cpp
static SizeType TrimEnd(const char* text, SizeType length) noexcept
```

求裁剪后的长度（保留前缀部分）。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 返回：去掉首尾空白后的长度。
#### `TrimWhitespace::Bounds`（方法）

```cpp
static void Bounds(const char* text, SizeType length, SizeType& begin, SizeType& end) noexcept
```

同时给出裁剪区间的起点与终点。

- 参数 `text`：字符缓冲。
- 参数 `length`：字符数。
- 参数 `begin`：输出起点。
- 参数 `end`：输出终点（不含）。
#### `TrimWhitespace::IsWhitespace`（方法）

```cpp
static bool IsWhitespace(char value) noexcept
```

判断字符是否为空白。

- 参数 `value`：字符。
- 返回：是空白返回 true。
#### `Utf8Length`（类型）

```cpp
class Utf8Length final {
```

UTF-8 码点计数、编码长度与安全截断。

- 说明：计数只看首字节的高位模式：0xxxxxxx 记 1 字节、110 记 2、1110 记 3、11110 记 4， 续字节 10xxxxxx 直接跳过，因此不用解码码点就能得到码点数。 截断必须停在字符边界上，否则会把多字节序列切成两半，产生非法 UTF-8。
#### `Utf8Length::Utf8Length`（方法）

```cpp
Utf8Length()
```

静态类，禁止实例化。

#### `Utf8Length::CodePointCount`（方法）

```cpp
static SizeType CodePointCount(const Byte* data, SizeType length) noexcept
```

统计码点个数。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 返回：码点个数。
#### `Utf8Length::EncodedLength`（方法）

```cpp
static SizeType EncodedLength(UInt32 codePoint) noexcept
```

求一个码点编码成 UTF-8 后的字节数。

- 参数 `codePoint`：码点。
- 返回：1..4；超过 0x10FFFF 返回 0。
#### `Utf8Length::TruncateBoundary`（方法）

```cpp
static SizeType TruncateBoundary(const Byte* data, SizeType length, SizeType limit) noexcept
```

把上限回退到最近的字符边界。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 参数 `limit`：期望的字节上限。
- 返回：不超过 limit 的合法边界。
#### `Utf8Length::CodePointIndexOf`（方法）

```cpp
static SizeType CodePointIndexOf(const Byte* data, SizeType length, SizeType offset) noexcept
```

求字节偏移对应的码点序号。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 参数 `offset`：字节偏移。
- 返回：码点序号（从 0 开始）。
#### `Utf8Validator`（类型）

```cpp
class Utf8Validator final {
```

UTF-8 字节序列的合法性校验。

- 说明：除了检查每个续字节的高两位是 10，还必须拒绝三类"过长编码"： 两字节序列小于 0x80、三字节小于 0x800、四字节小于 0x10000， 以及代理区 0xD800..0xDFFF 和超过 0x10FFFF 的码点。 先算出所需续字节数，再把码点从高位往低位拼起来，最后一次判定。
#### `Utf8Validator::Utf8Validator`（方法）

```cpp
Utf8Validator()
```

静态类，禁止实例化。

#### `Utf8Validator::Validate`（方法）

```cpp
static bool Validate(const Byte* data, SizeType length) noexcept
```

校验整段字节是否是合法 UTF-8。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 返回：合法返回 true。
#### `Utf8Validator::InvalidOffset`（方法）

```cpp
static SizeType InvalidOffset(const Byte* data, SizeType length) noexcept
```

定位首个非法序列的起始偏移。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 返回：非法起点；全部合法返回 InvalidIndex。
#### `Utf8Validator::DecodeAt`（方法）

```cpp
static bool DecodeAt(const Byte* data, SizeType length, SizeType index, SizeType& consumed) noexcept
```

校验并解出 index 处的码点与占用字节数。

- 参数 `data`：字节缓冲。
- 参数 `length`：字节数。
- 参数 `index`：起始偏移。
- 参数 `consumed`：输出占用字节数（1..4）。
- 返回：合法返回 true。
#### `WordCount`（类型）

```cpp
class WordCount final {
```

ASCII 文本的词数、行数与最长词长度统计。

- 说明：空白只认空格、制表、换行、回车、垂直制表与换页六种字节， 词数按"从空白进入词"计次，所以连续多个空白不会被重复计数； 行数把末尾换行视为上一行的结束，不额外产生空行。
#### `WordCount::WordCount`（方法）

```cpp
WordCount()
```

静态类，禁止实例化。

#### `WordCount::Count`（方法）

```cpp
static SizeType Count(const Byte* data, SizeType length) noexcept
```

统计空白分隔的词数。

- 参数 `data`：文本字节。
- 参数 `length`：字节数。
- 返回：词数；空指针返回 0。
#### `WordCount::CountLines`（方法）

```cpp
static SizeType CountLines(const Byte* data, SizeType length) noexcept
```

统计行数。

- 参数 `data`：文本字节。
- 参数 `length`：字节数。
- 返回：行数；空指针或零长度返回 0。
#### `WordCount::LongestWordLength`（方法）

```cpp
static SizeType LongestWordLength(const Byte* data, SizeType length) noexcept
```

求最长单词的字节长度。

- 参数 `data`：文本字节。
- 参数 `length`：字节数。
- 返回：最长词长度；全是空白或空指针返回 0。
## ASL/Text/TextFormatting.h

#### `SprintfFormat`（类型）

```cpp
class SprintfFormat final {
```

printf 风格格式化器。

#### `SprintfFormat::SprintfFormat`（方法）

```cpp
SprintfFormat()
```

构造 `SprintfFormat`：按参数初始化实例。

#### `SprintfFormat::Format`（方法）

```cpp
static String Format(StringView format, Int64 integer, StringView text)
```

格式化一个整数与字符串参数。

- 参数 `format`：格式串。
- 参数 `integer`：整数参数。
- 参数 `text`：字符串参数。
- 返回：格式化结果。
#### `MustacheTemplate`（类型）

```cpp
class MustacheTemplate final {
```

Mustache 最小模板渲染器。

#### `MustacheTemplate::MustacheTemplate`（方法）

```cpp
MustacheTemplate()
```

构造 `MustacheTemplate`：按参数初始化实例。

#### `MustacheTemplate::Render`（方法）

```cpp
static String Render(StringView templateText, StringView key, StringView value)
```

替换一个变量。

- 参数 `templateText`：模板。
- 参数 `key`：变量名。
- 参数 `value`：替换值。
- 返回：渲染结果。
#### `TemplateOptions`（类型）

```cpp
struct TemplateOptions final {
```

模板渲染选项（值语义，可按聚合方式初始化）。

#### `TemplateOptions::String`（方法）

```cpp
String Open = String("{{")
```

占位符起始分隔符，默认 "{{"；为空时文本中不存在可识别的占位符。

#### `TemplateOptions::String`（方法）

```cpp
String Close = String("}}")
```

占位符结束分隔符，默认 "}}"；为空时所有占位符都视为未闭合。

#### `TemplateOptions::HtmlEscape`（字段）

```cpp
bool HtmlEscape = false
```

是否对替换值做 HTML 实体转义，默认 false。对 &、<、>、双引号、单引号五个字符转义，单引号使用十进制数字实体。

#### `TemplateOptions::KeepMissing`（字段）

```cpp
bool KeepMissing = false
```

未知键策略：true 保留原占位符文本（含分隔符），false 替换为空串；默认 false。

#### `TemplateRenderer`（类型）

```cpp
class TemplateRenderer final {
```

轻量字符串模板渲染器；所有入口都是静态函数，无状态且线程安全。

- 说明：典型用法： Collections::List<std::pair<String, String>> values; values.PushBack(std::pair<String, String>(String("name"), String("ASL"))); String s = TemplateRenderer::Render(StringView("Hi {{ name }}!"), values);
#### `TemplateRenderer::Render`（方法）

```cpp
static String Render(StringView text, const Collections::List<std::pair<String, String>>& values, const TemplateOptions& options = {})
```

渲染模板：单遍扫描，替换已知占位符，并按选项处理未知键、转义与分隔符。

- 参数 `text`：模板文本。
- 参数 `values`：键值对列表；键为占位符名，值为替换文本。
- 参数 `options`：渲染选项；省略时使用默认分隔符、不转义、未知键替换为空串。
- 返回：渲染后的字符串；空模板返回空串。
#### `PluralForm`（类型）

```cpp
enum class PluralForm : Int32 {
```

复数形式。

#### `One`（枚举值）

```cpp
One = 0
```

单数。

#### `Few`（枚举值）

```cpp
Few = 1
```

少数（俄语 2-4）。

#### `Many`（枚举值）

```cpp
Many = 2
```

多数。

#### `Other`（枚举值）

```cpp
Other = 3
```

其他/无区分。

#### `PluralRules`（类型）

```cpp
class PluralRules final {
```

复数规则选择器。

#### `PluralRules::PluralRules`（方法）

```cpp
PluralRules()
```

构造 `PluralRules`：按参数初始化实例。

#### `PluralRules::English`（方法）

```cpp
static PluralForm English(Int64 count) noexcept
```

英语规则。

- 参数 `count`：数量。
- 返回：形式。
#### `PluralRules::Chinese`（方法）

```cpp
static PluralForm Chinese(Int64 count) noexcept
```

中文规则（无复数区分）。

- 参数 `count`：数量。
- 返回：恒为 Other。
#### `PluralRules::Russian`（方法）

```cpp
static PluralForm Russian(Int64 count) noexcept
```

俄语规则。

- 参数 `count`：数量。
- 返回：形式。
#### `PluralRules::Select`（方法）

```cpp
static PluralForm Select(StringView language, Int64 count) noexcept
```

按语言名选择规则。

- 参数 `language`：语言（en/zh/ru）。
- 参数 `count`：数量。
- 返回：形式。
#### `PluralRules::FormName`（方法）

```cpp
static StringView FormName(PluralForm form) noexcept
```

形式名（调试用）。

- 参数 `form`：形式。
- 返回：名称。
#### `Sparkline`（类型）

```cpp
class Sparkline final {
```

Sparkline：数值序列到 Unicode 块字符文本图。

#### `Sparkline::Sparkline`（方法）

```cpp
Sparkline()
```

构造 `Sparkline`：按参数初始化实例。

#### `Sparkline::Format`（方法）

```cpp
static String Format(Iterator first, Iterator last)
```

把一段整数格式化为 sparkline。

- 参数 `first`：首元素。
- 参数 `last`：尾后元素。
- 类型参数 `Iterator`：随机访问迭代器类型。
- 返回：UTF-8 编码的块字符序列。
#### `Sparkline::Format`（方法）

```cpp
static String Format(const Collections::List<Int64>& values)
```

把 List 格式化为 sparkline。

- 参数 `values`：数值列表。
- 返回：UTF-8 编码的块字符序列。
## ASL/Text/TextJustify.h

#### `TextJustify`（类型）

```cpp
class TextJustify final {
```

文本两端对齐与换行工具。

#### `TextJustify::TextJustify`（方法）

```cpp
TextJustify()
```

静态类，禁止实例化。

#### `TextJustify::WordCount`（方法）

```cpp
static SizeType WordCount(StringView text) noexcept
```

统计文本中的单词数量。

- 参数 `text`：输入文本。
- 返回：单词数。
#### `TextJustify::LongestWord`（方法）

```cpp
static StringView LongestWord(StringView text) noexcept
```

返回最长单词视图。

- 参数 `text`：输入文本。
- 返回：最长单词；无单词返回空视图。
#### `TextJustify::Justify`（方法）

```cpp
static SizeType Justify(StringView line, SizeType width, String& output)
```

把单行文本两端对齐到指定显示宽度。

- 参数 `line`：输入行。
- 参数 `width`：目标宽度。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `TextJustify::WrapWords`（方法）

```cpp
static SizeType WrapWords(StringView text, SizeType width, Collections::List<String>& lines)
```

按最大宽度贪心换行。

- 参数 `text`：输入文本。
- 参数 `width`：每行最大宽度。
- 参数 `lines`：输出行列表（先清空）。
- 返回：行数。
## ASL/Text/TextLayout.h

#### `DefaultTabWidth`（字段）

```cpp
inline constexpr Int32 DefaultTabWidth = 4
```

默认制表符展开列数；与 TextMeasure::DisplayWidth 的默认参数保持一致。

#### `Cluster`（类型）

```cpp
struct Cluster {
```

一个字素簇在本头内部使用的视图：字节范围 + 排版属性。

#### `Cluster::Begin`（字段）

```cpp
SizeType Begin
```

簇在源串中的起始字节下标（含）。

#### `Cluster::End`（字段）

```cpp
SizeType End
```

簇在源串中的结束字节下标（不含）。

#### `Cluster::Width`（字段）

```cpp
Int32 Width
```

簇的显示列数：空白簇按 TabWidth 展开，其余按 DisplayWidth 现算。

#### `Cluster::Space`（字段）

```cpp
bool Space = false
```

簇是否为可折叠空白（ASCII 空格或制表符），折行时据此裁剪行尾。

#### `Cluster::Wide`（字段）

```cpp
bool Wide = false
```

簇是否为宽字符（宽度至少 2 列），中英混排时据此在字间断行。

#### `Cluster::Closing`（字段）

```cpp
bool Closing = false
```

簇是否以闭合标点开头，折行时用于避免标点落在行首。

#### `WidthOf`（方法）

```cpp
inline Int32 WidthOf(const StringView& text) noexcept
```

按 DisplayWidth 的口径取显示列数（唯一的宽度来源，不做任何本地复制）。

- 参数 `text`：UTF-8 视图；空视图或 nullptr 返回 0。
- 返回：显示列数，已截断到 Int32 范围。
#### `NormalizeTabWidth`（方法）

```cpp
inline Int32 NormalizeTabWidth(Int32 tabWidth) noexcept
```

把调用方传入的制表符宽度规整为非负值，负数按 0 列处理。

- 参数 `tabWidth`：调用方给出的每制表符列数。
- 返回：不小于 0 的列数。
#### `IsClosingPunctuation`（方法）

```cpp
inline bool IsClosingPunctuation(UInt32 codePoint) noexcept
```

码点是否是「不允许出现在行首」的闭合标点。

- 参数 `codePoint`：码点值（由 CharWidth::DecodeUtf8 解出）。
- 返回：属于禁则集合时返回 true。
- 说明：覆盖范围（简化版，够终端排版用）： 中文全角 ，。、；：！？ 与 ）」』》〉】］｝； 西文 , . ; : ! ? ) ] } 与弯引号 ” ’。 未覆盖开标点（（「《 等）的行尾禁则，也未覆盖数字与单位之间的空格禁则。
#### `SplitHardLines`（方法）

```cpp
inline Collections::List<StringView> SplitHardLines(const StringView& text)
```

按 '\n' / "\r\n" / '\r' 切出硬换行后的每一行（零拷贝视图）。

- 参数 `text`：整段文本；空文本返回空列表。
- 返回：行视图列表；文本以换行结尾时最后一项是空视图。
- 说明：只切分、不折行、不去空白；"\r\n" 作为一个整体消费，避免多出空行。
#### `SegmentLine`（方法）

```cpp
inline Collections::List<Cluster> SegmentLine(const StringView& line, Int32 tabWidth)
```

把一行按字素簇切分，并预计算宽度、空白、宽字符、闭合标点四项属性。

- 参数 `line`：单行文本视图（不含换行符）。
- 参数 `tabWidth`：制表符展开列数，调用方需先规整为非负。
- 返回：簇列表；空行返回空列表。
- 说明：切点来自 GraphemeClusters::Segment（不切开 ZWJ Emoji 与组合符号）， 每个簇的宽度单独交给 DisplayWidth 计算，因此与本头其余宽度断言同源。
#### `BuildClusterRange`（方法）

```cpp
inline String BuildClusterRange(const StringView& source, const Collections::List<Cluster>& clusters, SizeType first, SizeType last)
```

按簇下标区间拼出一个 String（字节连续，直接一次拷贝）。

- 参数 `source`：源行视图，簇的下标都相对于它。
- 参数 `clusters`：该行的簇列表。
- 参数 `first`：起始簇下标（含）。
- 参数 `last`：结束簇下标（不含）。
- 返回：拼接结果；区间为空时返回空字符串。
#### `ExtendToWordEnd`（方法）

```cpp
inline SizeType ExtendToWordEnd(const Collections::List<Cluster>& clusters, SizeType start)
```

从簇下标处向后推进到「词尾」：遇到空白或宽字符边界为止。

- 参数 `clusters`：该行的簇列表。
- 参数 `start`：起点簇下标，至少会返回 start + 1。
- 返回：词尾的结束簇下标（不含）。
- 说明：供 BreakLongWords 为 false 时使用：宁可整词超宽独占一行，也不在词中间断开。
#### `CanBreakBefore`（方法）

```cpp
inline bool CanBreakBefore(const Collections::List<Cluster>& clusters, SizeType position) noexcept
```

判断能否在簇下标 position 之前断行（即 position - 1 与 position 之间）。

- 参数 `clusters`：该行的簇列表。
- 参数 `position`：候选断点，取值需落在 (0, Count()] 内。
- 返回：该处可以断行时返回 true。
- 说明：允许断行的三种情形：前一个簇是空白（词的结尾）、前一个簇是宽字符、 后一个簇是宽字符。后两条保证「没有空格的中文句子」仍能逐字折行， 而不是被当成一个永不折断的长单词。
#### `TextMetrics`（类型）

```cpp
struct TextMetrics {
```

一段文本（按硬换行分行）的行数统计结果，宽度单位一律为显示列。

#### `TextMetrics::LineCount`（字段）

```cpp
Int32 LineCount
```

硬换行切出的行数；空文本为 0，文本以换行结尾时会多算一个空行。

#### `TextMetrics::MaxLineWidth`（字段）

```cpp
Int32 MaxLineWidth
```

所有行中最宽一行的显示列数；没有任何行时为 0。

#### `TextMetrics::TotalWidth`（字段）

```cpp
Int32 TotalWidth
```

各行显示列数之和；配合 LineCount 可算平均行宽（含行尾空白所占的列）。

#### `TextMeasure`（类型）

```cpp
class TextMeasure final {
```

文本测量：把一段 UTF-8 文本换算成行数与显示列宽，'\t' 可按固定列宽展开。

- 说明：宽度口径完全来自 DisplayWidth::Of（码点级：CJK 与常见 Emoji 记 2 列）， 因此 Measure 的结果与后续 Align / AlignColumns 的补齐列数可以直接比较。 行尾空白计入宽度，这是有意的：对齐时要看到「aaa 」和「aaa」的差异。
#### `TextMeasure::TextMeasure`（方法）

```cpp
TextMeasure()
```

不允许实例化：本类只提供静态测量，实例化没有任何意义。

#### `TextMeasure::Measure`（方法）

```cpp
static TextMetrics Measure(const StringView& text)
```

统计行数、最大行宽与总宽度；'\n'、"\r\n"、'\r' 都算硬换行。

- 参数 `text`：待测文本；nullptr 视图按空串处理，返回三项全 0。
- 返回：行数 / 最大行宽 / 总宽度，单位均为显示列（制表符按 4 列展开）。
#### `TextMeasure::DisplayWidth`（方法）

```cpp
static Int32 DisplayWidth(const StringView& text, Int32 tabWidth = LayoutDetail::DefaultTabWidth)
```

计算一段文本的显示列数，其中每个 '\t' 按 tabWidth 列计入而不是 0 列。

- 参数 `text`：待测文本；可为多行，换行符本身计 0 列。
- 参数 `tabWidth`：每个制表符占用的列数；负数按 0 处理。
- 返回：显示列数（不含任何隐式补齐）。
- 说明：除制表符外，其余字符的宽度直接调用 DisplayWidth::Of 分段累加， 不在这里维护第二套宽度表。
#### `WrapMode`（类型）

```cpp
enum class WrapMode : UInt8 {
```

折行策略。

#### `NoWrap`（枚举值）

```cpp
NoWrap
```

不折行：只按原有硬换行切分，超宽的行原样保留。

#### `Wrap`（枚举值）

```cpp
Wrap
```

按列硬折：任意列位置都能断开，适合日志、无空格标识符。

#### `WrapWord`（枚举值）

```cpp
WrapWord
```

按词折行：优先在空格与宽字符边界断开，超长单词按 BreakLongWords 决定是否硬断。

#### `WrapOptions`（类型）

```cpp
struct WrapOptions {
```

折行参数。

#### `WrapOptions::MaxWidth`（字段）

```cpp
Int32 MaxWidth = 80
```

每行允许的最大显示列数；小于等于 0 时 WordWrapper 返回空列表。

#### `WrapOptions::Mode`（字段）

```cpp
WrapMode Mode = WrapMode::WrapWord
```

折行策略，默认按词折行并允许在中文等宽字符之间断开。

#### `WrapOptions::BreakLongWords`（字段）

```cpp
bool BreakLongWords = true
```

单个词宽于 MaxWidth 时是否允许硬断；false 时该词整词独占一行（允许超宽）。

#### `WrapOptions::TabWidth`（字段）

```cpp
Int32 TabWidth = LayoutDetail::DefaultTabWidth
```

每个制表符展开的列数；负数按 0 处理。

#### `WordWrapper`（类型）

```cpp
class WordWrapper final {
```

按显示列宽把文本折成多行，中英混排可用。

- 说明：断行规则（WrapWord）： 1) 优先在空白之后断开，行尾空白会被裁掉，续行开头的空白会被吞掉； 2) 没有空白的宽字符（中文 / 日文 / 全角）可以在任意两字之间断开， 因此「这是一段没有空格的中文」不会被当成一个永不折断的长单词； 3) 行首若是闭合标点（见 LayoutDetail::IsClosingPunctuation），把前一个 字符一起下移到下一行，避免出现「。」「，」打头的行； 4) 单行放不下一个簇时（例如一行 80 列的容器里塞了一个 2 列汉字但预算 只有 1 列），无论 BreakLongWords 如何都必须输出该簇，此时该行必然超宽。 所有输出行都不含行尾空白，原有的硬换行一律保留。
#### `WordWrapper::WordWrapper`（方法）

```cpp
WordWrapper()
```

不允许实例化：折行是无状态操作。

#### `WordWrapper::Wrap`（方法）

```cpp
static Collections::List<String> Wrap(const StringView& text, const WrapOptions& options)
```

把文本折成多行；每一行的显示列数保证不超过 options.MaxWidth， 唯一的例外是单个簇（或 BreakLongWords 为 false 时的单个词）本身就超宽。

- 参数 `text`：待折文本；空文本返回空列表（0 行），原硬换行保留。
- 参数 `options`：折行参数，MaxWidth 小于等于 0 时返回空列表。
- 返回：折行结果，每项都不含行尾空白与换行符。
#### `WordWrapper::WrapToText`（方法）

```cpp
static String WrapToText(const StringView& text, const WrapOptions& options)
```

折行后用 '\n' 连接成一个字符串，便于直接打印或落盘。

- 参数 `text`：待折文本。
- 参数 `options`：折行参数。
- 返回：以 '\n' 分隔的多行文本；空输入返回空字符串。
#### `TextTruncator`（类型）

```cpp
class TextTruncator final {
```

按显示宽度截断文本：尾部省略号与中间省略号两种策略。

- 说明：截断点永远落在字素簇边界上（GraphemeClusters::Segment 给出的切点）， 因此不可能把「中」字的 3 个字节切开、也不可能把 ZWJ Emoji 拆成两半； 每个候选簇的宽度用 DisplayWidth 现算，结果宽度保证不超过 maxWidth。
#### `TextTruncator::TextTruncator`（方法）

```cpp
TextTruncator()
```

不允许实例化：截断是无状态操作。

#### `TextTruncator::Truncate`（方法）

```cpp
static String Truncate(const StringView& text, Int32 maxWidth, const StringView& ellipsis = StringView("..."))
```

超出 maxWidth 时截断并在尾部追加省略号，结果显示宽度不超过 maxWidth。

- 参数 `text`：源文本；宽度已不超过 maxWidth 时原样返回。
- 参数 `maxWidth`：结果允许的最大显示列数；小于等于 0 返回空串。
- 参数 `ellipsis`：省略号文本，默认 "..."；宽度按显示列计算。
- 返回：截断后的文本。
- 说明：省略号自身宽度大于等于 maxWidth 时不再保留任何原文，而是把省略号 本身按 maxWidth 硬截断（例如 maxWidth 为 2、省略号为 "..." 时得到 ".."）。 这样返回值永远不会超宽，便于表格列对齐。
#### `TextTruncator::TruncateMiddle`（方法）

```cpp
static String TruncateMiddle(const StringView& text, Int32 maxWidth, const StringView& ellipsis = StringView("..."))
```

保留头尾、省略中间，适合路径与文件名；结果显示宽度不超过 maxWidth。

- 参数 `text`：源文本；宽度已不超过 maxWidth 时原样返回。
- 参数 `maxWidth`：结果允许的最大显示列数；小于等于 0 返回空串。
- 参数 `ellipsis`：中间省略号，默认 "..."。
- 返回：形如 "C:\Us...\x.txt" 的文本。
- 说明：去掉省略号后的预算对半分：头部多拿一列（(budget + 1) / 2），尾部拿剩下的。 头尾在字节上发生重叠（只可能出现在零宽簇边界）时直接丢弃尾部，保证不重复输出。
#### `HorizontalTextAlign`（类型）

```cpp
enum class HorizontalTextAlign : UInt8 {
```

水平对齐方式，用于按显示列补齐到固定宽度。

#### `Left`（枚举值）

```cpp
Left
```

左对齐：右侧补空格。

#### `Center`（枚举值）

```cpp
Center
```

居中：两侧补空格，奇数个空格时右侧多一个。

#### `Right`（枚举值）

```cpp
Right
```

右对齐：左侧补空格。

#### `TextAligner`（类型）

```cpp
class TextAligner final {
```

把多行文本按显示列补齐 / 拉伸 / 排成列，用于终端表格与状态面板。

- 说明：补齐列数一律用 DisplayWidth 量（与 WordWrapper 折行口径一致）， 不按字节数补齐，否则中文列会整体左移。已超宽的行不会被截断，原样返回。
#### `TextAligner::TextAligner`（方法）

```cpp
TextAligner()
```

不允许实例化：对齐是无状态操作。

#### `TextAligner::Align`（方法）

```cpp
static Collections::List<String> Align(const Collections::List<String>& lines, Int32 width, HorizontalTextAlign align)
```

把每一行补齐到 width 列：左对齐右侧补空格，居中两侧平分，右对齐左侧补空格。

- 参数 `lines`：待对齐的行（每项不含换行符）。
- 参数 `width`：目标显示列数；负数按 0 处理，已超宽的行原样返回。
- 参数 `align`：对齐方式。
- 返回：与输入等长的新行列表，每行显示宽度等于 width（原本更宽的行除外）。
#### `TextAligner::Justify`（方法）

```cpp
static Collections::List<String> Justify(const Collections::List<String>& lines, Int32 width)
```

两端对齐：把每行内部的空隙均匀撑开，使除最后一行外每行恰好 width 列。

- 参数 `lines`：段落的所有行。
- 参数 `width`：目标显示列数；小于等于 0 时原样返回拷贝。
- 返回：拉伸后的行列表；最后一行、空行、只有一个词的行保持原样。
- 说明：多余的空格从行首方向的间隙开始依次多给一列（余数分配），所以 同一行的间隙宽度差不超过 1 列，视觉上不会出现大洞。
#### `TextAligner::AlignColumns`（方法）

```cpp
static Collections::List<String> AlignColumns( const Collections::List<Collections::List<String>>& rows, Int32 columnPadding = 2)
```

把二维单元格排成对齐的表格行：每列宽度取该列所有单元格的最大显示列数， 再在列尾补 columnPadding 个空格。

- 参数 `rows`：行列表，每行是若干单元格；各行单元格数可以不同。
- 参数 `columnPadding`：列间额外空格数；负数按 0 处理。
- 返回：等长的字符串列表，每个字符串不含行尾空白。
- 说明：每行的最后一列不补空格，因此结果可以直接写进日志而不带尾随空白； 缺列的行直接结束，不会补出空洞。列起点的对齐依赖调用方使用等宽字体。
#### `PageBreak`（类型）

```cpp
struct PageBreak {
```

一页（或一段连续行）的切分结果，下标以传入的行列表为准。

#### `PageBreak::StartLine`（字段）

```cpp
SizeType StartLine
```

该页第一行在输入列表中的下标（从 0 开始）。

#### `PageBreak::LineCount`（字段）

```cpp
SizeType LineCount
```

该页包含的行数，至少为 1；所有页的 LineCount 之和等于输入总行数。

#### `TextPaginator`（类型）

```cpp
class TextPaginator final {
```

按每页行数把行列表切成若干页，并可避免标题落在页尾。

- 说明：keepWithNext 的判定是简化规则：行首（忽略前导空白）为 '#'，或行尾（忽略尾随 空白）为 ':'，视为「与下一行同页」的标题行。若这样的行恰好是某页的最后一行 且后面还有内容，就把它推到下一页，页内行数相应减一。
#### `TextPaginator::TextPaginator`（方法）

```cpp
TextPaginator()
```

不允许实例化：分页是无状态操作。

#### `TextPaginator::Paginate`（方法）

```cpp
static Collections::List<PageBreak> Paginate(const Collections::List<String>& lines, SizeType linesPerPage, bool keepWithNext = true)
```

按每页最多 linesPerPage 行切页，返回每页的起始行与行数。

- 参数 `lines`：待分页的所有行。
- 参数 `linesPerPage`：每页行数上限；为 0 时返回空列表（不抛异常）。
- 参数 `keepWithNext`：是否把标题行从页尾推到下一页；每页至少保留 1 行。
- 返回：页列表；输入为空时返回空列表。
#### `IndentedText`（类型）

```cpp
class IndentedText final {
```

行级缩进工具：统一缩进与悬挂缩进（列表项效果）。

- 说明：两种缩进都以「行」为单位处理：'0 字节的行视为空行，符合「空行不加前缀、 保留段落间距」的视觉习惯；只含空白字符的行不算空行，仍会加前缀。
#### `IndentedText::IndentedText`（方法）

```cpp
IndentedText()
```

不允许实例化：缩进是无状态操作。

#### `IndentedText::Indent`（方法）

```cpp
static String Indent(const StringView& text, const StringView& prefix, bool indentEmptyLines = false)
```

给每行加统一前缀，用于整体缩进一段文本（引用块、嵌套列表）。

- 参数 `text`：源文本，可含硬换行；空文本返回空串。
- 参数 `prefix`：每行前缀，通常为空格或 "| "，可以为空。
- 参数 `indentEmptyLines`：空行是否也加前缀；false 时保留空行原样。
- 返回：缩进后的文本，硬换行数量与原文一致（含结尾换行）。
#### `IndentedText::HangingIndent`（方法）

```cpp
static String HangingIndent(const StringView& text, Int32 width, const StringView& firstPrefix, const StringView& restPrefix)
```

悬挂缩进：首行用 firstPrefix，折行后的续行用 restPrefix，形成列表项的悬挂效果。

- 参数 `text`：源文本，可以是多段（硬换行会分别折行）。
- 参数 `width`：行的总显示列数上限，前缀宽度包含在内。
- 参数 `firstPrefix`：首行前缀，例如 "- " 或 "1. "。
- 参数 `restPrefix`：续行前缀，通常与首行前缀等宽的空格，例如 " "。
- 返回：悬挂缩进后的文本；原有的硬换行与空行都保留。
- 说明：折行预算取 width 减去两种前缀中较宽者，因此无论首行还是续行都不会因为 前缀而超宽（较窄的那种前缀会留下少量余量）。预算不足 1 列时按 1 列处理， 此时长单词会被强行折开而不是抛出错误。空行保持为空，不写前缀。
## ASL/Text/TextProcessing.h

#### `TextProcessing`（类型）

```cpp
class TextProcessing final {
```

文本处理工具集。

#### `TextProcessing::TextProcessing`（方法）

```cpp
TextProcessing()
```

构造 `TextProcessing`：按参数初始化实例。

#### `TextProcessing::SplitSentences`（方法）

```cpp
static std::vector<String> SplitSentences(StringView text)
```

分句。

- 参数 `text`：文本。
- 返回：句子列表（已去首尾空白）。
#### `TextProcessing::ToTitleCase`（方法）

```cpp
static String ToTitleCase(StringView text)
```

标题大小写。

- 参数 `text`：输入。
- 返回：转换结果。
#### `TextProcessing::ParseName`（方法）

```cpp
static void ParseName(StringView full, String& firstName, String& lastName)
```

姓名解析。

- 参数 `full`：全名。
- 参数 `firstName`：输出名。
- 参数 `lastName`：输出姓。
#### `TextProcessing::NormalizeUrl`（方法）

```cpp
static String NormalizeUrl(StringView url)
```

URL 规范化。

- 参数 `url`：URL。
- 返回：规范化结果。
#### `TextProcessing::LevenshteinDistance`（方法）

```cpp
static SizeType LevenshteinDistance(StringView left, StringView right)
```

Levenshtein 编辑距离。

- 参数 `left`：串 a。
- 参数 `right`：串 b。
- 返回：距离。
#### `TextProcessing::WrapText`（方法）

```cpp
static std::vector<String> WrapText(StringView text, SizeType width)
```

按宽度自动换行。

- 参数 `text`：文本。
- 参数 `width`：每行最大宽度。
- 返回：行列表。
## ASL/Text/TextRank.h

#### `TextRankSentence`（类型）

```cpp
struct TextRankSentence {
```

句子排序结果。

#### `TextRankSentence::Text`（字段）

```cpp
String Text
```

句子原文。

#### `TextRankSentence::Score`（字段）

```cpp
Float64 Score = 0.0
```

TextRank 分数。

#### `TextRankSentence::Order`（字段）

```cpp
Int32 Order
```

原文中的顺序（从 0 开始）。

#### `TextRank`（类型）

```cpp
class TextRank {
```

TextRank 算法实现（纯函数）。

#### `TextRank::Profile`（类型）

```cpp
struct Profile {
```

句子的分词结果（允许重复项）。

#### `TextRank::Profile::Terms`（字段）

```cpp
Collections::List<String> Terms
```

词序列。

#### `TextRank::LastComparedPairs`（方法）

```cpp
static SizeType LastComparedPairs() noexcept
```

最近一次 RankSentences 实际计算相似度的句对数。

- 返回：句对数。
#### `TextRank::LastCandidatePairs`（方法）

```cpp
static SizeType LastCandidatePairs() noexcept
```

最近一次 RankSentences 标记出的候选句对数。

- 返回：候选句对数。
#### `TextRank::BuildProfile`（方法）

```cpp
static Profile BuildProfile(StringView sentence)
```

对单个句子分词。

- 参数 `sentence`：句子。
- 返回：分词结果。
#### `TextRank::Similarity`（方法）

```cpp
static Float64 Similarity(const Profile& left, const Profile& right)
```

按 TextRank 的定义计算两个 Profile 的相似度。

- 参数 `left`：左句分词。
- 参数 `right`：右句分词。
- 返回：相似度（无共同词时为 0）。
#### `TextRank::SplitSentences`（方法）

```cpp
static Collections::List<String> SplitSentences(StringView text)
```

按标点切分句子。

- 参数 `text`：输入文本。
- 返回：句子列表（去除空白与空句）。
#### `TextRank::Tokenize`（方法）

```cpp
static Collections::List<String> Tokenize(StringView text, bool removeStopwords = true)
```

切词（ASCII 单词转小写，CJK 按码点）。

- 参数 `text`：输入文本。
- 参数 `removeStopwords`：是否移除常见英文停用词。
- 返回：词列表。
#### `TextRank::Similarity`（方法）

```cpp
static Float64 Similarity(StringView left, StringView right)
```

两句相似度（共同词 / 对数长度和）。

- 参数 `left`：句子 A。
- 参数 `right`：句子 B。
- 返回：0..1 左右的相似度。
#### `TextRank::RankSentences`（方法）

```cpp
static Collections::List<TextRankSentence> RankSentences( StringView text, Int32 maxSentences, Float64 damping = 0.85, Int32 iterations = 30)
```

句子排序（抽取式摘要，倒排索引剪枝加速）。

- 参数 `text`：输入文本。
- 参数 `maxSentences`：最多返回的句子数（<= 0 返回空）。
- 参数 `damping`：阻尼系数。
- 参数 `iterations`：迭代次数。
- 返回：按分数降序的句子。
#### `TextRank::Keywords`（方法）

```cpp
static Collections::List<String> Keywords(StringView text, Int32 maxKeywords, Int32 window = 2, Float64 damping = 0.85, Int32 iterations = 30)
```

关键词抽取（窗口共现图上的 PageRank）。

- 参数 `text`：输入文本。
- 参数 `maxKeywords`：最多返回的关键词数（<= 0 返回空）。
- 参数 `window`：共现窗口（词距）。
- 参数 `damping`：阻尼系数。
- 参数 `iterations`：迭代次数。
- 返回：按分数降序的关键词。
## ASL/Text/TextStructures.h

#### `RopeText`（类型）

```cpp
class RopeText final {
```

Rope 文本（分段数组实现）。

#### `RopeText::RopeText`（方法）

```cpp
RopeText()
```

构造空 Rope。

#### `RopeText::Append`（方法）

```cpp
void Append(StringView text)
```

拼接一段文本。

- 参数 `text`：文本。
#### `RopeText::At`（方法）

```cpp
Int32 At(SizeType index) const noexcept
```

取第 index 个字符。

- 参数 `index`：下标。
- 返回：字符码；越界返回 -1。
#### `RopeText::Length`（方法）

```cpp
SizeType Length() const noexcept
```

总长度。

#### `RopeText::ChunkCount`（方法）

```cpp
SizeType ChunkCount() const noexcept
```

分段数。

#### `RopeText::ToString`（方法）

```cpp
String ToString() const
```

导出为字符串。

#### `PieceTable`（类型）

```cpp
class PieceTable final {
```

Piece Table 文本缓冲。

#### `PieceTable::PieceTable`（方法）

```cpp
explicit PieceTable(StringView text) : original_(text)
```

构造。

- 参数 `text`：初始文本。
#### `PieceTable::Insert`（方法）

```cpp
void Insert(SizeType position, StringView text)
```

在位置插入文本。

- 参数 `position`：插入位置。
- 参数 `text`：文本。
#### `PieceTable::Erase`（方法）

```cpp
void Erase(SizeType position)
```

删除一个字符。

- 参数 `position`：位置。
#### `PieceTable::ToString`（方法）

```cpp
String ToString() const
```

导出文本。

#### `PieceTable::Length`（方法）

```cpp
SizeType Length() const noexcept
```

长度。

#### `Eertree`（类型）

```cpp
class Eertree final {
```

回文树：不同回文子串计数与出现次数统计。

#### `Eertree::Build`（方法）

```cpp
bool Build(const String& text)
```

构建回文树。

- 参数 `text`：输入串（仅小写字母 a-z）。
- 返回：全部字符合法并构建成功返回 true。
#### `Eertree::DistinctCount`（方法）

```cpp
SizeType DistinctCount() const
```

不同回文子串个数（不含两个根）。

- 返回：本质不同回文数量。
#### `Eertree::TotalOccurrences`（方法）

```cpp
UInt64 TotalOccurrences() const
```

所有不同回文子串出现次数之和。

- 返回：计数总和。
#### `Eertree::LongestLength`（方法）

```cpp
SizeType LongestLength() const
```

最长回文子串长度。

- 返回：最长回文长度；无回文返回 0。
#### `RollingHash`（类型）

```cpp
class RollingHash final {
```

双模多项式滚动哈希。

#### `RollingHash::Build`（方法）

```cpp
void Build(const String& text)
```

预处理字符串的前缀哈希。

- 参数 `text`：输入串。
#### `RollingHash::Hash1`（方法）

```cpp
UInt64 Hash1(SizeType start, SizeType length) const
```

计算子串在模 1 下的哈希。

- 参数 `start`：起点。
- 参数 `length`：长度。
- 返回：哈希值。
#### `RollingHash::Hash2`（方法）

```cpp
UInt64 Hash2(SizeType start, SizeType length) const
```

计算子串在模 2 下的哈希。

- 参数 `start`：起点。
- 参数 `length`：长度。
- 返回：哈希值。
#### `RollingHash::Equal`（方法）

```cpp
bool Equal(SizeType startA, SizeType lengthA, SizeType startB, SizeType lengthB) const
```

判断两段子串是否相等（长度必须相同）。

- 参数 `startA`：子串 A 起点。
- 参数 `lengthA`：子串 A 长度。
- 参数 `startB`：子串 B 起点。
- 参数 `lengthB`：子串 B 长度。
- 返回：相等返回 true；越界或长度不同返回 false。
#### `RollingHash::LongestCommonPrefix`（方法）

```cpp
SizeType LongestCommonPrefix(SizeType startA, SizeType startB) const
```

求两个后缀的最长公共前缀长度。

- 参数 `startA`：后缀 A 起点。
- 参数 `startB`：后缀 B 起点。
- 返回：最长公共前缀长度；起点越界返回 0。
#### `RollingHash::Length`（方法）

```cpp
SizeType Length() const noexcept
```

原串长度。

- 返回：字符串长度。
#### `PrattParser`（类型）

```cpp
class PrattParser final {
```

Pratt 表达式求值器。

#### `PrattParser::PrattParser`（方法）

```cpp
PrattParser()
```

构造 `PrattParser`：按参数初始化实例。

#### `PrattParser::Evaluate`（方法）

```cpp
static bool Evaluate(StringView text, Int64& output)
```

求值一个表达式。

- 参数 `text`：表达式文本。
- 参数 `output`：输出值。
- 返回：成功返回 true。
#### `UriParts`（类型）

```cpp
struct UriParts {
```

URI 拆分结果（组件均为输入的子视图）。

#### `UriParts::Valid`（字段）

```cpp
bool Valid = false
```

是否解析成功。

#### `UriParts::Scheme`（字段）

```cpp
StringView Scheme
```

协议（不含冒号）。

#### `UriParts::Host`（字段）

```cpp
StringView Host
```

主机名（不含 userinfo 与端口）。

#### `UriParts::Port`（字段）

```cpp
UInt16 Port
```

端口；缺省为 0。

#### `UriParts::Path`（字段）

```cpp
StringView Path
```

路径。

#### `UriParts::Query`（字段）

```cpp
StringView Query
```

查询串（不含 ?）。

#### `UriParts::Fragment`（字段）

```cpp
StringView Fragment
```

片段（不含 #）。

#### `UriParts::UserInfo`（字段）

```cpp
StringView UserInfo
```

userinfo（不含 @）。

#### `UriParser`（类型）

```cpp
class UriParser final {
```

URI 解析器。

#### `UriParser::UriParser`（方法）

```cpp
UriParser()
```

构造 `UriParser`：按参数初始化实例。

#### `UriParser::Split`（方法）

```cpp
static UriParts Split(StringView uri) noexcept
```

拆分 URI。

- 参数 `uri`：URI 文本。
- 返回：拆分结果。
#### `TomlEntry`（类型）

```cpp
struct TomlEntry {
```

一个 TOML 键值项。

#### `TomlEntry::Key`（字段）

```cpp
String Key
```

键。

#### `TomlEntry::Integer`（字段）

```cpp
Int64 Integer
```

整数值。

#### `TomlEntry::Boolean`（字段）

```cpp
bool Boolean = false
```

布尔值。

#### `TomlEntry::Text`（字段）

```cpp
String Text
```

字符串值。

#### `TomlEntry::Type`（字段）

```cpp
UInt8 Type
```

类型：0=int 1=bool 2=string。

#### `TomlLite`（类型）

```cpp
class TomlLite final {
```

TOML 扁平子集解析器。

#### `TomlLite::Parse`（方法）

```cpp
void Parse(const char* const* lines, SizeType count)
```

解析若干行。

- 参数 `lines`：行数组。
- 参数 `count`：行数。
#### `TomlLite::GetInt`（方法）

```cpp
bool GetInt(StringView key, Int64& output) const
```

取整数。

- 参数 `key`：键。
- 参数 `output`：输出。
- 返回：存在且为整数返回 true。
#### `TomlLite::GetBool`（方法）

```cpp
bool GetBool(StringView key, bool& output) const
```

取布尔。

- 参数 `key`：键。
- 参数 `output`：输出。
- 返回：存在且为布尔返回 true。
#### `TomlLite::GetString`（方法）

```cpp
StringView GetString(StringView key) const
```

取字符串。

- 参数 `key`：键。
- 返回：存在返回视图，否则空视图。
#### `TomlLite::Count`（方法）

```cpp
SizeType Count() const noexcept
```

条目数。

## ASL/Text/TitleCase.h

#### `TitleCase`（类型）

```cpp
class TitleCase final {
```

标题大小写转换工具。

#### `TitleCase::TitleCase`（方法）

```cpp
TitleCase()
```

静态类，禁止实例化。

#### `TitleCase::Apply`（方法）

```cpp
static SizeType Apply(StringView text, String& output)
```

转换为标题大小写。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
## ASL/Text/Transliteration.h

#### `BraillePattern`（类型）

```cpp
class BraillePattern final {
```

盲文点阵映射。

#### `BraillePattern::BraillePattern`（方法）

```cpp
BraillePattern()
```

构造 `BraillePattern`：按参数初始化实例。

#### `BraillePattern::Encode`（方法）

```cpp
static Int32 Encode(char letter) noexcept
```

字母转点阵位掩码。

- 参数 `letter`：小写字母。
- 返回：位掩码；非 a-z 返回 -1。
#### `BraillePattern::Decode`（方法）

```cpp
static char Decode(Int32 dots) noexcept
```

点阵位掩码转字母。

- 参数 `dots`：位掩码。
- 返回：小写字母；未知返回 0。
#### `BraillePattern::IsEmpty`（方法）

```cpp
static bool IsEmpty(Int32 dots) noexcept
```

点阵是否为空（无凸点）。

#### `CaesarCipher`（类型）

```cpp
class CaesarCipher final {
```

凯撒密码。

#### `CaesarCipher::CaesarCipher`（方法）

```cpp
CaesarCipher()
```

构造 `CaesarCipher`：按参数初始化实例。

#### `CaesarCipher::Apply`（方法）

```cpp
static String Apply(StringView text, Int32 shift)
```

按指定移位编码/解码（同一函数）。

- 参数 `text`：输入文本。
- 参数 `shift`：移位（可负）。
- 返回：结果。
#### `CaesarCipher::Rot13`（方法）

```cpp
static String Rot13(StringView text)
```

ROT13（自反）。

- 参数 `text`：输入。
- 返回：结果。
#### `MorseCode`（类型）

```cpp
class MorseCode final {
```

摩尔斯电码编解码器。

#### `MorseCode::MorseCode`（方法）

```cpp
MorseCode()
```

构造 `MorseCode`：按参数初始化实例。

#### `MorseCode::Encode`（方法）

```cpp
static String Encode(StringView text)
```

编码。

- 参数 `text`：大写字母数字串。
- 返回：点划串（空格分隔）。
#### `MorseCode::Decode`（方法）

```cpp
static String Decode(StringView text)
```

解码。

- 参数 `text`：点划串（空格分隔）。
- 返回：字符串。
#### `RomanNumeral`（类型）

```cpp
class RomanNumeral final {
```

罗马数字转换。

#### `RomanNumeral::MinValue`（字段）

```cpp
static constexpr Int32 MinValue = 1
```

可表示范围下限。

#### `RomanNumeral::MaxValue`（字段）

```cpp
static constexpr Int32 MaxValue = 3999
```

可表示范围上限（无上划线记法）。

#### `RomanNumeral::RomanNumeral`（方法）

```cpp
RomanNumeral()
```

禁用实例化，转换都是静态函数。

#### `RomanNumeral::ToRoman`（方法）

```cpp
static String ToRoman(Int32 value)
```

整数 → 罗马数字。

- 参数 `value`：1..3999。
- 返回：大写罗马数字；越界返回空串。
#### `RomanNumeral::TryParse`（方法）

```cpp
static bool TryParse(const StringView& text, Int32& value)
```

罗马数字 → 整数（大小写不敏感；接受非规范形式如 "IIII"，按加法求值）。

- 参数 `text`：罗马数字文本。
- 参数 `value`：输出整数。
- 返回：全部字符合法且非空时 true。
#### `RomanNumeral::TryParseCanonical`（方法）

```cpp
static bool TryParseCanonical(const StringView& text, Int32& value)
```

严格解析：要求规范减写形式（ToRoman 的逆运算）。

- 参数 `text`：罗马数字文本。
- 参数 `value`：输出整数。
- 返回：等于 ToRoman(value) 的规范形式时 true。
#### `Utf16Codec`（类型）

```cpp
class Utf16Codec final {
```

UTF-16 编解码器。

#### `Utf16Codec::Utf16Codec`（方法）

```cpp
Utf16Codec()
```

构造 `Utf16Codec`：按参数初始化实例。

#### `Utf16Codec::Encode`（方法）

```cpp
static SizeType Encode(UInt32 codePoint, UInt16* words)
```

码点编码为 UTF-16 字。

- 参数 `codePoint`：码点。
- 参数 `words`：输出缓冲（至少 2 个）。
- 返回：字数（1 或 2）；非法返回 0。
#### `Utf16Codec::Decode`（方法）

```cpp
static bool Decode(const UInt16* words, SizeType count, SizeType& consumed, UInt32& codePoint) noexcept
```

UTF-16 字解码为码点。

- 参数 `words`：字起始。
- 参数 `count`：可用字数。
- 参数 `consumed`：实际消费字数。
- 参数 `codePoint`：输出码点。
- 返回：成功返回 true。
## ASL/Text/TrimQuotes.h

#### `TrimQuotes`（类型）

```cpp
class TrimQuotes final {
```

成对外壳剥离工具。

#### `TrimQuotes::TrimQuotes`（方法）

```cpp
TrimQuotes()
```

静态类，禁止实例化。

#### `TrimQuotes::Unwrap`（方法）

```cpp
static bool Unwrap(StringView text, StringView& inner) noexcept
```

剥离首尾匹配的引号或括号对。

- 参数 `text`：输入文本（忽略首尾空格与制表符）。
- 参数 `inner`：输出内部视图；未配对时为裁剪后的原文。
- 返回：成功剥离一对返回 true。
#### `TrimQuotes::DeepUnwrap`（方法）

```cpp
static StringView DeepUnwrap(StringView text) noexcept
```

剥离所有可匹配的最外层成对符号，返回内部视图。

- 参数 `text`：输入文本。
- 返回：最内层文本视图。
## ASL/Text/UnderscoreTokenSplit.h

#### `UnderscoreTokenSplit`（类型）

```cpp
class UnderscoreTokenSplit final {
```

按下划线切分与归一化词元。

#### `UnderscoreTokenSplit::UnderscoreTokenSplit`（方法）

```cpp
UnderscoreTokenSplit()
```

静态类，禁止实例化。

#### `UnderscoreTokenSplit::Split`（方法）

```cpp
static Collections::List<StringView> Split(StringView text) noexcept
```

按分隔符切分并返回非空词元视图列表（零拷贝）。

- 参数 `text`：输入文本。
- 返回：词元视图列表。
#### `UnderscoreTokenSplit::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计按分隔符切分后的非空词元个数。

- 参数 `text`：输入文本。
- 返回：词元个数。
#### `UnderscoreTokenSplit::First`（方法）

```cpp
static StringView First(StringView text) noexcept
```

取首个非空词元；没有时返回空视图。

- 参数 `text`：输入文本。
- 返回：首个词元视图。
#### `UnderscoreTokenSplit::Longest`（方法）

```cpp
static StringView Longest(StringView text) noexcept
```

取最长的非空词元；长度相同时取最早出现者。

- 参数 `text`：输入文本。
- 返回：最长词元视图。
#### `UnderscoreTokenSplit::Normalize`（方法）

```cpp
static String Normalize(StringView text, char joiner) noexcept
```

把词元用指定连接符重新拼接。

- 参数 `text`：输入文本。
- 参数 `joiner`：连接字符。
- 返回：拼接后的新字符串。
## ASL/Text/Unicode.h

#### `UnicodeRange`（类型）

```cpp
struct UnicodeRange {
```

类型 `UnicodeRange`：职责与用法见下列公开成员。

#### `UnicodeRange::FirstCodePoint`（字段）

```cpp
UInt32 FirstCodePoint
```

保存 `FirstCodePoint` 的状态；类型与取值范围见声明。

#### `UnicodeRange::Length`（字段）

```cpp
UInt32 Length
```

保存 `Length` 的状态；类型与取值范围见声明。

#### `UnicodeRange::Contains`（方法）

```cpp
constexpr bool Contains(UInt32 codePoint) const noexcept
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `UnicodeRange::LastCodePoint`（方法）

```cpp
constexpr UInt32 LastCodePoint() const noexcept
```

提供 `LastCodePoint` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UnicodeRanges`（类型）

```cpp
class UnicodeRanges {
```

类型 `UnicodeRanges`：职责与用法见下列公开成员。

#### `Rune`（类型）

```cpp
struct Rune {
```

类型 `Rune`：职责与用法见下列公开成员。

#### `Rune::Value`（字段）

```cpp
UInt32 Value
```

保存 `Value` 的状态；类型与取值范围见声明。

#### `Rune::Rune`（方法）

```cpp
constexpr Rune() noexcept : Value(0)
```

提供 `Rune` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rune::Rune`（方法）

```cpp
explicit constexpr Rune(UInt32 codePoint) noexcept : Value(codePoint)
```

提供 `Rune` 相关的功能；具体语义见实现。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rune::FromCodePoint`（方法）

```cpp
static constexpr Rune FromCodePoint(UInt32 codePoint) noexcept
```

从 char32_t 构造；码点非法时得到 U+FFFD（与 .NET 的 Rune.ReplacementChar 一致）

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rune::IsValidCodePoint`（方法）

```cpp
static constexpr bool IsValidCodePoint(UInt32 codePoint) noexcept
```

判断 `IsValidCodePoint` 描述的条件是否成立。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::ReplacementChar`（方法）

```cpp
static constexpr Rune ReplacementChar() noexcept
```

提供 `ReplacementChar` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rune::IsAscii`（方法）

```cpp
constexpr bool IsAscii() const noexcept
```

判断 `IsAscii` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::IsBmp`（方法）

```cpp
constexpr bool IsBmp() const noexcept
```

判断 `IsBmp` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::Plane`（方法）

```cpp
constexpr Int32 Plane() const noexcept
```

提供 `Plane` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rune::Utf8SequenceLength`（方法）

```cpp
constexpr Int32 Utf8SequenceLength() const noexcept
```

提供 `Utf8SequenceLength` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rune::Utf16SequenceLength`（方法）

```cpp
constexpr Int32 Utf16SequenceLength() const noexcept
```

提供 `Utf16SequenceLength` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Rune::IsLetter`（方法）

```cpp
bool IsLetter() const noexcept
```

判断 `IsLetter` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::IsDigit`（方法）

```cpp
bool IsDigit() const noexcept
```

判断 `IsDigit` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::IsWhiteSpace`（方法）

```cpp
bool IsWhiteSpace() const noexcept
```

判断 `IsWhiteSpace` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::IsPunctuation`（方法）

```cpp
bool IsPunctuation() const noexcept
```

判断 `IsPunctuation` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::IsControl`（方法）

```cpp
bool IsControl() const noexcept
```

判断 `IsControl` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::IsSymbol`（方法）

```cpp
bool IsSymbol() const noexcept
```

判断 `IsSymbol` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Rune::ToUpperInvariant`（方法）

```cpp
Rune ToUpperInvariant() const noexcept
```

提供 `ToUpperInvariant` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Rune::ToLowerInvariant`（方法）

```cpp
Rune ToLowerInvariant() const noexcept
```

提供 `ToLowerInvariant` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Rune::DecodeUtf8`（方法）

```cpp
static Rune DecodeUtf8(const Byte* source, SizeType available, SizeType& consumed) noexcept
```

从 UTF-8 解码；返回 ReplacementChar 并通过 consumed 告知长度（非法时 consumed = 1）

#### `Rune::EncodeUtf8`（方法）

```cpp
Int32 EncodeUtf8(Collections::Span<Byte> destination) const noexcept
```

写入 UTF-8；返回字节数（缓冲区不足时返回 0，不写部分数据）

- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Rune::TryCreateFromUtf16`（方法）

```cpp
static bool TryCreateFromUtf16(char16_t high, char16_t low, Rune& rune) noexcept
```

代理对 → Rune

- 参数 `high`：其类型与用途由方法签名决定。
- 参数 `low`：其类型与用途由方法签名决定。
- 参数 `rune`：其类型与用途由方法签名决定。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Rune::operator`（方法）

```cpp
bool operator==(const Rune& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Rune::operator`（方法）

```cpp
bool operator!=(const Rune& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Rune::operator`（方法）

```cpp
bool operator<(const Rune& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Utf8`（类型）

```cpp
class Utf8 {
```

类型 `Utf8`：职责与用法见下列公开成员。

#### `Utf8::FromUtf16`（方法）

```cpp
static void FromUtf16(const String& source, Collections::List<Byte>& destination)
```

String → UTF-8 字节（不含 BOM）

- 参数 `source`：源对象或源数据。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `Utf8::FromUtf16`（方法）

```cpp
static Collections::List<Byte> FromUtf16(const String& source)
```

从输入构造或解析出 `FromUtf16` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8::ToUtf16`（方法）

```cpp
static String ToUtf16(Collections::Span<const Byte> source)
```

UTF-8 字节 → String（非法序列按 U+FFFD 替换）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Utf8::RuneCount`（方法）

```cpp
static SizeType RuneCount(Collections::Span<const Byte> source) noexcept
```

统计码点个数（代理对算一个）

- 参数 `source`：源对象或源数据。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Text/UnicodeEscapeDecode.h

#### `UnicodeEscapeDecode`（类型）

```cpp
class UnicodeEscapeDecode final {
```

JSON \uXXXX 转义序列解码工具内核。

#### `UnicodeEscapeDecode::UnicodeEscapeDecode`（方法）

```cpp
UnicodeEscapeDecode()
```

静态类，禁止实例化。

#### `UnicodeEscapeDecode::HexValue`（方法）

```cpp
static bool HexValue(char ch, UInt32& value) noexcept
```

解析单个十六进制字符。

- 参数 `ch`：输入字符。
- 参数 `value`：输出 0..15 值。
- 返回：合法返回 true。
#### `UnicodeEscapeDecode::Decode`（方法）

```cpp
static bool Decode(StringView text, String& output)
```

把 \uXXXX 与代理对解码为 UTF-8。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：转义序列合法返回 true。
## ASL/Text/UnicodeString.h

#### `ReplacementCodePoint`（字段）

```cpp
inline constexpr UInt32 ReplacementCodePoint = 0xFFFD
```

Unicode 替换字符（U+FFFD），非法输入的统一替身

#### `IsSurrogateCodePoint`（方法）

```cpp
inline constexpr bool IsSurrogateCodePoint(UInt32 codePoint) noexcept
```

是否为代理项码点（UTF-16 的 D800-DFFF，不能单独编码为 UTF-8/UTF-32）

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsValidCodePoint`（方法）

```cpp
inline constexpr bool IsValidCodePoint(UInt32 codePoint) noexcept
```

判断 `IsValidCodePoint` 描述的条件是否成立。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `DecodeCodePoint`（方法）

```cpp
inline SizeType DecodeCodePoint(const CharT* text, SizeType available, UInt32& codePoint) noexcept
```

解码一个码点。 返回消耗的字符数（对 CharT 而言），**永远 >= 1**（除非 available == 0）， 所以调用方可以无条件 `index += consumed` 推进。非法序列统一给出 U+FFFD，并只吞掉能确定属于这个非法序列的那几个单元。

#### `EncodeCodePoint`（方法）

```cpp
inline SizeType EncodeCodePoint(UInt32 codePoint, CharT* destination) noexcept
```

把一个码点编码成目标字符类型；返回写入的单元数（UTF-8 最多 4，UTF-16 最多 2） 调用方必须提供至少 4 个 CharT 的落点（UTF-16 只会用前 2 个）。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 参数 `destination`：目标对象或目标缓冲区。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsAscii`（方法）

```cpp
inline bool IsAscii(const CharT* text, SizeType length) noexcept
```

整串是否全为 ASCII（<= 0x7F）。 8 路展开，编译器会向量化；命中第一个非 ASCII 立刻返回。 这是跨宽度转换的快速闸门：标识符、JSON 键、文件名、日志大多纯 ASCII， 走"逐字符提升/截断"比走码点状态机快一个数量级。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `IsAscii`（方法）

```cpp
inline bool IsAscii(const BasicString<CharT>& value) noexcept
```

判断 `IsAscii` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConvertString`（方法）

```cpp
inline BasicString<ToChar> ConvertString(const FromChar* text, SizeType length)
```

整串转换（任意字符宽度 -> 任意字符宽度） 先按源编码解码成码点，再按目标编码写出。同宽度时原样返回（零解码）。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConvertString`（方法）

```cpp
inline BasicString<ToChar> ConvertString(const BasicString<FromChar>& value)
```

执行 `ConvertString` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToUtf8`（方法）

```cpp
inline U8String ToUtf8(const CharT* text, SizeType length)
```

执行 `ToUtf8` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToUtf8`（方法）

```cpp
inline U8String ToUtf8(const BasicString<CharT>& value)
```

执行 `ToUtf8` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToUtf16`（方法）

```cpp
inline U16String ToUtf16(const CharT* text, SizeType length)
```

转成平台上的 UTF-16 字符串。 Windows 上返回 U16String = BasicString<wchar_t>，可直接交给 Win32 API； 其它平台返回 BasicString<char16_t>。要"永远 char16_t"请用 ToChar16。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToUtf16`（方法）

```cpp
inline U16String ToUtf16(const BasicString<CharT>& value)
```

执行 `ToUtf16` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToUtf32`（方法）

```cpp
inline U32String ToUtf32(const CharT* text, SizeType length)
```

执行 `ToUtf32` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToUtf32`（方法）

```cpp
inline U32String ToUtf32(const BasicString<CharT>& value)
```

执行 `ToUtf32` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToChar16`（方法）

```cpp
inline Char16String ToChar16(const CharT* text, SizeType length)
```

宽度确定的 UTF-16：网络协议 / 文件格式 / 跨平台序列化用这个

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToChar16`（方法）

```cpp
inline Char16String ToChar16(const BasicString<CharT>& value)
```

执行 `ToChar16` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToChar32`（方法）

```cpp
inline Char32String ToChar32(const CharT* text, SizeType length)
```

宽度确定的 UTF-32

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToChar32`（方法）

```cpp
inline Char32String ToChar32(const BasicString<CharT>& value)
```

执行 `ToChar32` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToWide`（方法）

```cpp
inline WString ToWide(const CharT* text, SizeType length)
```

平台宽字符串：Windows 上是 UTF-16，Unix 上是 UTF-32（由 sizeof(wchar_t) 决定）

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ToWide`（方法）

```cpp
inline WString ToWide(const BasicString<CharT>& value)
```

执行 `ToWide` 定义的操作；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IsValidString`（方法）

```cpp
inline bool IsValidString(const CharT* text, SizeType length) noexcept
```

严格校验：整串都能解码成合法码点才返回 true 与 ConvertString 的"宽容"口径相反，用于边界检查（例如验证外部输入、 或者在解码前先判断要不要走严格路径）。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `IsValidString`（方法）

```cpp
inline bool IsValidString(const BasicString<CharT>& value) noexcept
```

判断 `IsValidString` 描述的条件是否成立。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Text/UnifiedDiff.h

#### `DiffHunk`（类型）

```cpp
struct DiffHunk final {
```

一个统一差分块：带行号、行数与 ' '/ '-' / '+' 标记。

- 说明：hunk 行字符串拥有其数据，不依赖输入缓冲区生命周期。
#### `DiffHunk::OldStart`（字段）

```cpp
SizeType OldStart
```

旧序列起始行号；OldCount 为 0 时是插入点之前的行数。

#### `DiffHunk::OldCount`（字段）

```cpp
SizeType OldCount
```

旧序列中被覆盖的行数。

#### `DiffHunk::NewStart`（字段）

```cpp
SizeType NewStart
```

新序列起始行号；NewCount 为 0 时是插入点之前的行数。

#### `DiffHunk::NewCount`（字段）

```cpp
SizeType NewCount
```

新序列中被覆盖的行数。

#### `DiffHunk::Lines`（字段）

```cpp
Collections::List<String> Lines
```

每行带一个 ' '/ '-' / '+' 前缀的拥有型文本。

#### `UnifiedDiff`（类型）

```cpp
class UnifiedDiff final {
```

行级统一差分工具：Myers 编辑脚本 → 合并 hunk → 文本化 → 严格回应用。

- 说明：无状态工具类；所有入口均为静态函数。构造被禁止。输入的行序列只被 读取，返回的 `DiffHunk` 持有的是独立拷贝。
#### `UnifiedDiff::UnifiedDiff`（方法）

```cpp
UnifiedDiff()
```

禁止构造：本类只提供静态算法入口。

#### `UnifiedDiff::Create`（方法）

```cpp
static Collections::List<DiffHunk> Create( const Collections::List<String>& oldLines, const Collections::List<String>& newLines, UInt32 context = 3)
```

比较两组行，生成统一差分 hunk 列表。

- 参数 `oldLines`：旧行序列。
- 参数 `newLines`：新行序列。
- 参数 `context`：每个 hunk 改动前后保留的上下文行数，默认 3。
- 返回：hunk 列表（按行序排列）；两侧完全相同时返回空列表。相邻改动之间 的相等行数不超过 `2 * context` 时合并进同一个 hunk。
- 说明：Myers 内核把相同内容作为 context，其余操作作为 Delete 或 Insert。随后 Create 将 视图片段拷贝到拥有型 hunk 行，结果与输入缓冲生命周期无关。
#### `UnifiedDiff::ToText`（方法）

```cpp
static String ToText(const Collections::List<DiffHunk>& hunks)
```

把 hunk 列表格式化为标准 unified diff 文本（仅含 hunk 头与正文）。

- 参数 `hunks`：由 `Create` 得到的 hunk 列表。
- 返回：每个 hunk 以 `@@ -a,b +c,d @@\n` 开头，后跟逐行正文（含首字符 标记），每行以 '\n' 结尾； 为空时返回空串。
- 说明：不包含 `---` / `+++` 文件名头：那属于调用方的职责。行号与行数 直接取自 `DiffHunk` 的四个字段，空侧的 0 行号按 GNU diff 惯例输出。
#### `UnifiedDiff::Apply`（方法）

```cpp
static bool Apply(const Collections::List<String>& oldLines, const Collections::List<DiffHunk>& hunks, Collections::List<String>& result)
```

把 hunk 严格应用到旧行序列，还原出新的行序列。

- 参数 `oldLines`：旧行序列。
- 参数 `hunks`：要应用的 hunk 列表。
- 参数 `result`：成功时写入还原后的行序列；失败时保持原样（不写入任何内容）。
- 返回：全部校验通过返回 true，任何不一致返回 false。
- 说明：校验项包括：hunk 头部行号与当前位置一致、头部行数与正文标记 数量一致、标记本身合法、' ' 与 '-' 行的文本与旧序列对应行逐字 相等。hunk 之间未被覆盖的旧行原样拷贝。'+' 行作为权威新内容 直接写入结果，不参与文本校验（详见类级说明）。
## ASL/Text/Utf16Surrogate.h

#### `Utf16Surrogate`（类型）

```cpp
class Utf16Surrogate final {
```

UTF-16 代理对与 UTF-8 转换工具。

#### `Utf16Surrogate::Utf16Surrogate`（方法）

```cpp
Utf16Surrogate()
```

静态类，禁止实例化。

#### `Utf16Surrogate::IsHighSurrogate`（方法）

```cpp
static bool IsHighSurrogate(UInt16 value) noexcept
```

判断是否为高代理项。

- 参数 `value`：16 位码元。
- 返回：高代理项返回 true。
#### `Utf16Surrogate::IsLowSurrogate`（方法）

```cpp
static bool IsLowSurrogate(UInt16 value) noexcept
```

判断是否为低代理项。

- 参数 `value`：16 位码元。
- 返回：低代理项返回 true。
#### `Utf16Surrogate::Encode`（方法）

```cpp
static SizeType Encode(UInt32 codePoint, UInt16 units[2]) noexcept
```

把 Unicode 码点编码为 1-2 个 UTF-16 码元。

- 参数 `codePoint`：Unicode 码点。
- 参数 `units`：输出至少 2 个码元的数组。
- 返回：写入码元数；非法码点返回 0。
#### `Utf16Surrogate::Decode`（方法）

```cpp
static bool Decode(const UInt16* units, SizeType count, UInt32& codePoint, SizeType& consumed) noexcept
```

从 UTF-16 码元解码一个码点。

- 参数 `units`：码元数组。
- 参数 `count`：码元数量。
- 参数 `codePoint`：输出码点。
- 参数 `consumed`：输出消耗码元数。
- 返回：合法返回 true。
#### `Utf16Surrogate::ToUtf8`（方法）

```cpp
static SizeType ToUtf8(const UInt16* units, SizeType count, String& output)
```

把 UTF-16 码元序列转换为 UTF-8 文本。

- 参数 `units`：码元数组。
- 参数 `count`：码元数量。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数；含非法代理项返回 0 并清空。
## ASL/Text/Utf8Boundary.h

#### `Utf8Boundary`（类型）

```cpp
class Utf8Boundary final {
```

UTF-8 码点边界工具工具。

#### `Utf8Boundary::Utf8Boundary`（方法）

```cpp
Utf8Boundary()
```

静态类，禁止实例化。

#### `Utf8Boundary::BytesForCodePoints`（方法）

```cpp
static SizeType BytesForCodePoints(StringView text, SizeType codePoints) noexcept
```

计算前指定码点数占用的字节数。

- 参数 `text`：UTF-8 字节文本。
- 参数 `codePoints`：码点数量。
- 返回：字节数。
#### `Utf8Boundary::TruncateToCodePoints`（方法）

```cpp
static StringView TruncateToCodePoints(StringView text, SizeType codePoints) noexcept
```

截取前指定码点数的视图。

- 参数 `text`：UTF-8 字节文本。
- 参数 `codePoints`：码点数量。
- 返回：截取后的视图。
#### `Utf8Boundary::TruncateBytes`（方法）

```cpp
static StringView TruncateBytes(StringView text, SizeType maxBytes) noexcept
```

按最大字节数截断，不切断 UTF-8 码点。

- 参数 `text`：UTF-8 字节文本。
- 参数 `maxBytes`：最大字节数。
- 返回：截取后的视图。
#### `Utf8Boundary::NextBoundary`（方法）

```cpp
static SizeType NextBoundary(StringView text, SizeType offset) noexcept
```

求偏移所在码点的下一个码点边界。

- 参数 `text`：UTF-8 字节文本。
- 参数 `offset`：当前偏移。
- 返回：下一个边界偏移（不超过文本长度）。
#### `Utf8Boundary::IsBoundary`（方法）

```cpp
static bool IsBoundary(StringView text, SizeType offset) noexcept
```

判断偏移是否位于码点边界。

- 参数 `text`：UTF-8 字节文本。
- 参数 `offset`：字节偏移。
- 返回：位于边界返回 true。
## ASL/Text/Utf8PerfKernels.h

#### `Utf8PerfKernels`（类型）

```cpp
class Utf8PerfKernels final {
```

文本分类与字符扫描内核。

#### `Utf8PerfKernels::Utf8PerfKernels`（方法）

```cpp
Utf8PerfKernels()
```

静态类，禁止实例化。

#### `Utf8PerfKernels::Utf8PerfKernelsCountAsciiClasses`（方法）

```cpp
static void Utf8PerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
#### `Utf8PerfKernels::Utf8PerfKernelsCountByte`（方法）

```cpp
static SizeType Utf8PerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
#### `Utf8PerfKernels::Utf8PerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType Utf8PerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
## ASL/Text/Utf8Scan.h

#### `Utf8ScanStats`（类型）

```cpp
struct Utf8ScanStats {
```

UTF-8 扫描统计。

#### `Utf8ScanStats::Bytes`（字段）

```cpp
SizeType Bytes
```

总字节数。

#### `Utf8ScanStats::CodePoints`（字段）

```cpp
SizeType CodePoints
```

码点数（含非法序列按 1 个计）。

#### `Utf8ScanStats::AsciiCodePoints`（字段）

```cpp
SizeType AsciiCodePoints
```

其中单字节 ASCII 码点数。

#### `Utf8ScanStats::MultiByteCodePoints`（字段）

```cpp
SizeType MultiByteCodePoints
```

多字节码点数。

#### `Utf8ScanStats::InvalidSequences`（字段）

```cpp
SizeType InvalidSequences
```

非法序列个数。

#### `Utf8ScanStats::MaxCodePoint`（字段）

```cpp
UInt32 MaxCodePoint
```

观察到的最大码点。

#### `Utf8Scan`（类型）

```cpp
class Utf8Scan final {
```

UTF-8 扫描器。

#### `Utf8Scan::ReplacementCharacter`（字段）

```cpp
static constexpr UInt32 ReplacementCharacter = 0xFFFD
```

替换字符（解码失败时的常用替代值）。

#### `Utf8Scan::Utf8Scan`（方法）

```cpp
Utf8Scan()
```

静态类，禁止实例化。

#### `Utf8Scan::IsAscii`（方法）

```cpp
static bool IsAscii(StringView text) noexcept
```

是否全部为 ASCII 字节。

- 参数 `text`：文本。
- 返回：全是 < 0x80 返回 true（空文本返回 true）。
#### `Utf8Scan::Validate`（方法）

```cpp
static bool Validate(StringView text, Utf8ScanStats* stats = nullptr) noexcept
```

验证 UTF-8 并（可选）输出统计。

- 参数 `text`：文本。
- 参数 `stats`：可选统计输出。
- 返回：完全合法返回 true。
#### `Utf8Scan::CountCodePoints`（方法）

```cpp
static SizeType CountCodePoints(StringView text, bool* valid = nullptr) noexcept
```

统计码点数。

- 参数 `text`：文本。
- 参数 `valid`：可选：输出是否完全合法。
- 返回：码点数（非法序列按 1 个计）。
#### `Utf8Scan::TryDecode`（方法）

```cpp
static bool TryDecode(StringView text, SizeType& position, UInt32& codePoint) noexcept
```

从指定字节位置解码一个码点。

- 参数 `text`：文本。
- 参数 `position`：游标（成功时前进）。
- 参数 `codePoint`：输出码点。
- 返回：成功返回 true；失败时游标不变。
#### `Utf8Scan::Encode`（方法）

```cpp
static String Encode(UInt32 codePoint)
```

把码点编码为 UTF-8 字节序列。

- 参数 `codePoint`：码点（超出 U+10FFFF 或代理区时用替换字符）。
- 返回：1–4 字节的字符串。
#### `Utf8Scan::CodePointToByte`（方法）

```cpp
static SizeType CodePointToByte(StringView text, SizeType codePointIndex, bool* valid = nullptr) noexcept
```

把码点下标换算成字节偏移。

- 参数 `text`：文本。
- 参数 `codePointIndex`：码点下标（0 起）。
- 参数 `valid`：可选：输出扫描过程是否合法。
- 返回：字节偏移；越界返回 InvalidIndex。
## ASL/Text/Utf8ScanKernels.h

#### `Utf8ScanKernels`（类型）

```cpp
class Utf8ScanKernels final {
```

UTF-8 校验与码点扫描内核工具。

#### `Utf8ScanKernels::Utf8ScanKernels`（方法）

```cpp
Utf8ScanKernels()
```

静态类，禁止实例化。

#### `Utf8ScanKernels::IsValid`（方法）

```cpp
static bool IsValid(StringView text) noexcept
```

严格校验 UTF-8（拒绝超长编码、代理区与越界码点）。

- 参数 `text`：输入字节文本。
- 返回：合法返回 true。
#### `Utf8ScanKernels::CodePointCount`（方法）

```cpp
static SizeType CodePointCount(StringView text) noexcept
```

统计码点数量（按非续字节计数）。

- 参数 `text`：输入字节文本。
- 返回：码点数量。
#### `Utf8ScanKernels::SequenceLength`（方法）

```cpp
static SizeType SequenceLength(UInt8 lead) noexcept
```

根据首字节返回 UTF-8 序列长度。

- 参数 `lead`：首字节。
- 返回：1-4；非法首字节返回 0。
#### `Utf8ScanKernels::DecodeOne`（方法）

```cpp
static bool DecodeOne(StringView text, SizeType index, UInt32& codePoint, SizeType& consumed) noexcept
```

在指定偏移处解码一个 UTF-8 码点。

- 参数 `text`：输入文本。
- 参数 `index`：起始下标。
- 参数 `codePoint`：输出码点。
- 参数 `consumed`：输出消耗字节数。
- 返回：解码成功返回 true。
#### `Utf8ScanKernels::HasBom`（方法）

```cpp
static bool HasBom(StringView text) noexcept
```

判断文本是否以 UTF-8 BOM 开头。

- 参数 `text`：输入文本。
- 返回：含 BOM 返回 true。
## ASL/Text/Utf8ValidateKernels.h

#### `Utf8ValidateKernels`（类型）

```cpp
class Utf8ValidateKernels final {
```

严格 UTF-8 校验与码点计数内核内核。

#### `Utf8ValidateKernels::Utf8ValidateKernels`（方法）

```cpp
Utf8ValidateKernels()
```

静态类，禁止实例化。

#### `Utf8ValidateKernels::FirstInvalid`（方法）

```cpp
static SizeType FirstInvalid(StringView text) noexcept
```

定位首个非法 UTF-8 字节位置。

- 参数 `text`：输入文本。
- 返回：首个非法字节下标，全部合法时返回文本长度。
#### `Utf8ValidateKernels::Validate`（方法）

```cpp
static bool Validate(StringView text) noexcept
```

校验文本是否为严格合法 UTF-8。

- 参数 `text`：输入文本。
- 返回：合法返回 true。
#### `Utf8ValidateKernels::CountCodePoints`（方法）

```cpp
static SizeType CountCodePoints(StringView text) noexcept
```

统计 UTF-8 码点数量，非法序列返回 0。

- 参数 `text`：输入文本。
- 返回：码点数或 0。
## ASL/Text/WhitespaceKernels.h

#### `WhitespaceKernels`（类型）

```cpp
class WhitespaceKernels final {
```

ASCII 空白裁剪与折叠内核工具。

#### `WhitespaceKernels::WhitespaceKernels`（方法）

```cpp
WhitespaceKernels()
```

静态类，禁止实例化。

#### `WhitespaceKernels::Trim`（方法）

```cpp
static StringView Trim(StringView text) noexcept
```

去除首尾 ASCII 空白并返回视图。

- 参数 `text`：输入文本。
- 返回：裁剪后的视图。
#### `WhitespaceKernels::TrimLeft`（方法）

```cpp
static StringView TrimLeft(StringView text) noexcept
```

去除开头 ASCII 空白。

- 参数 `text`：输入文本。
- 返回：裁剪后的视图。
#### `WhitespaceKernels::TrimRight`（方法）

```cpp
static StringView TrimRight(StringView text) noexcept
```

去除结尾 ASCII 空白。

- 参数 `text`：输入文本。
- 返回：裁剪后的视图。
#### `WhitespaceKernels::Collapse`（方法）

```cpp
static SizeType Collapse(StringView text, String& output)
```

把连续 ASCII 空白折叠为单个空格并裁剪首尾。

- 参数 `text`：输入文本。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `WhitespaceKernels::Count`（方法）

```cpp
static SizeType Count(StringView text) noexcept
```

统计 ASCII 空白字符数量。

- 参数 `text`：输入文本。
- 返回：空白字节数。
## ASL/Text/WhitespaceMaskScan.h

#### `WhitespaceMaskScan`（类型）

```cpp
class WhitespaceMaskScan final {
```

ASCII 空白判定与边界扫描。

- 说明：空白集合用 4 个 64 位掩码表示，判定是一次移位加按位与； 掩码常驻寄存器，比逐字符比较多个区间更省分支。
#### `WhitespaceMaskScan::WhitespaceMaskScan`（方法）

```cpp
WhitespaceMaskScan()
```

静态类，禁止实例化。

#### `WhitespaceMaskScan::IsWhitespace`（方法）

```cpp
static bool IsWhitespace(char ch) noexcept
```

判断字节是否为 ASCII 空白。

- 参数 `ch`：输入字节。
- 返回：是空白返回 true。
#### `WhitespaceMaskScan::SkipLeading`（方法）

```cpp
static SizeType SkipLeading(const char* text, SizeType length) noexcept
```

从左向右跳过空白，返回第一个非空白位置。

- 参数 `text`：文本。
- 参数 `length`：长度。
- 返回：首个非空白下标（可能等于 length）。
#### `WhitespaceMaskScan::TrimEnd`（方法）

```cpp
static SizeType TrimEnd(const char* text, SizeType length) noexcept
```

从右向左跳过空白，返回尾部之后的长度。

- 参数 `text`：文本。
- 参数 `length`：长度。
- 返回：去掉尾部空白后的长度。
#### `WhitespaceMaskScan::Count`（方法）

```cpp
static SizeType Count(const char* text, SizeType length) noexcept
```

统计空白字节个数。

- 参数 `text`：文本。
- 参数 `length`：长度。
- 返回：空白个数。
#### `WhitespaceMaskScan::IsAllWhitespace`（方法）

```cpp
static bool IsAllWhitespace(const char* text, SizeType length) noexcept
```

判断文本是否全部由空白组成。

- 参数 `text`：文本。
- 参数 `length`：长度。
- 返回：全空白（含空串）返回 true。
## ASL/Text/WordBoundaryScan.h

#### `WordBoundaryScan`（类型）

```cpp
class WordBoundaryScan final {
```

ASCII 单词边界定位与计数。

- 说明：单词字符定义为字母、数字与下划线；边界判定只看"当前是否单词字符 且前一个不是"，因此单遍扫描即可计数，不需要分词与分配。
#### `WordBoundaryScan::WordBoundaryScan`（方法）

```cpp
WordBoundaryScan()
```

静态类，禁止实例化。

#### `WordBoundaryScan::IsWordChar`（方法）

```cpp
static bool IsWordChar(char ch) noexcept
```

是否单词字符。

- 参数 `ch`：字符。
- 返回：是单词字符返回 true。
#### `WordBoundaryScan::CountWords`（方法）

```cpp
static SizeType CountWords(const char* text, SizeType length) noexcept
```

统计单词个数。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 返回：单词个数。
#### `WordBoundaryScan::NextWordStart`（方法）

```cpp
static SizeType NextWordStart(const char* text, SizeType length, SizeType from) noexcept
```

从 from 起找下一个单词的起点。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `from`：起始偏移。
- 返回：单词起点；没有则返回 length。
#### `WordBoundaryScan::NextWordEnd`（方法）

```cpp
static SizeType NextWordEnd(const char* text, SizeType length, SizeType from) noexcept
```

从 from 起找当前或下一个单词的结束位置。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 参数 `from`：起始偏移。
- 返回：单词结束偏移（不含）；没有则返回 length。
#### `WordBoundaryScan::LongestWord`（方法）

```cpp
static SizeType LongestWord(const char* text, SizeType length) noexcept
```

统计最长单词长度。

- 参数 `text`：文本。
- 参数 `length`：字节数。
- 返回：最长单词长度。
## ASL/Text/WordCensor.h

#### `WordCensor`（类型）

```cpp
class WordCensor final {
```

禁用词屏蔽工具工具。

#### `WordCensor::WordCensor`（方法）

```cpp
WordCensor()
```

静态类，禁止实例化。

#### `WordCensor::IsBanned`（方法）

```cpp
static bool IsBanned(StringView word, StringView banned) noexcept
```

判断单个词是否命中禁用词列表（空白或逗号分隔，忽略大小写）。

- 参数 `word`：待判定单词。
- 参数 `banned`：禁用词列表。
- 返回：命中返回 true。
#### `WordCensor::Apply`（方法）

```cpp
static SizeType Apply(StringView text, StringView banned, char mask, String& output)
```

对文本中命中的词按相同长度替换为掩码字符。

- 参数 `text`：输入文本。
- 参数 `banned`：禁用词列表。
- 参数 `mask`：掩码字符。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `WordCensor::CountBanned`（方法）

```cpp
static SizeType CountBanned(StringView text, StringView banned) noexcept
```

统计数据中命中禁用词的次数。

- 参数 `text`：输入文本。
- 参数 `banned`：禁用词列表。
- 返回：命中次数。
#### `WordCensor::ContainsBanned`（方法）

```cpp
static bool ContainsBanned(StringView text, StringView banned) noexcept
```

判断文本中是否存在命中禁用词的单词。

- 参数 `text`：输入文本。
- 参数 `banned`：禁用词列表。
- 返回：存在返回 true。
## ASL/Text/WordFrequency.h

#### `WordFrequencyEntry`（类型）

```cpp
struct WordFrequencyEntry {
```

词频条目。

#### `WordFrequencyEntry::Word`（字段）

```cpp
String Word
```

小写单词。

#### `WordFrequencyEntry::Count`（字段）

```cpp
SizeType Count
```

出现次数。

#### `WordFrequency`（类型）

```cpp
class WordFrequency final {
```

词频统计工具（ASCII 字母数字连续串为词）。

#### `WordFrequency::WordFrequency`（方法）

```cpp
WordFrequency()
```

静态类，禁止实例化。

#### `WordFrequency::Count`（方法）

```cpp
static SizeType Count(StringView text, Collections::List<WordFrequencyEntry>& result)
```

统计词频并按次数降序、单词升序排列。

- 参数 `text`：输入文本。
- 参数 `result`：输出条目列表（先清空）。
- 返回：不同单词数量。
#### `WordFrequency::TopK`（方法）

```cpp
static SizeType TopK(StringView text, SizeType k, Collections::List<WordFrequencyEntry>& result)
```

统计并取前 k 个高频词。

- 参数 `text`：输入文本。
- 参数 `k`：最大返回数量。
- 参数 `result`：输出条目列表（先清空）。
- 返回：实际返回数量。
## ASL/Text/WordScanKernels.h

#### `WordScanKernels`（类型）

```cpp
class WordScanKernels final {
```

ASCII 单词边界扫描内核内核。

#### `WordScanKernels::WordScanKernels`（方法）

```cpp
WordScanKernels()
```

静态类，禁止实例化。

#### `WordScanKernels::IsWordChar`（方法）

```cpp
static bool IsWordChar(char ch) noexcept
```

判断 ASCII 字母或数字。

- 参数 `ch`：待判断字符。
- 返回：属于单词字符返回 true。
#### `WordScanKernels::CountWords`（方法）

```cpp
static SizeType CountWords(StringView text) noexcept
```

统计连续单词段数量。

- 参数 `text`：输入文本。
- 返回：单词数量。
#### `WordScanKernels::WordBounds`（方法）

```cpp
static bool WordBounds(StringView text, SizeType index, SizeType& start, SizeType& length) noexcept
```

获取零基第 index 个单词的边界。

- 参数 `text`：输入文本。
- 参数 `index`：单词序号。
- 参数 `start`：输出起始偏移。
- 参数 `length`：输出长度。
- 返回：存在该单词返回 true。
#### `WordScanKernels::LongestWordLength`（方法）

```cpp
static SizeType LongestWordLength(StringView text) noexcept
```

求最长单词长度。

- 参数 `text`：输入文本。
- 返回：最长单词字节数。
## ASL/Text/Encodings/WebEncoders.h

#### `TextEncoderSettings`（类型）

```cpp
class TextEncoderSettings {
```

类型 `TextEncoderSettings`：职责与用法见下列公开成员。

#### `TextEncoderSettings::TextEncoderSettings`（方法）

```cpp
TextEncoderSettings() : allowAll(true)
```

提供 `TextEncoderSettings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::AllowRange`（方法）

```cpp
void AllowRange(UnicodeRange range)
```

只允许给定区间（多次调用是并集）

- 参数 `range`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::AllowRanges`（方法）

```cpp
void AllowRanges(const Collections::List<UnicodeRange>& ranges)
```

提供 `AllowRanges` 相关的功能；具体语义见实现。

- 参数 `ranges`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::AllowCharacter`（方法）

```cpp
void AllowCharacter(UInt32 codePoint)
```

提供 `AllowCharacter` 相关的功能；具体语义见实现。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::ForbidRange`（方法）

```cpp
void ForbidRange(UnicodeRange range)
```

提供 `ForbidRange` 相关的功能；具体语义见实现。

- 参数 `range`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::ForbidCharacter`（方法）

```cpp
void ForbidCharacter(UInt32 codePoint)
```

提供 `ForbidCharacter` 相关的功能；具体语义见实现。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::AllowsAll`（方法）

```cpp
bool AllowsAll() const noexcept
```

是否"默认全允许"（没有任何白名单限制）

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoderSettings::IsAllowed`（方法）

```cpp
bool IsAllowed(UInt32 codePoint) const
```

判断 `IsAllowed` 描述的条件是否成立。

- 参数 `codePoint`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `TextEncoder`（类型）

```cpp
class TextEncoder {
```

类型 `TextEncoder`：职责与用法见下列公开成员。

#### `TextEncoder::TextEncoder`（方法）

```cpp
explicit TextEncoder(const TextEncoderSettings& encoderSettings) : settings(encoderSettings)
```

提供 `TextEncoder` 相关的功能；具体语义见实现。

- 参数 `encoderSettings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoder::~TextEncoder`（方法）

```cpp
virtual ~TextEncoder()
```

提供 `~TextEncoder` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoder::TextEncoder`（方法）

```cpp
TextEncoder(const TextEncoder&)
```

构造 `TextEncoder`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const TextEncoder&`。
#### `TextEncoder::operator`（方法）

```cpp
TextEncoder& operator=(const TextEncoder&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `TextEncoder::Settings`（方法）

```cpp
const TextEncoderSettings& Settings() const noexcept
```

提供 `Settings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoder::Encode`（方法）

```cpp
virtual String Encode(const String& value) const
```

编码后的字符串（输入是 UTF-8 的 String）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TextEncoder::MaxOutputLength`（方法）

```cpp
virtual SizeType MaxOutputLength(SizeType inputLength) const noexcept
```

输出长度的上界（用于预分配）

- 参数 `inputLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendNumericReference`（方法）

```cpp
inline void AppendNumericReference(StringBuilder& builder, UInt32 codePoint, bool html)
```

把码点写成 &#xNNNN; 形式

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `codePoint`：其类型与用途由方法签名决定。
- 参数 `html`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppendPercentEncoded`（方法）

```cpp
inline void AppendPercentEncoded(StringBuilder& builder, const char* data, SizeType length)
```

UTF-8 百分号编码（大写十六进制）

- 参数 `builder`：其类型与用途由方法签名决定。
- 参数 `data`：其类型与用途由方法签名决定。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HtmlEncoder`（类型）

```cpp
class HtmlEncoder final : public TextEncoder {
```

类型 `HtmlEncoder`：职责与用法见下列公开成员。

#### `HtmlEncoder::Default`（方法）

```cpp
static const HtmlEncoder& Default()
```

默认实例：只转义 HTML 敏感字符，其余 Unicode 原样输出

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `HtmlEncoder::Create`（方法）

```cpp
static HtmlEncoder Create(const TextEncoderSettings& encoderSettings)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `encoderSettings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HtmlEncoder::Encode`（方法）

```cpp
String Encode(const String& value) const override
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `HtmlEncoder::MaxOutputLength`（方法）

```cpp
SizeType MaxOutputLength(SizeType inputLength) const noexcept override
```

提供 `MaxOutputLength` 相关的功能；具体语义见实现。

- 参数 `inputLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JavaScriptEncoder`（类型）

```cpp
class JavaScriptEncoder final : public TextEncoder {
```

类型 `JavaScriptEncoder`：职责与用法见下列公开成员。

#### `JavaScriptEncoder::Default`（方法）

```cpp
static const JavaScriptEncoder& Default()
```

提供 `Default` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JavaScriptEncoder::UnsafeRelaxedJsonEscaping`（方法）

```cpp
static const JavaScriptEncoder& UnsafeRelaxedJsonEscaping()
```

只转义 " \ 与控制字符；输出紧凑但必须确保内容不被当作 HTML 解析

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JavaScriptEncoder::Create`（方法）

```cpp
static JavaScriptEncoder Create(const TextEncoderSettings& encoderSettings)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `encoderSettings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JavaScriptEncoder::Encode`（方法）

```cpp
String Encode(const String& value) const override
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `JavaScriptEncoder::MaxOutputLength`（方法）

```cpp
SizeType MaxOutputLength(SizeType inputLength) const noexcept override
```

提供 `MaxOutputLength` 相关的功能；具体语义见实现。

- 参数 `inputLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UrlEncoder`（类型）

```cpp
class UrlEncoder final : public TextEncoder {
```

类型 `UrlEncoder`：职责与用法见下列公开成员。

#### `UrlEncoder::Default`（方法）

```cpp
static const UrlEncoder& Default()
```

提供 `Default` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UrlEncoder::Create`（方法）

```cpp
static UrlEncoder Create(const TextEncoderSettings& encoderSettings)
```

构造并返回 `Create` 描述的新实例或结果。

- 参数 `encoderSettings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UrlEncoder::Encode`（方法）

```cpp
String Encode(const String& value) const override
```

提供 `Encode` 相关的功能；具体语义见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UrlEncoder::MaxOutputLength`（方法）

```cpp
SizeType MaxOutputLength(SizeType inputLength) const noexcept override
```

提供 `MaxOutputLength` 相关的功能；具体语义见实现。

- 参数 `inputLength`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## Extension/Text/AhoCorasick.h

#### `AcMatch`（类型）

```cpp
struct AcMatch {
```

一次多模式命中。

#### `AcMatch::Start`（字段）

```cpp
SizeType Start
```

起始字节偏移。

#### `AcMatch::Length`（字段）

```cpp
SizeType Length
```

模式字节长度。

#### `AcMatch::PatternIndex`（字段）

```cpp
SizeType PatternIndex
```

模式在添加顺序中的下标。

#### `AhoCorasick`（类型）

```cpp
class AhoCorasick final {
```

多模式匹配自动机。

#### `AhoCorasick::AhoCorasick`（方法）

```cpp
AhoCorasick()
```

构造空自动机（含根节点）。

#### `AhoCorasick::AhoCorasick`（方法）

```cpp
explicit AhoCorasick(const Collections::List<String>& patterns) : AhoCorasick()
```

以一组模式构造并立即构建。

- 参数 `patterns`：模式列表。
#### `AhoCorasick::AddPattern`（方法）

```cpp
bool AddPattern(const String& pattern)
```

添加一个模式（空串与重复模式拒绝）。

- 参数 `pattern`：模式文本。
- 返回：添加成功时 true。
#### `AhoCorasick::Build`（方法）

```cpp
bool Build()
```

构建失败链接（添加模式后必须调用）。

- 返回：成功时 true。
#### `AhoCorasick::IsBuilt`（方法）

```cpp
bool IsBuilt() const noexcept
```

是否已构建。

- 返回：已构建时 true。
#### `AhoCorasick::PatternCount`（方法）

```cpp
SizeType PatternCount() const noexcept
```

模式数量。

- 返回：数量。
#### `AhoCorasick::Clear`（方法）

```cpp
void Clear()
```

清空自动机（保留根节点）。

#### `AhoCorasick::FindAll`（方法）

```cpp
Collections::List<AcMatch> FindAll(const String& text) const
```

找出全部命中（含重叠）。

- 参数 `text`：文本。
- 返回：按起点升序、同起点长模式在前的命中列表。
#### `AhoCorasick::FindNonOverlapping`（方法）

```cpp
Collections::List<AcMatch> FindNonOverlapping(const String& text) const
```

找出不重叠的命中（同起点取最长）。

- 参数 `text`：文本。
- 返回：从左到右的命中列表。
#### `AhoCorasick::ContainsAny`（方法）

```cpp
bool ContainsAny(const String& text) const
```

文本是否包含任一模式。

- 参数 `text`：文本。
- 返回：包含时 true。
## Extension/Text/CaseConverter.h

#### `NamingStyle`（类型）

```cpp
enum class NamingStyle : UInt8 {
```

目标命名风格。

#### `Camel`（枚举值）

```cpp
Camel
```

camelCase。

#### `Pascal`（枚举值）

```cpp
Pascal
```

PascalCase。

#### `Snake`（枚举值）

```cpp
Snake
```

snake_case。

#### `Kebab`（枚举值）

```cpp
Kebab
```

kebab-case。

#### `ScreamingSnake`（枚举值）

```cpp
ScreamingSnake
```

SCREAMING_SNAKE_CASE。

#### `CaseConverter`（类型）

```cpp
class CaseConverter final {
```

标识符命名风格转换。

#### `CaseConverter::Split`（方法）

```cpp
static Collections::List<String> Split(const String& text)
```

把标识符拆成词序列。

- 参数 `text`：原文。
- 返回：词列表。
#### `CaseConverter::Convert`（方法）

```cpp
static String Convert(const String& text, NamingStyle style)
```

转换为指定命名风格。

- 参数 `text`：原文。
- 参数 `style`：目标风格。
- 返回：转换结果；无词时返回空串。
#### `CaseConverter::ToCamelCase`（方法）

```cpp
static String ToCamelCase(const String& text)
```

转 camelCase。

- 参数 `text`：原文。
- 返回：结果。
#### `CaseConverter::ToPascalCase`（方法）

```cpp
static String ToPascalCase(const String& text)
```

转 PascalCase。

- 参数 `text`：原文。
- 返回：结果。
#### `CaseConverter::ToSnakeCase`（方法）

```cpp
static String ToSnakeCase(const String& text)
```

转 snake_case。

- 参数 `text`：原文。
- 返回：结果。
#### `CaseConverter::ToKebabCase`（方法）

```cpp
static String ToKebabCase(const String& text)
```

转 kebab-case。

- 参数 `text`：原文。
- 返回：结果。
#### `CaseConverter::ToScreamingSnakeCase`（方法）

```cpp
static String ToScreamingSnakeCase(const String& text)
```

转 SCREAMING_SNAKE_CASE。

- 参数 `text`：原文。
- 返回：结果。
#### `CaseConverter::ToTitleCase`（方法）

```cpp
static String ToTitleCase(const String& text)
```

转空格分隔的 Title Case。

- 参数 `text`：原文。
- 返回：结果。
## Extension/Text/Diff3.h

#### `MergeChunkKind`（类型）

```cpp
enum class MergeChunkKind : UInt8 {
```

合并块类型。

#### `Unchanged`（枚举值）

```cpp
Unchanged
```

未修改的 base 内容。

#### `OursOnly`（枚举值）

```cpp
OursOnly
```

只有 ours 修改。

#### `TheirsOnly`（枚举值）

```cpp
TheirsOnly
```

只有 theirs 修改。

#### `BothSame`（枚举值）

```cpp
BothSame
```

双方都改但结果相同。

#### `Conflict`（枚举值）

```cpp
Conflict
```

双方修改不同，产生冲突。

#### `MergeChunk`（类型）

```cpp
struct MergeChunk {
```

一个合并块。

#### `MergeChunk::Kind`（字段）

```cpp
MergeChunkKind Kind = MergeChunkKind::Unchanged
```

块类型。

#### `MergeChunk::BaseLines`（字段）

```cpp
Collections::List<String> BaseLines
```

base 中对应的行。

#### `MergeChunk::OursLines`（字段）

```cpp
Collections::List<String> OursLines
```

ours 侧的结果行。

#### `MergeChunk::TheirsLines`（字段）

```cpp
Collections::List<String> TheirsLines
```

theirs 侧的结果行。

#### `MergeResult`（类型）

```cpp
struct MergeResult {
```

三方合并结果。

#### `MergeResult::Merged`（字段）

```cpp
String Merged
```

合并后的文本（冲突时含标记）。

#### `MergeResult::HasConflicts`（字段）

```cpp
bool HasConflicts = false
```

是否产生冲突。

#### `MergeResult::ConflictCount`（字段）

```cpp
SizeType ConflictCount
```

冲突块数量。

#### `MergeResult::Chunks`（字段）

```cpp
Collections::List<MergeChunk> Chunks
```

全部合并块（按出现顺序）。

#### `Diff3`（类型）

```cpp
class Diff3 final {
```

基于行的三方合并。

#### `Diff3::SplitLines`（方法）

```cpp
static Collections::List<String> SplitLines(const String& text)
```

按 LF 切分文本（去除行尾 CR，末尾换行不产生空行）。

- 参数 `text`：文本。
- 返回：行列表。
#### `Diff3::JoinLines`（方法）

```cpp
static String JoinLines(const Collections::List<String>& lines)
```

用 LF 连接行。

- 参数 `lines`：行。
- 返回：文本。
#### `Diff3::Merge`（方法）

```cpp
static MergeResult Merge(const Collections::List<String>& base, const Collections::List<String>& ours, const Collections::List<String>& theirs, const String& oursLabel = String("ours"), const String& theirsLabel = String("theirs"))
```

三方合并行序列。

- 参数 `base`：共同祖先。
- 参数 `ours`：本地修改。
- 参数 `theirs`：对方修改。
- 参数 `oursLabel`：冲突标记中的本地标签。
- 参数 `theirsLabel`：冲突标记中的对方标签。
- 返回：合并结果。
#### `Diff3::MergeText`（方法）

```cpp
static MergeResult MergeText(const String& baseText, const String& oursText, const String& theirsText, const String& oursLabel = String("ours"), const String& theirsLabel = String("theirs"))
```

三方合并文本（按行）。

- 参数 `baseText`：共同祖先文本。
- 参数 `oursText`：本地文本。
- 参数 `theirsText`：对方文本。
- 参数 `oursLabel`：本地标签。
- 参数 `theirsLabel`：对方标签。
- 返回：合并结果。
## Extension/Text/InvertedIndex.h

#### `RetrievalMode`（类型）

```cpp
enum class RetrievalMode : UInt8 {
```

相关性打分模型。

#### `Bm25`（枚举值）

```cpp
Bm25
```

BM25（默认，k1=1.2、b=0.75）。

#### `TfIdf`（枚举值）

```cpp
TfIdf
```

TF-IDF 变体。

#### `SearchHit`（类型）

```cpp
struct SearchHit {
```

一条检索命中。

#### `SearchHit::DocumentId`（字段）

```cpp
String DocumentId
```

文档 ID。

#### `SearchHit::Score`（字段）

```cpp
Float64 Score = 0.0
```

相关性分数（非负）。

#### `SearchHit::MatchedTerms`（字段）

```cpp
SizeType MatchedTerms
```

命中的查询词项数。

#### `InvertedIndex`（类型）

```cpp
class InvertedIndex final {
```

内存倒排索引（BM25 / TF-IDF）。

#### `InvertedIndex::InvertedIndex`（方法）

```cpp
InvertedIndex()
```

构造空索引（BM25）。

#### `InvertedIndex::InvertedIndex`（方法）

```cpp
explicit InvertedIndex(RetrievalMode mode) : mode_(mode)
```

以指定打分模型构造空索引。

- 参数 `mode`：打分模型。
#### `InvertedIndex::Tokenize`（方法）

```cpp
static Collections::List<String> Tokenize(const String& text)
```

切分为规范化词项。

- 参数 `text`：原文。
- 返回：词项列表（保持出现顺序，含重复）。
#### `InvertedIndex::AddDocument`（方法）

```cpp
bool AddDocument(const String& id, const String& text)
```

添加（或覆盖）一篇文档。

- 参数 `id`：文档 ID，不能为空。
- 参数 `text`：正文；空文本会登记为长度 0 的文档。
- 返回：ID 合法时 true。
#### `InvertedIndex::RemoveDocument`（方法）

```cpp
bool RemoveDocument(const String& id)
```

删除一篇文档。

- 参数 `id`：文档 ID。
- 返回：原本存在时 true。
#### `InvertedIndex::Contains`（方法）

```cpp
bool Contains(const String& id) const
```

是否包含文档。

- 参数 `id`：文档 ID。
- 返回：存在时 true。
#### `InvertedIndex::DocumentCount`（方法）

```cpp
SizeType DocumentCount() const noexcept
```

文档数量。

- 返回：数量。
#### `InvertedIndex::TermCount`（方法）

```cpp
SizeType TermCount() const
```

全局不同词项数量（词汇表大小）。

- 返回：数量。
#### `InvertedIndex::TokenCount`（方法）

```cpp
SizeType TokenCount() const noexcept
```

全部文档的词项总数（含重复）。

- 返回：数量。
#### `InvertedIndex::Clear`（方法）

```cpp
void Clear() noexcept
```

清空索引（保留打分参数）。

#### `InvertedIndex::SetMode`（方法）

```cpp
void SetMode(RetrievalMode mode) noexcept
```

设置打分模型。

- 参数 `mode`：模型。
#### `InvertedIndex::Mode`（方法）

```cpp
RetrievalMode Mode() const noexcept
```

当前打分模型。

- 返回：模型。
#### `InvertedIndex::SetBm25Parameters`（方法）

```cpp
bool SetBm25Parameters(Float64 k1, Float64 b)
```

设置 BM25 参数。

- 参数 `k1`：词频饱和系数，须大于 0。
- 参数 `b`：长度归一化系数，须在 0 到 1 之间。
- 返回：参数合法时 true；失败时不改动参数。
#### `InvertedIndex::Search`（方法）

```cpp
Collections::List<SearchHit> Search(const String& query, SizeType topK = 10, bool requireAllTerms = false) const
```

检索并按相关性排序。

- 参数 `query`：查询文本。
- 参数 `topK`：最多返回的命中数；0 表示全部。
- 参数 `requireAllTerms`：是否要求命中全部查询词项。
- 返回：命中列表。
## Extension/Text/Markdown.h

#### `MarkdownTable`（类型）

```cpp
struct MarkdownTable {
```

Markdown 表格描述。

#### `MarkdownTable::Headers`（字段）

```cpp
Collections::List<String> Headers
```

表头单元格。

#### `MarkdownTable::Rows`（字段）

```cpp
Collections::List<Collections::List<String>> Rows
```

数据行；每行单元格数不足时补空。

#### `MarkdownTable::Alignments`（字段）

```cpp
Collections::List<String> Alignments
```

各列对齐：left / center / right；可留空。

#### `Markdown`（类型）

```cpp
class Markdown final {
```

Markdown 片段生成。

#### `Markdown::Escape`（方法）

```cpp
static String Escape(const String& text)
```

转义会改变结构的 Markdown 字符。

- 参数 `text`：原文。
- 返回：转义文本。
#### `Markdown::InlineCode`（方法）

```cpp
static String InlineCode(const String& text)
```

生成行内代码。

- 参数 `text`：代码文本。
- 返回：行内代码片段。
#### `Markdown::Link`（方法）

```cpp
static String Link(const String& text, const String& url)
```

生成链接。

- 参数 `text`：链接文本。
- 参数 `url`：目标地址。
- 返回：链接片段。
#### `Markdown::CodeBlock`（方法）

```cpp
static String CodeBlock(const String& code, const String& language = String())
```

生成围栏代码块。

- 参数 `code`：代码。
- 参数 `language`：语言标识，可为空。
- 返回：代码块。
#### `Markdown::Heading`（方法）

```cpp
static String Heading(UInt32 level, const String& text)
```

生成标题（级别自动限制在 1 到 6）。

- 参数 `level`：标题级别。
- 参数 `text`：标题文本。
- 返回：标题行。
#### `Markdown::BulletList`（方法）

```cpp
static String BulletList(const Collections::List<String>& items)
```

生成无序列表。

- 参数 `items`：条目。
- 返回：列表文本。
#### `Markdown::OrderedList`（方法）

```cpp
static String OrderedList(const Collections::List<String>& items)
```

生成有序列表。

- 参数 `items`：条目。
- 返回：列表文本。
#### `Markdown::BlockQuote`（方法）

```cpp
static String BlockQuote(const String& text)
```

生成引用块（逐行加前缀）。

- 参数 `text`：引用内容。
- 返回：引用块。
#### `Markdown::HorizontalRule`（方法）

```cpp
static String HorizontalRule()
```

水平分隔线。

- 返回：---。
#### `Markdown::Table`（方法）

```cpp
static String Table(const MarkdownTable& table)
```

生成管道表格。

- 参数 `table`：表格描述。
- 返回：表格文本；无表头时返回空串。
#### `Markdown::StripMarkdown`（方法）

```cpp
static String StripMarkdown(const String& markdown)
```

近似剥离 Markdown 标记（用于摘要预览）。

- 参数 `markdown`：Markdown 文本。
- 返回：纯文本。
## Extension/Text/SecretMask.h

#### `SecretMask`（类型）

```cpp
class SecretMask final {
```

敏感信息脱敏工具。

#### `SecretMask::Mask`（方法）

```cpp
static String Mask(const String& text, SizeType keepLeft, SizeType keepRight, char mask = '*')
```

通用掩码。

- 参数 `text`：原文。
- 参数 `keepLeft`：左侧保留字节数。
- 参数 `keepRight`：右侧保留字节数。
- 参数 `mask`：掩码字符。
- 返回：脱敏文本。
#### `SecretMask::Email`（方法）

```cpp
static String Email(const String& email)
```

邮箱脱敏：本地部分首字符 + ***，域名保留。

- 参数 `email`：邮箱。
- 返回：脱敏邮箱。
#### `SecretMask::Phone`（方法）

```cpp
static String Phone(const String& phone)
```

手机号脱敏（前 3 后 4）。

- 参数 `phone`：号码。
- 返回：脱敏号码。
#### `SecretMask::IdCard`（方法）

```cpp
static String IdCard(const String& id)
```

身份证脱敏（前 6 后 4）。

- 参数 `id`：证件号。
- 返回：脱敏证件号。
#### `SecretMask::BankCard`（方法）

```cpp
static String BankCard(const String& card)
```

银行卡脱敏（只留后 4 位）。

- 参数 `card`：卡号。
- 返回：脱敏卡号。
#### `SecretMask::Token`（方法）

```cpp
static String Token(const String& token)
```

令牌脱敏（前 4 后 4）。

- 参数 `token`：令牌。
- 返回：脱敏令牌。
#### `SecretMask::Name`（方法）

```cpp
static String Name(const String& name)
```

姓名脱敏（保留首个码点，其余每个码点一个 *）。

- 参数 `name`：姓名。
- 返回：脱敏姓名。
## Extension/Text/Slug.h

#### `SlugOptions`（类型）

```cpp
struct SlugOptions {
```

slug 生成选项。

#### `SlugOptions::MaxLength`（字段）

```cpp
UInt32 MaxLength = 80
```

最大长度；0 表示不限制。

#### `SlugOptions::Separator`（字段）

```cpp
char Separator = '-'
```

分隔符，必须是 ASCII 非字母数字字符。

#### `SlugOptions::Lowercase`（字段）

```cpp
bool Lowercase = true
```

是否把 ASCII 大写转小写。

#### `SlugOptions::StripStopWords`（字段）

```cpp
bool StripStopWords = false
```

是否去掉英文常见虚词。

#### `SlugOptions::KeepUnicode`（字段）

```cpp
bool KeepUnicode = false
```

是否保留 CJK 统一表意文字。

#### `Slug`（类型）

```cpp
class Slug final {
```

URL 别名工具。

#### `Slug::Transliterate`（方法）

```cpp
static String Transliterate(const String& text)
```

拉丁转写（分隔符统一为空格）。

- 参数 `text`：原文。
- 返回：转写后的文本。
#### `Slug::Generate`（方法）

```cpp
static String Generate(const String& text, const SlugOptions& options = SlugOptions())
```

生成 URL 别名。

- 参数 `text`：原文。
- 参数 `options`：生成选项。
- 返回：slug；无可用字符时返回空串。
#### `Slug::IsValidSlug`（方法）

```cpp
static bool IsValidSlug(const String& text, char separator = '-')
```

检查是否为规范 slug。

- 参数 `text`：待检文本。
- 参数 `separator`：允许的分隔符。
- 返回：符合规范时 true。
#### `Slug::MakeUnique`（方法）

```cpp
static String MakeUnique(const String& base, const Collections::List<String>& existing, char separator = '-')
```

在已有别名集合中生成不冲突的别名。

- 参数 `base`：基础别名。
- 参数 `existing`：已存在的别名。
- 参数 `separator`：分隔符。
- 返回：不冲突的别名。
## Extension/Text/StringDistance.h

#### `StringMetrics`（类型）

```cpp
class StringMetrics final {
```

字符串距离与相似度算法集合。

#### `StringMetrics::LevenshteinDistance`（方法）

```cpp
static SizeType LevenshteinDistance(StringView first, StringView second)
```

Levenshtein 编辑距离（插入 / 删除 / 替换，各代价 1）。

- 参数 `first`：第一个字符串视图。
- 参数 `second`：第二个字符串视图。
- 返回：最小编辑操作次数。
#### `StringMetrics::DamerauLevenshteinDistance`（方法）

```cpp
static SizeType DamerauLevenshteinDistance(StringView first, StringView second)
```

Damerau-Levenshtein（OSA 变体）：在 Levenshtein 基础上允许相邻转置。

- 参数 `first`：第一个字符串视图。
- 参数 `second`：第二个字符串视图。
- 返回：最小编辑操作次数（含相邻转置）。
#### `StringMetrics::HammingDistance`（方法）

```cpp
static SizeType HammingDistance(StringView first, StringView second)
```

Hamming 距离：等长字符串中对应位置不同的个数。

- 参数 `first`：第一个字符串视图。
- 参数 `second`：第二个字符串视图；长度必须相同。
- 返回：不同的位置数。
#### `StringMetrics::LongestCommonSubsequenceLength`（方法）

```cpp
static SizeType LongestCommonSubsequenceLength(StringView first, StringView second)
```

最长公共子序列（LCS）长度；不要求连续。

- 参数 `first`：第一个字符串视图。
- 参数 `second`：第二个字符串视图。
- 返回：LCS 长度（按字节）。
#### `StringMetrics::SimilarityRatio`（方法）

```cpp
static Float64 SimilarityRatio(StringView first, StringView second)
```

相似度 = 1 - Levenshtein / max(长度)。两个空串视为完全相同。

- 参数 `first`：第一个字符串视图。
- 参数 `second`：第二个字符串视图。
- 返回：[0, 1] 区间的相似度。
## Extension/Text/StringTemplate.h

#### `MissingVariablePolicy`（类型）

```cpp
enum class MissingVariablePolicy : UInt8 {
```

缺失变量的处理策略。

#### `KeepPlaceholder`（枚举值）

```cpp
KeepPlaceholder
```

保留原始占位符文本。

#### `Empty`（枚举值）

```cpp
Empty
```

输出空串。

#### `Throw`（枚举值）

```cpp
Throw
```

抛 InvalidOperationException。

#### `StringTemplate`（类型）

```cpp
class StringTemplate final {
```

轻量变量模板渲染器。

#### `StringTemplate::StringTemplate`（方法）

```cpp
explicit StringTemplate(const String& text) : template_(text)
```

由模板文本构造。

- 参数 `text`：模板。
#### `StringTemplate::Set`（方法）

```cpp
StringTemplate& Set(const String& key, const String& value)
```

设置变量（同名覆盖）。

- 参数 `key`：变量名。
- 参数 `value`：变量值。
- 返回：自身引用，便于链式调用。
#### `StringTemplate::SetMissingPolicy`（方法）

```cpp
StringTemplate& SetMissingPolicy(MissingVariablePolicy policy) noexcept
```

设置缺失变量策略。

- 参数 `policy`：策略。
- 返回：自身引用。
#### `StringTemplate::MissingPolicy`（方法）

```cpp
MissingVariablePolicy MissingPolicy() const noexcept
```

当前缺失变量策略。

- 返回：策略。
#### `StringTemplate::ClearValues`（方法）

```cpp
void ClearValues() noexcept
```

清空已设置的变量。

#### `StringTemplate::VariableCount`（方法）

```cpp
SizeType VariableCount() const noexcept
```

已设置的变量数。

- 返回：数量。
#### `StringTemplate::PlaceholderCount`（方法）

```cpp
SizeType PlaceholderCount() const noexcept
```

占位符数量（不含转义的 \{{）。

- 返回：数量。
#### `StringTemplate::Render`（方法）

```cpp
String Render() const
```

渲染模板（只使用 Set 的变量）。

- 返回：渲染结果。
#### `StringTemplate::RenderWith`（方法）

```cpp
String RenderWith( const Delegate<String(const String&)>& resolver) const
```

渲染模板，并对缺失变量调用 resolver。

- 参数 `resolver`：按名字返回值的回调；空回调表示不使用。
- 返回：渲染结果。
#### `StringTemplate::EscapeHtml`（方法）

```cpp
static String EscapeHtml(const String& text)
```

HTML 转义（也可单独使用）。

- 参数 `text`：输入。
- 返回：转义结果。
#### `StringTemplate::EncodeUrl`（方法）

```cpp
static String EncodeUrl(const String& text)
```

URL 百分号编码（也可单独使用）。

- 参数 `text`：输入。
- 返回：编码结果。
## Extension/Text/TextDiff.h

#### `DiffChangeType`（类型）

```cpp
enum class DiffChangeType : UInt8 {
```

差异行的类型。

#### `Equal`（枚举值）

```cpp
Equal = 0
```

两边都有的行。

#### `Removed`（枚举值）

```cpp
Removed = 1
```

只在左边（旧文本）出现的行。

#### `Added`（枚举值）

```cpp
Added = 2
```

只在右边（新文本）出现的行。

#### `DiffLine`（类型）

```cpp
struct DiffLine {
```

一条差异记录。

#### `DiffLine::Type`（字段）

```cpp
DiffChangeType Type = DiffChangeType::Equal
```

变化类型。

#### `DiffLine::Text`（字段）

```cpp
String Text
```

行内容（不含换行符）。

#### `DiffLine::OldLineNumber`（字段）

```cpp
SizeType OldLineNumber
```

旧文本中的 1 基行号；Added 行为 0。

#### `DiffLine::NewLineNumber`（字段）

```cpp
SizeType NewLineNumber
```

新文本中的 1 基行号；Removed 行为 0。

#### `TextDiff`（类型）

```cpp
class TextDiff final {
```

行级差异计算与 unified diff 渲染。

#### `TextDiff::Compare`（方法）

```cpp
static Collections::List<DiffLine> Compare(StringView left, StringView right)
```

计算两份文本的逐行差异。

- 参数 `left`：旧文本。
- 参数 `right`：新文本。
- 返回：按出现顺序排列的差异序列。
#### `TextDiff::ToUnifiedDiff`（方法）

```cpp
static String ToUnifiedDiff(StringView left, StringView right, SizeType context = 3, StringView leftName = StringView("a"), StringView rightName = StringView("b"))
```

渲染 unified diff（无差异时返回空串）。

- 参数 `left`：旧文本。
- 参数 `right`：新文本。
- 参数 `context`：每个 hunk 前后保留的上下文行数。
- 参数 `leftName`：旧文件名。
- 参数 `rightName`：新文件名。
- 返回：补丁文本。
## Extension/Text/TextWrap.h

#### `TextAlignment`（类型）

```cpp
enum class TextAlignment : UInt8 {
```

文本对齐方式。

#### `Left`（枚举值）

```cpp
Left
```

左对齐。

#### `Right`（枚举值）

```cpp
Right
```

右对齐。

#### `Center`（枚举值）

```cpp
Center
```

居中。

#### `TextWrapper`（类型）

```cpp
class TextWrapper final {
```

终端文本排版工具。

#### `TextWrapper::DisplayWidth`（方法）

```cpp
static SizeType DisplayWidth(const String& text)
```

按显示列计算文本宽度。

- 参数 `text`：文本。
- 返回：列数。
#### `TextWrapper::Wrap`（方法）

```cpp
static Collections::List<String> Wrap(const String& text, SizeType width)
```

按显示宽度换行。

- 参数 `text`：文本。
- 参数 `width`：每行最大显示宽度，至少 1。
- 返回：行列表（至少一行）。
#### `TextWrapper::Indent`（方法）

```cpp
static String Indent(const String& text, SizeType spaces)
```

给每一行加前缀空格。

- 参数 `text`：文本。
- 参数 `spaces`：缩进空格数。
- 返回：缩进后的文本。
#### `TextWrapper::Align`（方法）

```cpp
static String Align(const String& text, SizeType width, TextAlignment alignment = TextAlignment::Left)
```

按显示宽度对齐每一行。

- 参数 `text`：文本。
- 参数 `width`：目标宽度。
- 参数 `alignment`：对齐方式。
- 返回：对齐后的文本。
#### `TextWrapper::Truncate`（方法）

```cpp
static String Truncate(const String& text, SizeType width, const String& ellipsis = String("\xE2\x80\xA6"))
```

按显示宽度截断并追加省略号。

- 参数 `text`：文本。
- 参数 `width`：最大显示宽度。
- 参数 `ellipsis`：省略号（默认 U+2026）。
- 返回：截断结果。
## Extension/Text/Tokenizer.h

#### `TokenKind`（类型）

```cpp
enum class TokenKind : UInt8 {
```

词法单元种类。

#### `Word`（枚举值）

```cpp
Word
```

连续的字母/数字单词。

#### `Number`（枚举值）

```cpp
Number
```

数字（含小数与指数）。

#### `Whitespace`（枚举值）

```cpp
Whitespace
```

连续空白。

#### `Punctuation`（枚举值）

```cpp
Punctuation
```

标点符号。

#### `Emoji`（枚举值）

```cpp
Emoji
```

表情符号序列。

#### `CjkRun`（枚举值）

```cpp
CjkRun
```

连续 CJK 字符。

#### `Other`（枚举值）

```cpp
Other
```

其它未分类字符。

#### `Token`（类型）

```cpp
struct Token {
```

一个词法单元。

#### `Token::Kind`（字段）

```cpp
TokenKind Kind = TokenKind::Other
```

单元种类。

#### `Token::Text`（字段）

```cpp
StringView Text
```

单元文本（指向输入，不拥有内存）。

#### `Token::Offset`（字段）

```cpp
SizeType Offset
```

相对输入起始的字节偏移。

#### `Token::Length`（字段）

```cpp
SizeType Length
```

字节长度。

#### `Token::Is`（方法）

```cpp
constexpr bool Is(TokenKind kind) const noexcept
```

判断本单元是否为指定种类。

#### `Decoded`（类型）

```cpp
struct Decoded {
```

UTF-8 解码结果。

#### `Decoded::CodePoint`（字段）

```cpp
UInt32 CodePoint
```

解码得到的码点。

#### `Decoded::Length`（字段）

```cpp
SizeType Length = 1
```

消耗的字节数。

#### `Decoded::Valid`（字段）

```cpp
bool Valid = false
```

是否解码成功。

#### `IsContinuation`（方法）

```cpp
inline bool IsContinuation(Byte value) noexcept
```

判断字节是否为 UTF-8 续字节。

#### `Decode`（方法）

```cpp
inline Decoded Decode(const char* data, SizeType length, SizeType offset) noexcept
```

从 offset 处解码一个码点；非法序列返回 Valid=false。

#### `IsCombiningMark`（方法）

```cpp
inline bool IsCombiningMark(UInt32 value) noexcept
```

判断码点是否为组合附加符号。

#### `IsEmojiModifier`（方法）

```cpp
inline bool IsEmojiModifier(UInt32 value) noexcept
```

判断码点是否为表情肤色修饰符。

#### `IsCjk`（方法）

```cpp
inline bool IsCjk(UInt32 value) noexcept
```

判断码点是否为 CJK 字符。

#### `IsEmojiBase`（方法）

```cpp
inline bool IsEmojiBase(UInt32 value) noexcept
```

判断码点是否为可带修饰符的表情基字符。

#### `IsRegionalIndicator`（方法）

```cpp
inline bool IsRegionalIndicator(UInt32 value) noexcept
```

判断码点是否为区域指示符（国旗字母）。

#### `IsWhitespace`（方法）

```cpp
inline bool IsWhitespace(UInt32 value) noexcept
```

判断码点是否为空白。

#### `IsPunctuation`（方法）

```cpp
inline bool IsPunctuation(UInt32 value) noexcept
```

判断码点是否为标点。

#### `Classify`（方法）

```cpp
inline TokenKind Classify(UInt32 value) noexcept
```

把码点归类为词法单元种类。

#### `ConsumeEmoji`（方法）

```cpp
inline SizeType ConsumeEmoji(const char* data, SizeType length, SizeType offset) noexcept
```

消费一个完整表情序列（含修饰符/组合），返回字节数。

#### `SameRun`（方法）

```cpp
inline bool SameRun(TokenKind kind, TokenKind next) noexcept
```

判断相邻两个单元种类是否属于同一连续段。

#### `Scan`（方法）

```cpp
void Scan(StringView input, Callback&& callback)
```

扫描输入并按连续段回调。

#### `Scan`（方法）

```cpp
void Scan(const char* data, SizeType length, Callback&& callback)
```

扫描裸缓冲区并按连续段回调。

#### `Tokenize`（方法）

```cpp
inline Collections::List<Token> Tokenize(StringView input)
```

把输入切分为词法单元列表。

#### `Tokenize`（方法）

```cpp
inline Collections::List<Token> Tokenize(const char* data, SizeType length)
```

把裸缓冲区切分为词法单元列表。

## Extension/Text/Trie.h

#### `Trie`（类型）

```cpp
class Trie final {
```

字节前缀树；不可拷贝（节点为独占所有权）。

#### `Trie::Trie`（方法）

```cpp
Trie() : root_(new Node()) , wordCount_(0)
```

构造空树。

#### `Trie::~Trie`（方法）

```cpp
~Trie()
```

析构并释放所有节点。

#### `Trie::Trie`（方法）

```cpp
Trie(const Trie&)
```

不可拷贝。

#### `Trie::operator`（方法）

```cpp
Trie& operator=(const Trie&)
```

不可拷贝赋值。

#### `Trie::Trie`（方法）

```cpp
Trie(Trie&& other) noexcept : root_(other.root_) , wordCount_(other.wordCount_)
```

移动构造（源树置空，析构安全）。

- 参数 `other`：源树。
#### `Trie::operator`（方法）

```cpp
Trie& operator=(Trie&& other) noexcept
```

移动赋值。

- 参数 `other`：源树。
- 返回：自身引用。
#### `Trie::Insert`（方法）

```cpp
bool Insert(StringView word)
```

插入一个词；重复插入不改变树。

- 参数 `word`：词（UTF-8 字节序列）。
- 返回：首次插入返回 true。
#### `Trie::Contains`（方法）

```cpp
bool Contains(StringView word) const
```

判断完整词是否存在。

- 参数 `word`：词。
- 返回：存在时 true。
#### `Trie::StartsWith`（方法）

```cpp
bool StartsWith(StringView prefix) const
```

判断是否存在以 prefix 开头的词。

- 参数 `prefix`：前缀。
- 返回：存在时 true。
#### `Trie::Remove`（方法）

```cpp
bool Remove(StringView word)
```

删除一个完整词；不存在的词返回 false。

- 参数 `word`：词。
- 返回：删除成功时 true。
#### `Trie::Collect`（方法）

```cpp
Collections::List<String> Collect(StringView prefix) const
```

收集以 prefix 开头的全部完整词（顺序按字节字典序，不保证稳定）。

- 参数 `prefix`：前缀；空前缀返回全部词。
- 返回：词列表。
#### `Trie::LongestPrefix`（方法）

```cpp
String LongestPrefix(StringView text) const
```

返回 text 的最长词典前缀；没有匹配返回空串。

- 参数 `text`：输入文本。
- 返回：最长前缀。
#### `Trie::Count`（方法）

```cpp
SizeType Count() const noexcept
```

不同词的个数。

- 返回：词数。
#### `Trie::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空树。

- 返回：为空时 true。
#### `Trie::Clear`（方法）

```cpp
void Clear()
```

清空全部词但保留根节点。

## Extension/Text/UnifiedPatch.h

#### `PatchHunkLine`（类型）

```cpp
struct PatchHunkLine {
```

一个 hunk 中的行。

#### `PatchHunkLine::Prefix`（字段）

```cpp
char Prefix = ' '
```

' ' / '-' / '+'。

#### `PatchHunkLine::Text`（字段）

```cpp
String Text
```

行内容（不含前缀与换行）。

#### `PatchHunk`（类型）

```cpp
struct PatchHunk {
```

一个补丁块。

#### `PatchHunk::OldStart`（字段）

```cpp
SizeType OldStart
```

旧文件起始行（1 基；OldCount 为 0 时表示插入点行号）。

#### `PatchHunk::OldCount`（字段）

```cpp
SizeType OldCount
```

旧文件行数。

#### `PatchHunk::NewStart`（字段）

```cpp
SizeType NewStart
```

新文件起始行。

#### `PatchHunk::NewCount`（字段）

```cpp
SizeType NewCount
```

新文件行数。

#### `PatchHunk::Lines`（字段）

```cpp
Collections::List<PatchHunkLine> Lines
```

块内行。

#### `PatchApplyResult`（类型）

```cpp
struct PatchApplyResult {
```

补丁应用结果。

#### `PatchApplyResult::Success`（字段）

```cpp
bool Success = false
```

是否全部应用成功。

#### `PatchApplyResult::Output`（字段）

```cpp
String Output
```

成功时的完整文本（失败时为空）。

#### `PatchApplyResult::AppliedHunks`（字段）

```cpp
SizeType AppliedHunks
```

成功应用的 hunk 数。

#### `PatchApplyResult::Error`（字段）

```cpp
String Error
```

失败原因。

#### `UnifiedPatch`（类型）

```cpp
class UnifiedPatch final {
```

unified diff 解析与应用。

#### `UnifiedPatch::TryParse`（方法）

```cpp
static bool TryParse(const String& patch, Collections::List<PatchHunk>& hunks)
```

解析补丁为 hunk 列表。

- 参数 `patch`：补丁文本。
- 参数 `hunks`：成功时写入 hunk 列表（可为空表示无变化）。
- 返回：格式合法时 true。
#### `UnifiedPatch::Apply`（方法）

```cpp
static PatchApplyResult Apply(const String& original, const String& patch, SizeType searchRadius = 0)
```

应用补丁。

- 参数 `original`：原始文本。
- 参数 `patch`：补丁文本；为空表示无变化。
- 参数 `searchRadius`：定位失败时允许的搜索半径（行）。
- 返回：应用结果。
#### `UnifiedPatch::SplitLines`（方法）

```cpp
static Collections::List<String> SplitLines(const String& text)
```

按 LF 切分文本（供调用方对齐行语义）。

- 参数 `text`：文本。
- 返回：行列表。
## Extension/Text/WordDiff.h

#### `WordChangeType`（类型）

```cpp
enum class WordChangeType : UInt8 {
```

词级差异类型。

#### `Equal`（枚举值）

```cpp
Equal
```

未变化。

#### `Insert`（枚举值）

```cpp
Insert
```

右侧新增。

#### `Delete`（枚举值）

```cpp
Delete
```

右侧删除。

#### `WordDiffSegment`（类型）

```cpp
struct WordDiffSegment {
```

一个词级差异片段。

#### `WordDiffSegment::Type`（字段）

```cpp
WordChangeType Type = WordChangeType::Equal
```

片段类型。

#### `WordDiffSegment::Text`（字段）

```cpp
String Text
```

片段文本（可能包含多个相邻 token）。

#### `WordDiff`（类型）

```cpp
class WordDiff final {
```

词级差异。

#### `WordDiff::Compare`（方法）

```cpp
static Collections::List<WordDiffSegment> Compare(const String& left, const String& right)
```

比较两段文本。

- 参数 `left`：原文。
- 参数 `right`：新文。
- 返回：按顺序排列的差异片段。
#### `WordDiff::ToInline`（方法）

```cpp
static String ToInline(const String& left, const String& right)
```

渲染为内联标记（[-删除-]{+插入+}）。

- 参数 `left`：原文。
- 参数 `right`：新文。
- 返回：内联差异文本。
#### `WordDiff::ToHtml`（方法）

```cpp
static String ToHtml(const String& left, const String& right)
```

渲染为 HTML（del / ins）。

- 参数 `left`：原文。
- 参数 `right`：新文。
- 返回：HTML 片段（已转义）。