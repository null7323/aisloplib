# ASL API 参考 · String.h

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 50 |
| 方法 / 函数 | 340 |
| 字段 | 2 |
| 枚举值 | 0 |
| 符号总数 | 392 |
| 已文档化 | 392 |

## 头文件

- `ASL/String.h`

## ASL/String.h

#### `FindCharacterAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline const CharT* FindCharacterAvx2(const CharT* text, SizeType count, CharT target) noexcept
```

AVX2 单字符首次查找内核（32 字节步进，覆盖 1/2/4 字节字符）。

#### `FindLastCharacterAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline const CharT* FindLastCharacterAvx2(const CharT* text, SizeType count, CharT target) noexcept
```

AVX2 从尾部向前查找字符的内核。

#### `FindAnyCharacterAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline const CharT* FindAnyCharacterAvx2(const CharT* text, SizeType count, const CharT* targets, SizeType targetCount) noexcept
```

AVX2 多候选首次查找内核（最多 8 个候选，覆盖 1/2/4 字节字符）。

#### `FindLastAnyCharacterAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline const CharT* FindLastAnyCharacterAvx2(const CharT* text, SizeType count, const CharT* targets, SizeType targetCount) noexcept
```

AVX2 多候选反向查找内核（最多 8 个候选，覆盖 1/2/4 字节字符）。

#### `LowerUpperAsciiAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline void LowerUpperAsciiAvx2(CharT* destination, const CharT* source, SizeType count, bool toUpper) noexcept
```

AVX2 ASCII 大小写折叠内核（覆盖 1/2/4 字节字符，仅改 ASCII 字母）。

#### `FindCharacter`（方法）

```cpp
inline const CharT* FindCharacter(const CharT* text, SizeType count, CharT target) noexcept
```

在 [text, text + count) 中查找一个字符。 单/双字节字符走 AVX2，其余（char32_t / 32 位 wchar_t）走标量。 为什么不用 memchr：实测过，并不划算。目标放在末尾的最坏情况下， 16 字节时 memchr 10.2ms、手写 AVX2 8.8ms；4KB 时 1.9ms 对 1.1ms。 memchr 的调用开销和小长度的尾部处理吃掉了它的优势，而这里是 IndexOf 的内层循环（每个候选位置都要调一次），敏感度很高。

- 参数 `text`：待搜索的字符缓冲区首地址，可为 nullptr（按空区间处理）。
- 参数 `count`：要搜索的字符数；为 0 时直接返回 nullptr。
- 参数 `target`：要定位的目标字符。
- 返回：首个匹配字符的指针；未找到返回 nullptr。
#### `FindLastCharacter`（方法）

```cpp
inline const CharT* FindLastCharacter(const CharT* text, SizeType count, CharT target) noexcept
```

从尾部向前查找字符（8 字节 SWAR 反向扫描 + 标量收尾）。

- 参数 `text`：字符缓冲区首地址。
- 参数 `count`：字符数。
- 参数 `target`：目标字符。
- 返回：最后一个匹配位置；未找到返回 nullptr。
#### `FindAnyCharacter`（方法）

```cpp
inline const CharT* FindAnyCharacter(const CharT* text, SizeType count, const CharT* targets, SizeType targetCount) noexcept
```

在 [text, text + count) 中查找任一目标字符（多候选小集合）。

- 参数 `text`：待搜索的字符缓冲区首地址，可为 nullptr。
- 参数 `count`：要搜索的字符数；为 0 时返回 nullptr。
- 参数 `targets`：目标字符数组，可为 nullptr。
- 参数 `targetCount`：目标字符个数；为 0 时返回 nullptr。
- 返回：首个命中任一目标的指针；未找到返回 nullptr。
- 说明：1 字节字符且候选数不大于 8 时走 SSE2/AVX2：每块把各候选的 cmpeq 结果按位或后取 movemask，一次定位多个候选的命中位置； 候选更多时退回逐字符逐候选的标量双重循环。
#### `FindLastAnyCharacter`（方法）

```cpp
inline const CharT* FindLastAnyCharacter(const CharT* text, SizeType count, const CharT* targets, SizeType targetCount) noexcept
```

从尾部向前查找任一目标字符（多候选小集合）。

- 参数 `text`：待搜索的字符缓冲区首地址，可为 nullptr。
- 参数 `count`：要搜索的字符数；为 0 时返回 nullptr。
- 参数 `targets`：目标字符数组，可为 nullptr。
- 参数 `targetCount`：目标字符个数；为 0 时返回 nullptr。
- 返回：最后一个命中任一目标的指针；未找到返回 nullptr。
- 说明：1 字节字符且候选数不大于 8 时从尾部按 16/32 字节块比较， 用最高位定位块内最后命中；其余情况走标量反向双重循环。
#### `DigitPairTable`（类型）

```cpp
struct DigitPairTable {
```

两位数字查表：一次除法产出两位，19 位整数的除法次数从 19 降到 10。 表本身 201 字节，编译期生成，不占运行时初始化。

#### `DigitPairTable::digits`（字段）

```cpp
char digits[201] = {}
```

字段 `digits`：保存所属类型的状态。

#### `DigitPairTable::DigitPairTable`（方法）

```cpp
constexpr DigitPairTable()
```

编译期生成 00~99 的两位十进制数字查找表，供整数转字符串时一次产出两位。

- 说明：表大小为 201 字节，在编译期完成初始化；构造函数无返回值，运行时零开销。
#### `LowerUpperAscii`（方法）

```cpp
inline void LowerUpperAscii(CharT* destination, const CharT* source, SizeType count, bool toUpper) noexcept
```

ToLower / ToUpper 的 AVX2 内核：只处理 ASCII 字母区间， 0x80 以上的字节（UTF-8 续接字节 / 首字节）保持不变。

- 参数 `destination`：输出缓冲区，须能容纳 count 个字符；可与 source 相同以原地转换。
- 参数 `source`：源字符缓冲区，支持任意字符类型。
- 参数 `count`：要转换的字符数。
- 参数 `toUpper`：true 转大写、false 转小写；只作用于 ASCII 字母，0x80 以上的字节保持不变。
- 说明：无返回值；1 字节字符走 AVX2/SSE2 批量路径，宽字符走标量循环。
#### `ScanSplitAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline void ScanSplitAvx2(const CharT* data, SizeType length, CharT separator, Emit&& emit) noexcept
```

AVX2 单分隔符整块扫描内核（覆盖 1/2/4 字节字符）。

#### `ScanSplitAnyAvx2`（方法）

```cpp
ASL_AVX2_TARGET inline void ScanSplitAnyAvx2(const CharT* data, SizeType length, const CharT* separators, SizeType separatorCount, Emit&& emit) noexcept
```

AVX2 多分隔符整块扫描内核（最多 8 个候选，覆盖 1/2/4 字节字符）。

#### `CharTraits`（类型）

```cpp
class CharTraits {
```

类型 `CharTraits`：职责与用法见下列公开成员。

#### `CharTraits::CharacterType`（别名）

```cpp
using CharacterType = CharT
```

别名 `CharacterType`：等价于声明中的目标类型。

#### `CharTraits::Length`（方法）

```cpp
static SizeType Length(const CharT* text) noexcept
```

求以 '\0' 结尾的字符串长度 注意不能按 sizeof 分派到 wcslen：char16_t 也是 2 字节，但 wchar_t 在 Unix 上是 4 字节，reinterpret_cast 过去会把两个 char16_t 当成一个 wchar_t 读，长度算错还会越界。只有真正的 wchar_t 才走 wcslen。

- 参数 `text`：以 '\0' 结尾的字符序列，可为 nullptr。
- 返回：字符个数（不含结尾空字符）；nullptr 返回 0。
#### `CharTraits::Compare`（方法）

```cpp
static int Compare(const CharT* first, const CharT* second, SizeType count) noexcept
```

词典序比较：返回 <0 / 0 / >0

- 参数 `first`：左侧字符缓冲区。
- 参数 `second`：右侧字符缓冲区。
- 参数 `count`：要比较的字符数；为 0 或两指针相等时返回 0。
- 返回：first 较小时返回 -1，相等返回 0，较大返回 1。
#### `CharTraits::Find`（方法）

```cpp
static const CharT* Find(const CharT* text, SizeType count, CharT target) noexcept
```

在 [text, text + count) 中查找字符；返回指针或 nullptr

- 参数 `text`：待搜索的缓冲区首地址，可为 nullptr。
- 参数 `count`：要搜索的字符数。
- 参数 `target`：目标字符。
- 返回：首个匹配位置的指针；未找到返回 nullptr。
#### `CharTraits::FindLast`（方法）

```cpp
static const CharT* FindLast(const CharT* text, SizeType count, CharT target) noexcept
```

反向查找

- 参数 `text`：待搜索的缓冲区首地址，可为 nullptr。
- 参数 `count`：要搜索的字符数。
- 参数 `target`：目标字符。
- 返回：最后一个匹配位置的指针；未找到返回 nullptr。
#### `CharTraits::IsWhiteSpace`（方法）

```cpp
static bool IsWhiteSpace(CharT value) noexcept
```

是否为空白字符

- 参数 `value`：单个字符。
- 返回：为空格、制表符、回车、换行、垂直制表或换页时返回 true。
#### `CharTraits::IsDigit`（方法）

```cpp
static bool IsDigit(CharT value) noexcept
```

是否为十进制数字

- 参数 `value`：单个字符。
- 返回：字符落在 '0'..'9' 区间时返回 true。
#### `CharTraits::IsLetter`（方法）

```cpp
static bool IsLetter(CharT value) noexcept
```

是否为 ASCII 字母

- 参数 `value`：单个字符。
- 返回：为 ASCII 大小写字母时返回 true，非 ASCII 字符返回 false。
#### `CharTraits::ToLower`（方法）

```cpp
static CharT ToLower(CharT value) noexcept
```

转小写（仅 ASCII）

- 参数 `value`：单个字符。
- 返回：ASCII 大写字母转为对应小写，其余字符原样返回。
#### `CharTraits::ToUpper`（方法）

```cpp
static CharT ToUpper(CharT value) noexcept
```

转大写（仅 ASCII）

- 参数 `value`：单个字符。
- 返回：ASCII 小写字母转为对应大写，其余字符原样返回。
#### `CharTraits`（类型）

```cpp
class CharTraits<char> {
```

类型 `CharTraits`：职责与用法见下列公开成员。

#### `CharTraits::CharacterType`（别名）

```cpp
using CharacterType = char
```

别名 `CharacterType`：等价于声明中的目标类型。

#### `CharTraits::Length`（方法）

```cpp
static SizeType Length(const char* text) noexcept
```

计算 C 字符串长度（nullptr 返回 0），单字节路径直接调用 strlen。

- 参数 `text`：以 '\0' 结尾的 C 字符串，可为 nullptr。
- 返回：字符数，不含结尾空字符。
#### `CharTraits::Compare`（方法）

```cpp
static int Compare(const char* first, const char* second, SizeType count) noexcept
```

按字节序比较前 count 个字符（单字节下字节序即字符序，直接走 memcmp）。

- 参数 `first`：左侧字节缓冲区。
- 参数 `second`：右侧字节缓冲区。
- 参数 `count`：要比较的字符数；为 0 或两指针相等时返回 0。
- 返回：first 较小时返回负值，相等返回 0，较大返回正值。
#### `CharTraits::Find`（方法）

```cpp
static const char* Find(const char* text, SizeType count, char target) noexcept
```

单字节查找走共享的 AVX2 内核。 一开始这里写的是 std::memchr，实测反而是退步：最坏情况（目标在末尾） 16 字节 10.2ms vs 8.8ms、4KB 1.9ms vs 1.1ms。CRT 的调用开销和小长度 的尾部处理在这个"每个候选位置调一次"的内层循环里太贵。

- 参数 `text`：待搜索的字节缓冲区首地址，可为 nullptr。
- 参数 `count`：要搜索的字符数。
- 参数 `target`：目标字节。
- 返回：首个匹配位置的指针；未找到返回 nullptr。
#### `CharTraits::FindLast`（方法）

```cpp
static const char* FindLast(const char* text, SizeType count, char target) noexcept
```

从后向前查找字节，返回指针或 nullptr。

- 参数 `text`：待搜索的字节缓冲区首地址，可为 nullptr。
- 参数 `count`：要搜索的字符数。
- 参数 `target`：目标字节。
- 返回：最后一个匹配位置的指针；未找到返回 nullptr。
#### `CharTraits::IsWhiteSpace`（方法）

```cpp
static bool IsWhiteSpace(char value) noexcept
```

判断是否为 ASCII 空白（空格 0x20 或 0x09~0x0D），用无符号比较消除分支。

- 参数 `value`：单个字节。
- 返回：为空白时返回 true，否则 false。
#### `CharTraits::IsDigit`（方法）

```cpp
static bool IsDigit(char value) noexcept
```

判断是否为 ASCII 十进制数字。

- 参数 `value`：单个字节。
- 返回：落在 '0'..'9' 时返回 true。
#### `CharTraits::IsLetter`（方法）

```cpp
static bool IsLetter(char value) noexcept
```

判断是否为 ASCII 字母（大小写折叠到同一区间后比较）。

- 参数 `value`：单个字节。
- 返回：为 A~Z 或 a~z 时返回 true。
#### `CharTraits::ToLower`（方法）

```cpp
static char ToLower(char value) noexcept
```

把 ASCII 大写字母转为小写，其余字节不变。

- 参数 `value`：单个字节。
- 返回：转换后的字节；非 ASCII 大写字母原样返回。
#### `CharTraits::ToUpper`（方法）

```cpp
static char ToUpper(char value) noexcept
```

把 ASCII 小写字母转为大写，其余字节不变。

- 参数 `value`：单个字节。
- 返回：转换后的字节；非 ASCII 小写字母原样返回。
#### `BasicStringView`（类型）

```cpp
class BasicStringView {
```

类型 `BasicStringView`：职责与用法见下列公开成员。

#### `BasicStringView::CharacterType`（别名）

```cpp
using CharacterType = CharT
```

别名 `CharacterType`：等价于声明中的目标类型。

#### `BasicStringView::TraitsType`（别名）

```cpp
using TraitsType = Traits
```

别名 `TraitsType`：等价于声明中的目标类型。

#### `BasicStringView::Iterator`（别名）

```cpp
using Iterator = const CharT*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `BasicStringView::ConstIterator`（别名）

```cpp
using ConstIterator = const CharT*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `BasicStringView::StdView`（别名）

```cpp
using StdView = std::basic_string_view<CharT>
```

别名 `StdView`：等价于声明中的目标类型。

#### `BasicStringView::BasicStringView`（方法）

```cpp
constexpr BasicStringView() noexcept
```

构造空视图。

- 说明：无返回值；构造后 Data() 为 nullptr、Length() 为 0。
#### `BasicStringView::BasicStringView`（方法）

```cpp
constexpr BasicStringView(const CharT* text, SizeType length) noexcept : viewData(text) , viewLength(text == nullptr ? 0 : length)
```

从「指针 + 长度」构造（不做任何拷贝）。

- 参数 `text`：起始位置，可为 nullptr（此时按空视图处理）。
- 参数 `length`：字符数；text 为 nullptr 时按 0 处理。
- 说明：无返回值；只保存指针与长度，不拷贝字符数据。
#### `BasicStringView::BasicStringView`（方法）

```cpp
BasicStringView(const CharT* text) noexcept : viewData(text) , viewLength(text == nullptr ? 0 : Traits::Length(text))
```

从 C 字符串构造；隐式，便于 `f("literal")` 直接匹配 view 参数。

- 参数 `text`：以 '\0' 结尾的文本，可为 nullptr（按空视图处理）。
- 说明：无返回值；隐式构造，便于字面量直接匹配 view 参数。
#### `BasicStringView::BasicStringView`（方法）

```cpp
BasicStringView(StdView value) noexcept : viewData(value.data()) , viewLength(value.size())
```

从 std::basic_string_view 构造（互操作）。

- 参数 `value`：源视图，可为空。
- 说明：无返回值；只复制指针与长度，不拷贝字符。
#### `BasicStringView::BasicStringView`（方法）

```cpp
BasicStringView(const std::basic_string<CharT>& value) noexcept : viewData(value.data()) , viewLength(value.size())
```

从 std::basic_string 构造（互操作，不拷贝）。

- 参数 `value`：源字符串，可为空。
- 说明：无返回值；源字符串销毁或重新分配后本视图即悬垂。
#### `BasicStringView::Data`（方法）

```cpp
constexpr const CharT* Data() const noexcept
```

起始指针。

- 返回：指向首字符的指针；空视图为 nullptr。
#### `BasicStringView::Length`（方法）

```cpp
constexpr SizeType Length() const noexcept
```

字符数。

- 返回：视图覆盖的字符数。
#### `BasicStringView::IsEmpty`（方法）

```cpp
constexpr bool IsEmpty() const noexcept
```

是否为空视图。

- 返回：长度为 0 时返回 true。
#### `BasicStringView::Begin`（方法）

```cpp
constexpr Iterator Begin() const noexcept
```

迭代器起点。

- 返回：指向首字符的常量指针；空视图为 nullptr。
#### `BasicStringView::End`（方法）

```cpp
constexpr Iterator End() const noexcept
```

迭代器终点。

- 返回：指向尾后位置的常量指针；不可解引用。
#### `BasicStringView::operator`（方法）

```cpp
constexpr CharT operator[](SizeType index) const noexcept
```

按下标取字符（越界为未定义行为，与 std::string_view 一致）。

- 参数 `index`：下标。
- 返回：字符值。
#### `BasicStringView::At`（方法）

```cpp
constexpr CharT At(SizeType index) const noexcept
```

按下标取字符。

- 参数 `index`：下标。
- 返回：字符值。
#### `BasicStringView::Front`（方法）

```cpp
constexpr CharT Front() const noexcept
```

首字符（空视图为未定义行为）。

- 返回：视图的第一个字符。
#### `BasicStringView::Back`（方法）

```cpp
constexpr CharT Back() const noexcept
```

末字符（空视图为未定义行为）。

- 返回：视图的最后一个字符。
#### `BasicStringView::ToStdView`（方法）

```cpp
constexpr StdView ToStdView() const noexcept
```

转成 std::basic_string_view（互操作）。

- 返回：覆盖同一字符区的 std 视图；空视图返回默认构造的 std 视图。
#### `BasicStringView::StdView`（方法）

```cpp
constexpr operator StdView() const noexcept
```

隐式转换成 `std::basic_string_view`。

- 返回：等价的 std 视图。
- 说明：让本视图能直接传给任何收 `std::string_view` 的标准库接口 （`std::unordered_map` 的异构查找、`std::ostream`、 第三方库等），不需要写 `.ToStdView()`。 转换是零拷贝的：只复制指针与长度。
#### `BasicStringView::Contains`（方法）

```cpp
bool Contains(CharT value) const noexcept
```

是否包含某个字符。

- 参数 `value`：待查找字符。
- 返回：包含时为 true。
#### `BasicStringView::SubView`（方法）

```cpp
BasicStringView SubView(SizeType start, SizeType count = NPos) const noexcept
```

子视图（不拷贝）。

- 参数 `start`：起始下标。
- 参数 `count`：字符数；`NPos` 表示到末尾。
- 返回：子视图。
#### `BasicStringView::IndexOf`（方法）

```cpp
SizeType IndexOf(CharT value) const noexcept
```

查找字符。

- 参数 `value`：待查找字符。
- 返回：下标；未找到返回 `NPos`。
#### `BasicStringView::IndexOf`（方法）

```cpp
SizeType IndexOf(BasicStringView pattern) const noexcept
```

查找子串。

- 参数 `pattern`：待查找子串。
- 返回：下标；未找到返回 `NPos`。
#### `BasicStringView::IndexOf`（方法）

```cpp
SizeType IndexOf(CharT value, SizeType start) const noexcept
```

从 start 开始查找字符。

- 参数 `value`：待查找字符。
- 参数 `start`：起始下标。
- 返回：下标；未找到返回 `NPos`。
#### `BasicStringView::IndexOf`（方法）

```cpp
SizeType IndexOf(BasicStringView pattern, SizeType start) const noexcept
```

从 start 开始查找子串（空模式返回 min(start, 长度)）。

- 参数 `pattern`：待查找子串。
- 参数 `start`：起始下标。
- 返回：下标；未找到返回 `NPos`。
#### `BasicStringView::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(CharT value) const noexcept
```

反向查找字符（从末尾开始）。

- 参数 `value`：待查找字符。
- 返回：下标；未找到返回 `NPos`。
#### `BasicStringView::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(CharT value, SizeType start) const noexcept
```

从 start（含）向前查找字符。

- 参数 `value`：待查找字符。
- 参数 `start`：起始下标；超出长度时按末尾处理。
- 返回：下标；未找到返回 `NPos`。
#### `BasicStringView::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(BasicStringView pattern) const noexcept
```

反向查找子串（取最右一次出现）。

- 参数 `pattern`：待查找子串。
- 返回：下标；未找到返回 `NPos`。
#### `BasicStringView::Contains`（方法）

```cpp
bool Contains(BasicStringView pattern) const noexcept
```

是否包含指定子串。

- 参数 `pattern`：待查找子串。
- 返回：包含返回 true。
#### `BasicStringView::SubString`（方法）

```cpp
BasicStringView SubString(SizeType start, SizeType count = NPos) const noexcept
```

取子串视图（不拷贝）。

- 参数 `start`：起始下标。
- 参数 `count`：字符数。
- 返回：子视图。
#### `BasicStringView::StartsWith`（方法）

```cpp
bool StartsWith(BasicStringView prefix) const noexcept
```

是否以指定前缀开头。

- 参数 `prefix`：前缀。
- 返回：是则为 true。
#### `BasicStringView::EndsWith`（方法）

```cpp
bool EndsWith(BasicStringView suffix) const noexcept
```

是否以指定后缀结尾。

- 参数 `suffix`：后缀。
- 返回：是则为 true。
#### `BasicStringView::Compare`（方法）

```cpp
int Compare(BasicStringView other) const noexcept
```

序数比较。

- 参数 `other`：另一视图。
- 返回：负数 / 0 / 正数。
#### `BasicStringView::Equals`（方法）

```cpp
bool Equals(BasicStringView other) const noexcept
```

序数相等比较。

- 参数 `other`：另一视图。
- 返回：相等时为 true。
#### `BasicStringView::Trim`（方法）

```cpp
BasicStringView Trim() const noexcept
```

去掉首尾空白后的视图（不拷贝）。

- 返回：子视图。
#### `BasicStringView::TrimStart`（方法）

```cpp
BasicStringView TrimStart() const noexcept
```

去掉首部空白后的视图。

- 返回：子视图。
#### `BasicStringView::TrimEnd`（方法）

```cpp
BasicStringView TrimEnd() const noexcept
```

去掉尾部空白后的视图。

- 返回：子视图。
#### `BasicStringView::Trim`（方法）

```cpp
BasicStringView Trim(CharT trimValue) const noexcept
```

去掉首尾指定字符后的视图（对应 `String.Trim(char)`）。

- 参数 `trimValue`：要去掉的字符。
- 返回：子视图。
#### `BasicStringView::TrimStart`（方法）

```cpp
BasicStringView TrimStart(CharT trimValue) const noexcept
```

去掉首部指定字符后的视图。

- 参数 `trimValue`：要去掉的字符。
- 返回：子视图。
#### `BasicStringView::TrimEnd`（方法）

```cpp
BasicStringView TrimEnd(CharT trimValue) const noexcept
```

去掉尾部指定字符后的视图。

- 参数 `trimValue`：要去掉的字符。
- 返回：子视图。
#### `BasicStringView::AppendSplitPiece`（方法）

```cpp
void AppendSplitPiece(Collections::List<BasicStringView>& parts, BasicStringView piece, bool trimEntries, bool removeEmpty) const
```

按选项处理一个片段并按需加入结果。

- 参数 `parts`：结果列表。
- 参数 `piece`：候选片段。
- 参数 `trimEntries`：是否去掉首尾空白。
- 参数 `removeEmpty`：是否丢弃空片段。
#### `BasicStringView::FindSplitSeparatorBulk`（方法）

```cpp
static void FindSplitSeparatorBulk(const CharT* data, SizeType length, SizeType start, CharT separator, SizeType& end, bool& found) noexcept
```

用 memchr 跳过一段非分隔符，供 SplitBulk 使用。

#### `BasicStringView::Split`（方法）

```cpp
Collections::List<BasicStringView> Split( CharT separator, StringSplitOptions options = StringSplitOptions::None) const
```

按单个字符切分，返回指向本视图的片段（零拷贝）。

- 参数 `separator`：分隔字符。
- 参数 `options`：拆分选项；`TrimEntries` 只收缩视图边界，不复制。
- 返回：片段视图列表；生命周期等同于本视图所指的缓冲。
#### `BasicStringView::SplitBulk`（方法）

```cpp
Collections::List<BasicStringView> SplitBulk( CharT separator, StringSplitOptions options = StringSplitOptions::None) const
```

按单个字符切分（memchr 版本，适合长字段/宽记录）。

- 参数 `separator`：分隔字符。
- 参数 `options`：拆分选项。
- 返回：片段视图列表。
- 说明：与 `Split(CharT, StringSplitOptions)` 语义完全一致。 实现统一为单遍 SIMD 块扫描，短字段与长字段由同一路径覆盖， 不再需要分别选用 Split / SplitBulk。基准见 infrabench 与 hotbench。
#### `BasicStringView::Split`（方法）

```cpp
Collections::List<BasicStringView> Split( BasicStringView separator, StringSplitOptions options = StringSplitOptions::None) const
```

按分隔串切分（空分隔串视为不切分，与 `String.Split` 一致）。

- 参数 `separator`：分隔串。
- 参数 `options`：拆分选项。
- 返回：片段视图列表。
#### `BasicStringView::Split`（方法）

```cpp
Collections::List<BasicStringView> Split( const CharT* separator, StringSplitOptions options = StringSplitOptions::None) const
```

按分隔串切分（C 字符串形式）。

- 参数 `separator`：分隔串。
- 参数 `options`：拆分选项。
- 返回：片段视图列表。
#### `BasicStringView::Split`（方法）

```cpp
Collections::List<BasicStringView> Split( const CharT* separator, SizeType separatorLength, StringSplitOptions options = StringSplitOptions::None) const
```

按分隔串切分（指针 + 长度核心）。

- 参数 `separator`：分隔串起始位置。
- 参数 `separatorLength`：分隔串长度。
- 参数 `options`：拆分选项。
- 返回：片段视图列表。
#### `BasicStringView::SplitAny`（方法）

```cpp
Collections::List<BasicStringView> SplitAny( BasicStringView separators, StringSplitOptions options = StringSplitOptions::None) const
```

按"任意一个分隔字符"切分（对应 `String.Split(char[])` 的视图版）。

- 参数 `separators`：分隔字符集合。
- 参数 `options`：拆分选项。
- 返回：片段视图列表。
- 说明：单分隔符时转投 memchr 版本 `SplitBulk`（长字段收益最大）； 多分隔符时把分隔字符预编译成 256 位查表（仅 1 字节字符）， 每个输入字符只做一次位测试，而不是对分隔符集合线性查找。
#### `BasicStringView::Split`（方法）

```cpp
Collections::List<BasicStringView> Split( CharT separator, SizeType count, StringSplitOptions options = StringSplitOptions::None) const
```

按单个字符切分，最多返回 段（最后一段吃掉剩余部分）。

- 参数 `separator`：分隔字符。
- 参数 `count`：最大段数；0 返回空列表，1 返回整段。
- 参数 `options`：拆分选项。
- 返回：片段视图列表。
#### `BasicStringView::ToString`（方法）

```cpp
BasicString<CharT, Traits> ToString() const
```

复制成拥有内存的字符串（唯一定义见 BasicString 之后）。

- 返回：新的 `BasicString`。
#### `BasicStringView::operator`（方法）

```cpp
friend bool operator==(BasicStringView left, BasicStringView right) noexcept
```

与另一视图逐字符相等。

- 参数 `left`：左视图。
- 参数 `right`：右视图。
- 返回：相等时为 true。
#### `BasicStringView::operator`（方法）

```cpp
friend bool operator!=(BasicStringView left, BasicStringView right) noexcept
```

与另一视图逐字符不等。

- 参数 `left`：左视图。
- 参数 `right`：右视图。
- 返回：不等时为 true。
#### `BasicStringView::operator`（方法）

```cpp
friend bool operator<(BasicStringView left, BasicStringView right) noexcept
```

序数小于。

- 参数 `left`：左视图。
- 参数 `right`：右视图。
- 返回：小于时为 true。
#### `BasicStringView::operator`（方法）

```cpp
friend bool operator<=(BasicStringView left, BasicStringView right) noexcept
```

序数小于等于。

- 参数 `left`：左视图。
- 参数 `right`：右视图。
- 返回：小于等于时为 true。
#### `BasicStringView::operator`（方法）

```cpp
friend bool operator>(BasicStringView left, BasicStringView right) noexcept
```

序数大于。

- 参数 `left`：左视图。
- 参数 `right`：右视图。
- 返回：大于时为 true。
#### `BasicStringView::operator`（方法）

```cpp
friend bool operator>=(BasicStringView left, BasicStringView right) noexcept
```

序数大于等于。

- 参数 `left`：左视图。
- 参数 `right`：右视图。
- 返回：大于等于时为 true。
#### `BasicStringView::size`（方法）

```cpp
constexpr size_t size() const noexcept
```

字符数（等价 `Length()`）。

- 返回：字符数。
#### `BasicStringView::empty`（方法）

```cpp
constexpr bool empty() const noexcept
```

是否为空（等价 `IsEmpty()`）。

- 返回：为空时 true。
#### `BasicStringView::data`（方法）

```cpp
constexpr const CharT* data() const noexcept
```

起始指针（等价 `Data()`）。

- 返回：指针。
#### `BasicStringView::begin`（方法）

```cpp
constexpr Iterator begin() const noexcept
```

起始迭代器（等价 `Begin()`）。

- 返回：迭代器。
#### `BasicStringView::end`（方法）

```cpp
constexpr Iterator end() const noexcept
```

末尾迭代器（等价 `End()`）。

- 返回：迭代器。
#### `BasicStringView::front`（方法）

```cpp
constexpr CharT front() const noexcept
```

首字符（等价 `Front()`）。

- 返回：字符。
#### `BasicStringView::back`（方法）

```cpp
constexpr CharT back() const noexcept
```

末字符（等价 `Back()`）。

- 返回：字符。
#### `BasicStringView::substr`（方法）

```cpp
constexpr BasicStringView substr(SizeType start = 0, SizeType count = NPos) const noexcept
```

子视图（等价 `SubView(start, count)`）。

- 参数 `start`：起始下标。
- 参数 `count`：字符数。
- 返回：子视图。
#### `BasicStringView::find`（方法）

```cpp
SizeType find(CharT value) const noexcept
```

查找字符（等价 `IndexOf(char)`；未找到返回 `npos`）。

- 参数 `value`：字符。
- 返回：下标或 npos。
#### `BasicStringView::find`（方法）

```cpp
SizeType find(BasicStringView pattern) const noexcept
```

查找子串（等价 `IndexOf(view)`；未找到返回 `npos`）。

- 参数 `pattern`：模式。
- 返回：下标或 npos。
#### `BasicStringView::find`（方法）

```cpp
SizeType find(BasicStringView pattern, SizeType from) const noexcept
```

查找子串（带起始位置）。

- 参数 `pattern`：模式。
- 参数 `from`：起始下标。
- 返回：下标或 npos。
#### `BasicStringView::rfind`（方法）

```cpp
SizeType rfind(CharT value) const noexcept
```

反向查找字符。

- 参数 `value`：字符。
- 返回：下标或 npos。
#### `BasicStringView::compare`（方法）

```cpp
int compare(BasicStringView other) const noexcept
```

三路比较（等价 `Compare()`）。

- 参数 `other`：另一视图。
- 返回：负 / 零 / 正。
#### `BasicStringView::starts_with`（方法）

```cpp
bool starts_with(BasicStringView prefix) const noexcept
```

是否以指定前缀开头（等价 `StartsWith()`）。

- 参数 `prefix`：前缀。
- 返回：是时 true。
#### `BasicStringView::starts_with`（方法）

```cpp
bool starts_with(CharT value) const noexcept
```

是否以指定字符开头。

- 参数 `value`：字符。
- 返回：是时 true。
#### `BasicStringView::ends_with`（方法）

```cpp
bool ends_with(BasicStringView suffix) const noexcept
```

是否以指定后缀结尾（等价 `EndsWith()`）。

- 参数 `suffix`：后缀。
- 返回：是时 true。
#### `BasicStringView::ends_with`（方法）

```cpp
bool ends_with(CharT value) const noexcept
```

是否以指定字符结尾。

- 参数 `value`：字符。
- 返回：是时 true。
#### `BasicStringView::contains`（方法）

```cpp
bool contains(CharT value) const noexcept
```

是否包含字符（等价 `Contains()`）。

- 参数 `value`：字符。
- 返回：含有时 true。
#### `BasicStringView::contains`（方法）

```cpp
bool contains(BasicStringView pattern) const noexcept
```

是否包含子串。

- 参数 `pattern`：模式。
- 返回：含有时 true。
#### `BasicStringView::npos`（字段）

```cpp
static constexpr SizeType npos = NPos
```

「未找到」哨兵（等价 `std::string_view::npos`）。

#### `BasicStringView::remove_prefix`（方法）

```cpp
constexpr void remove_prefix(SizeType count) noexcept
```

从头部收窄 个字符（视图自身修改，不拷贝）。

- 参数 `count`：收窄的字符数；超出长度则清空。
#### `BasicStringView::remove_suffix`（方法）

```cpp
constexpr void remove_suffix(SizeType count) noexcept
```

从尾部收窄 个字符（视图自身修改，不拷贝）。

- 参数 `count`：收窄的字符数；超出长度则清空。
#### `BasicStringView::to_string`（方法）

```cpp
BasicString<CharT, Traits> to_string() const
```

拷贝出拥有内存的字符串（等价 `ToString()`）。

- 返回：新的字符串。
#### `BasicString`（类型）

```cpp
class BasicString {
```

类型 `BasicString`：职责与用法见下列公开成员。

#### `BasicString::CharacterType`（别名）

```cpp
using CharacterType = CharT
```

别名 `CharacterType`：等价于声明中的目标类型。

#### `BasicString::TraitsType`（别名）

```cpp
using TraitsType = Traits
```

别名 `TraitsType`：等价于声明中的目标类型。

#### `BasicString::Iterator`（别名）

```cpp
using Iterator = CharT*
```

别名 `Iterator`：等价于声明中的目标类型。

#### `BasicString::ConstIterator`（别名）

```cpp
using ConstIterator = const CharT*
```

别名 `ConstIterator`：等价于声明中的目标类型。

#### `BasicString::ViewType`（别名）

```cpp
using ViewType = BasicStringView<CharT, Traits>
```

别名 `ViewType`：等价于声明中的目标类型。

#### `BasicString::BasicString`（方法）

```cpp
BasicString() noexcept
```

构造空串（只用内联缓冲，不分配堆内存）。

- 说明：无返回值；构造后 Length 为 0、Data() 指向有效空字符串。
#### `BasicString::BasicString`（方法）

```cpp
BasicString(const CharT* text)
```

从 C 字符串构造（拷贝内容）。

- 参数 `text`：以 '\0' 结尾的文本，可为 nullptr。
- 说明：无返回值；text 为 nullptr 或空串时构造出空字符串。
#### `BasicString::BasicString`（方法）

```cpp
BasicString(CharT value, SizeType count)
```

用同一个字符填充 count 次（对应 `new string(char, int)`）。

- 参数 `value`：要重复的字符。
- 参数 `count`：重复次数；为 0 时构造空串。
- 说明：memset 对 1 字节字符是 16/32 字节并行的填充；宽字符走循环。 单次分配、不经过 StringBuilder，count 很大时也不会二次扩容；构造函数无返回值。
#### `BasicString::BasicString`（方法）

```cpp
BasicString(SizeType count, CharT value)
```

同上，但参数顺序按「先个数后字符」——兼容 `String(64, 'z')` 的写法。

- 参数 `count`：重复次数；为 0 时构造空串。
- 参数 `value`：要重复的字符。
- 说明：无返回值；与上一种参数顺序完全等价，仅用于兼容 `String(64, 'z')` 写法。 两个参数都是整型时，只提供 (CharT, SizeType) 会让 `String(64, 'z')` 静默匹配成功：64 变成字符 '@'、'z' 变成计数 122。与其 delete 掉 （那样 `String('z', 64)` 里的 int 字面量又会命中被删的重载）， 不如两个顺序都给出，行为都是"count 个 value"。
#### `BasicString::BasicString`（方法）

```cpp
BasicString(const CharT* text, SizeType length)
```

从「指针 + 长度」构造（拷贝内容）。

- 参数 `text`：起始位置，可为 nullptr（构造空串）。
- 参数 `length`：字符数；为 0 时构造空串。
- 说明：无返回值；text 可以指向内嵌 NUL 的缓冲区，长度按给定值精确拷贝。 这里是全库最热的构造函数，因此直接分两条路径写到底：短串走内联 缓冲（无分配、无容量检查），长串一次 new。走 `AssignRange` 虽然也能得到同样结果，但多了「与自身重叠」的判定和一次容量检查。
#### `BasicString::BasicString`（方法）

```cpp
BasicString(const CharT (&literal)[N])
```

从字符数组构造。 注意：char 缓冲区（如 char[32]）也会匹配到这个重载， 因此长度必须按"遇到 '\0' 为止"计算，而不是直接取 N-1， 否则把局部缓冲当作字符串字面量会得到多余的长度。

- 参数 `literal`：字符数组，长度按遇到第一个 '\0' 计算，而非 N-1。
- 说明：无返回值；也接受局部 char 缓冲区，不会把未使用的数组尾巴算进长度。
#### `BasicString::BasicString`（方法）

```cpp
explicit BasicString(ViewType view) : BasicString(view.Data(), view.Length())
```

从只读视图构造（拷贝内容）。

- 参数 `view`：源视图，可为空。
- 说明：无返回值；显式构造，按视图内容深拷贝。
#### `BasicString::BasicString`（方法）

```cpp
BasicString(const BasicString& other)
```

拷贝构造：**深拷贝**（值语义）。

- 参数 `other`：要复制的源字符串。
- 说明：无返回值；构造完成后两者各自持有独立缓冲，互不影响。
#### `BasicString::BasicString`（方法）

```cpp
BasicString(BasicString&& other) noexcept
```

移动构造：窃取堆缓冲；内联串则搬运内容，源串变为空串

- 参数 `other`：源字符串，构造后内容为空。
- 说明：noexcept，无返回值；移动后 other 仍可正常使用。
#### `BasicString::operator`（方法）

```cpp
BasicString& operator=(const BasicString& other)
```

拷贝赋值（深拷贝，异常安全：先构造副本再交换）。

- 参数 `other`：赋值源字符串。
- 返回：*this 的引用，便于链式赋值；自赋值时不做任何事。
#### `BasicString::operator`（方法）

```cpp
BasicString& operator=(BasicString&& other) noexcept
```

移动赋值。

- 参数 `other`：源字符串，赋值后内容为空。
- 返回：*this 的引用；noexcept 且自赋值安全。
#### `BasicString::~BasicString`（方法）

```cpp
~BasicString()
```

析构：释放自持的堆缓冲。

- 说明：无返回值；内联缓冲无需释放。
#### `BasicString::FromStd`（方法）

```cpp
static BasicString FromStd(const std::basic_string<CharT>& value)
```

从 std::basic_string 构造（互操作）

- 参数 `value`：源 std 字符串，可为空；按内容拷贝，不共享缓冲。
- 返回：内容相同的新字符串；value 为空时返回空串。
#### `BasicString::Build`（方法）

```cpp
static BasicString Build(SizeType length, Writer&& writer)
```

预分配 length 个字符，交给 writer 原地填充，返回不可变串。 与"先建临时 List 再 CreateFrom"等价，但少一次整串拷贝。大文本的 ToUpper / 跨宽度转换里，这次拷贝和转换内核本身一样贵（1MB 文本 实测省掉约三成时间）。

- 参数 `length`：预分配的字符数，不含结尾空字符；为 0 时返回空串。
- 参数 `writer`：接受可写字符指针的一元可调用对象，须写满 length 个字符。
- 返回：由 writer 填充内容的字符串，自动补齐结尾空字符。
- 说明：writer 未写满的位置内容未初始化，调用方有责任写满整个区间。
#### `BasicString::Data`（方法）

```cpp
const CharT* Data() const noexcept
```

返回指向内部字符缓冲的只读指针，缓冲恒以 '\0' 结尾。

- 返回：字符指针；空串指向内联缓冲的有效空字符串，不为 nullptr。
#### `BasicString::CStr`（方法）

```cpp
const CharT* CStr() const noexcept
```

以 NUL 结尾的只读 C 字符串。

- 返回：与 Data() 相同的 C 字符串指针，空串也保证有效。
- 说明：存储改造后缓冲恒以 '\0' 结尾，空串返回其内联缓冲（永远是有效指针）， 因此这里不再需要空指针特判。
#### `BasicString::MutableData`（方法）

```cpp
CharT* MutableData() noexcept
```

可写的底层指针（长度之后仍是 '\0'）。

- 返回：可写字符指针；修改后调用方须保证仍以 '\0' 结尾。
#### `BasicString::View`（方法）

```cpp
ViewType View() const noexcept
```

转为只读视图（零拷贝）。

- 返回：覆盖当前全部字符的视图；源串销毁或扩容后视图失效。
#### `BasicString::ViewType`（方法）

```cpp
operator ViewType() const noexcept
```

隐式转只读视图，便于把 String 直接传给收 view 的函数。

- 返回：零拷贝的只读视图；不延长本串的生命周期。
#### `BasicString::Length`（方法）

```cpp
SizeType Length() const noexcept
```

返回当前字符数，不含结尾空字符。

- 返回：字符数，恒不大于 Capacity()。
#### `BasicString::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断字符串是否不含任何字符。

- 返回：Length() 为 0 时返回 true。
#### `BasicString::At`（方法）

```cpp
CharT At(SizeType index) const noexcept
```

按下标取只读字符，越界为未定义行为。

- 参数 `index`：字符下标，须小于 Length()。
- 返回：指定位置的字符值。
#### `BasicString::operator`（方法）

```cpp
CharT operator[](SizeType index) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
CharT& operator[](SizeType index) noexcept
```

可写下标访问（越界为未定义行为）。

- 参数 `index`：下标。
- 返回：字符引用。
#### `BasicString::Begin`（方法）

```cpp
CharT* Begin() noexcept
```

返回指向首字符的可写迭代器。

- 返回：指向字符缓冲首地址的指针。
#### `BasicString::Begin`（方法）

```cpp
ConstIterator Begin() const noexcept
```

返回指向首字符的只读迭代器。

- 返回：指向字符缓冲首地址的常量指针。
#### `BasicString::End`（方法）

```cpp
CharT* End() noexcept
```

返回指向尾后位置（结尾空字符处）的可写迭代器。

- 返回：characters + Length()；不可解引用。
#### `BasicString::End`（方法）

```cpp
ConstIterator End() const noexcept
```

返回指向尾后位置的只读迭代器。

- 返回：characters + Length() 对应的常量指针；不可解引用。
#### `BasicString::ToStdString`（方法）

```cpp
std::basic_string<CharT> ToStdString() const
```

转为 std::basic_string（互操作）

- 返回：内容相同的 std::basic_string 副本，可包含内嵌 NUL。
#### `BasicString::SharedCount`（方法）

```cpp
SizeType SharedCount() const noexcept
```

兼容接口：字符串不再共享缓冲，恒为 1。

- 返回：恒为 1。
#### `BasicString::SubString`（方法）

```cpp
BasicString SubString(SizeType start, SizeType count = InvalidIndex) const
```

取子串（**复制**）。

- 参数 `start`：起始下标。
- 参数 `count`：字符数；`InvalidIndex` 表示到末尾。
- 返回：新的字符串。
- 说明：存储改为自持缓冲后，不再有「尾部切片共享缓冲」这种半共享状态： 需要零拷贝请看 `View` / `SubView`。
#### `BasicString::SubView`（方法）

```cpp
ViewType SubView(SizeType start, SizeType count = InvalidIndex) const noexcept
```

取子视图（零拷贝）。

- 参数 `start`：起始下标。
- 参数 `count`：字符数；`InvalidIndex` 表示到末尾。
- 返回：子视图。
#### `BasicString::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前已分配的字符容量（不含结尾 '\0'）。

- 返回：可容纳的字符数，恒不小于 Length()。
#### `BasicString::IsInlineStorage`（方法）

```cpp
bool IsInlineStorage() const noexcept
```

是否正在使用内联缓冲（诊断用：确认短串没有堆分配）。

- 返回：characters 指向内联缓冲时返回 true。
#### `BasicString::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

预留容量，避免后续追加反复重分配。

- 参数 `capacity`：期望的字符容量；不大于当前容量时不动作。
- 说明：无返回值；不改变内容，但可能使已有指针与视图失效。
#### `BasicString::Clear`（方法）

```cpp
void Clear() noexcept
```

清空内容但保留容量。

- 说明：noexcept，无返回值；长度置 0 并写入结尾空字符，容量保持不变。
#### `BasicString::Resize`（方法）

```cpp
void Resize(SizeType newLength, CharT fill = CharT(0))
```

改长度：变短即截断，变长用 填充。

- 参数 `newLength`：新的字符数；变短时直接截断并补结尾空字符。
- 参数 `fill`：扩展时用于填充新增位置的字符，默认 '\0'。
- 说明：无返回值；必要时扩容，1 字节字符的填充走 memset。
#### `BasicString::PushBack`（方法）

```cpp
ASL_FORCEINLINE void PushBack(CharT value)
```

追加一个字符。

- 参数 `value`：要追加的字符。
- 说明：无返回值；必要时扩容，追加后重新写入结尾空字符。
#### `BasicString::PushBackSlow`（方法）

```cpp
void PushBackSlow(CharT value)
```

PushBack 的慢路径：容量不足时扩容后再写入。

- 参数 `value`：要追加的字符。
#### `BasicString::Append`（方法）

```cpp
ASL_FORCEINLINE BasicString& Append(const CharT* text, SizeType length)
```

追加一段内容（处理自追加）。

- 参数 `text`：源起始位置。
- 参数 `length`：字符数。
- 返回：自身引用。
#### `BasicString::Append`（方法）

```cpp
BasicString& Append(const CharT* text)
```

追加 C 字符串。

- 参数 `text`：源文本，可为 nullptr。
- 返回：自身引用。
#### `BasicString::Append`（方法）

```cpp
BasicString& Append(ViewType view)
```

追加视图内容。

- 参数 `view`：源视图。
- 返回：自身引用。
#### `BasicString::Append`（方法）

```cpp
BasicString& Append(const BasicString& other)
```

追加另一个字符串。

- 参数 `other`：源字符串。
- 返回：自身引用。
#### `BasicString::Append`（方法）

```cpp
BasicString& Append(CharT value)
```

追加一个字符（与 `PushBack` 等价，便于链式写法）。

- 参数 `value`：字符。
- 返回：自身引用。
#### `BasicString::operator`（方法）

```cpp
BasicString& operator+=(ViewType view)
```

追加视图。

- 参数 `view`：源视图。
- 返回：自身引用。
#### `BasicString::operator`（方法）

```cpp
BasicString& operator+=(const BasicString& other)
```

追加字符串。

- 参数 `other`：源字符串。
- 返回：自身引用。
#### `BasicString::operator`（方法）

```cpp
BasicString& operator+=(const CharT* text)
```

追加 C 字符串。

- 参数 `text`：源文本。
- 返回：自身引用。
#### `BasicString::operator`（方法）

```cpp
BasicString& operator+=(CharT value)
```

追加字符。

- 参数 `value`：字符。
- 返回：自身引用。
#### `BasicString::Assign`（方法）

```cpp
void Assign(const CharT* text, SizeType length)
```

整体赋值为一段内容（处理自赋值）。

- 参数 `text`：源字符区间首地址，可为 nullptr（清空）。
- 参数 `length`：要复制的字符数。
- 说明：无返回值；源与自身缓冲重叠时先拷到临时缓冲。
#### `BasicString::Assign`（方法）

```cpp
void Assign(ViewType view)
```

整体赋值为视图内容。

- 参数 `view`：源视图，可为空。
- 说明：无返回值；按视图长度精确复制，不依赖结尾空字符。
#### `BasicString::ToLowerInPlace`（方法）

```cpp
void ToLowerInPlace() noexcept
```

原地转小写（无分配；值语义下最省的写法）。

- 说明：noexcept，无返回值；只折叠 ASCII 字母，非 ASCII 字节不变。
#### `BasicString::ToUpperInPlace`（方法）

```cpp
void ToUpperInPlace() noexcept
```

原地转大写（无分配）。

- 说明：noexcept，无返回值；只折叠 ASCII 字母，非 ASCII 字节不变。
#### `BasicString::ShrinkToFit`（方法）

```cpp
void ShrinkToFit()
```

把容量收缩到刚好容纳当前内容（短串会退回内联缓冲）。

- 说明：无返回值；容量已恰好或不足时直接返回，否则重新分配并复制。
#### `BasicString::Swap`（方法）

```cpp
void Swap(BasicString& other) noexcept
```

交换两个字符串的内容。

- 参数 `other`：要交换的另一个字符串。
- 说明：noexcept，无返回值；通过三次移动实现，自交换时不动作。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(CharT value) const noexcept
```

查找字符，返回下标；未找到返回 InvalidIndex

- 参数 `value`：要查找的字符。
- 返回：首次出现的下标（0 基）；未找到返回 InvalidIndex。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(CharT value, SizeType start) const noexcept
```

从 start 开始查找字符

- 参数 `value`：要查找的字符。
- 参数 `start`：起始下标；大于等于 Length() 时直接返回 InvalidIndex。
- 返回：从 start 起首次出现的下标；未找到返回 InvalidIndex。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(CharT value) const noexcept
```

反向查找字符（对应 `String.LastIndexOf(char)`）

- 参数 `value`：要查找的字符。
- 返回：最后一次出现的下标；未找到返回 InvalidIndex。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(CharT value, SizeType start) const noexcept
```

从 start 开始向前查找字符（对应 `String.LastIndexOf(char, int)`）。

- 参数 `value`：要查找的字符。
- 参数 `start`：起始下标（含）。越界时按"从末尾开始"处理，不抛异常。
- 返回：下标；未命中返回 `InvalidIndex`。
#### `BasicString::IndexOfAny`（方法）

```cpp
SizeType IndexOfAny(const CharT* values, SizeType valueCount) const noexcept
```

首个出现在候选集合中的字符下标（对应 `String.IndexOfAny`）

- 参数 `values`：候选字符数组。
- 参数 `valueCount`：候选字符个数。
- 返回：下标；没有命中返回 InvalidIndex。
- 说明：候选集只有 1 个时退回 IndexOf（那是 SIMD / memchr 路径）； 多候选且为 1 字节字符时走 SSE2/AVX2 多候选比较（候选数不大于 8）， 其余宽度或大候选集退回逐字符双重循环。
#### `BasicString::IndexOfAny`（方法）

```cpp
SizeType IndexOfAny(ViewType values) const noexcept
```

同上，候选集用视图给出

- 参数 `values`：候选字符视图。
- 返回：下标；没有命中返回 InvalidIndex。
#### `BasicString::LastIndexOfAny`（方法）

```cpp
SizeType LastIndexOfAny(const CharT* values, SizeType valueCount) const noexcept
```

最后一个出现在候选集合中的字符下标（对应 `String.LastIndexOfAny`）

- 参数 `values`：候选字符数组。
- 参数 `valueCount`：候选字符个数。
- 返回：下标；没有命中返回 InvalidIndex。
#### `BasicString::LastIndexOfAny`（方法）

```cpp
SizeType LastIndexOfAny(ViewType values) const noexcept
```

同上，候选集用视图给出

- 参数 `values`：候选字符视图。
- 返回：下标；没有命中返回 InvalidIndex。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(const BasicString& pattern) const noexcept
```

查找子串（朴素 + 首字符 SIMD 预筛）

- 参数 `pattern`：要查找的子串，可为空串。
- 返回：首次出现的下标；空子串返回 0，未找到返回 InvalidIndex。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(const CharT* pattern) const noexcept
```

裸指针版本：`s.IndexOf("abc")` 不该为一次查找构造一个 String （构造要分配 + 拷贝 + 原子增引用计数，查找本身可能只有几次比较）

- 参数 `pattern`：要查找的 C 字符串，nullptr 视为空串。
- 返回：首次出现的下标；未找到返回 InvalidIndex。
#### `BasicString::IndexOfSpan`（方法）

```cpp
SizeType IndexOfSpan(const CharT* pattern, SizeType patternLength) const noexcept
```

子串查找的指针 + 长度核心，避免为一次查找构造临时字符串。

- 参数 `pattern`：子串首地址，可与本串缓冲重叠。
- 参数 `patternLength`：子串字符数；为 0 时返回 0。
- 返回：首次出现的下标；未找到返回 InvalidIndex。
#### `BasicString::IndexOfSpan`（方法）

```cpp
SizeType IndexOfSpan(const CharT* pattern, SizeType patternLength, SizeType start) const noexcept
```

从 start 开始查找子串（对应 `String.IndexOf(string, int)`）。

- 参数 `pattern`：子串起始位置。
- 参数 `patternLength`：子串长度。
- 参数 `start`：起始下标。越界时按"已到末尾"处理（.NET 会抛异常）。
- 返回：下标；未命中返回 `InvalidIndex`。
#### `BasicString::LastIndexOfSpan`（方法）

```cpp
SizeType LastIndexOfSpan(const CharT* pattern, SizeType patternLength) const noexcept
```

反向查找子串（对应 `String.LastIndexOf(string)`）。

- 参数 `pattern`：子串起始位置。
- 参数 `patternLength`：子串长度。
- 返回：下标；未命中返回 `InvalidIndex`；空串返回 Length。
#### `BasicString::LastIndexOfSpan`（方法）

```cpp
SizeType LastIndexOfSpan(const CharT* pattern, SizeType patternLength, SizeType start) const noexcept
```

从 start 开始反向查找子串（对应 `String.LastIndexOf(string, int)`）。

- 参数 `pattern`：子串起始位置。
- 参数 `patternLength`：子串长度。
- 参数 `start`：搜索起点：匹配必须整体落在 `[0, start]` 之内。
- 返回：下标；未命中返回 `InvalidIndex`。
- 说明：注意 .NET 的口径不是"起点在 start 之前"，而是"匹配的最后一位不超过 start"： `"abc".LastIndexOf("bc", 1) == -1`（虽然 "bc" 起于 1，但末位是 2）。 空串的返回值是 `min(start + 1, Length)`。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(ViewType pattern) const noexcept
```

查找子串视图的下标（零拷贝）。

- 参数 `pattern`：待查找视图。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(const BasicString& pattern, SizeType start) const noexcept
```

从 start 开始查找子串（对应 `String.IndexOf(string, int)`）。

- 参数 `pattern`：待查找子串。
- 参数 `start`：起始下标。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(const CharT* pattern, SizeType start) const noexcept
```

同上，裸指针版本（不构造临时 String）。

- 参数 `pattern`：待查找子串。
- 参数 `start`：起始下标。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(ViewType pattern, SizeType start) const noexcept
```

同上，零拷贝视图版本。

- 参数 `pattern`：待查找视图。
- 参数 `start`：起始下标。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(const BasicString& pattern) const noexcept
```

反向查找子串（对应 `String.LastIndexOf(string)`）。

- 参数 `pattern`：待查找子串。
- 返回：下标；未找到返回 `InvalidIndex`；空串返回 Length。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(const CharT* pattern) const noexcept
```

同上，裸指针版本。

- 参数 `pattern`：待查找子串。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(ViewType pattern) const noexcept
```

同上，零拷贝视图版本。

- 参数 `pattern`：待查找视图。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(const BasicString& pattern, SizeType start) const noexcept
```

从 start 开始反向查找子串（对应 `String.LastIndexOf(string, int)`）。

- 参数 `pattern`：待查找子串。
- 参数 `start`：搜索起点（含）。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(const CharT* pattern, SizeType start) const noexcept
```

同上，裸指针版本。

- 参数 `pattern`：待查找子串。
- 参数 `start`：搜索起点（含）。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::LastIndexOf`（方法）

```cpp
SizeType LastIndexOf(ViewType pattern, SizeType start) const noexcept
```

同上，零拷贝视图版本。

- 参数 `pattern`：待查找视图。
- 参数 `start`：搜索起点（含）。
- 返回：下标；未找到返回 `InvalidIndex`。
#### `BasicString::Contains`（方法）

```cpp
bool Contains(const BasicString& value) const noexcept
```

判断是否包含指定子串（序数比较）。

- 参数 `value`：要查找的子串，可为空串（恒为包含）。
- 返回：找到时返回 true，否则 false。
#### `BasicString::Contains`（方法）

```cpp
bool Contains(const CharT* value) const noexcept
```

判断是否包含 C 字符串表示的子串（序数比较）。

- 参数 `value`：要查找的 C 字符串，nullptr 视为空串。
- 返回：找到时返回 true，否则 false。
#### `BasicString::Contains`（方法）

```cpp
bool Contains(ViewType value) const noexcept
```

是否包含指定视图内容（零拷贝）。

- 参数 `value`：待查找视图。
- 返回：包含时为 true。
#### `BasicString::Contains`（方法）

```cpp
bool Contains(CharT value) const noexcept
```

判断是否存在指定字符。

- 参数 `value`：要查找的字符。
- 返回：存在返回 true，否则 false。
#### `BasicString::StartsWith`（方法）

```cpp
bool StartsWith(const BasicString& prefix) const noexcept
```

判断是否以指定子串开头（序数比较）。

- 参数 `prefix`：前缀子串；空前缀恒为 true。
- 返回：开头完全匹配时返回 true，否则 false。
#### `BasicString::StartsWith`（方法）

```cpp
bool StartsWith(const CharT* prefix) const noexcept
```

判断是否以 C 字符串表示的子串开头。

- 参数 `prefix`：前缀 C 字符串，nullptr 视为空串。
- 返回：开头完全匹配时返回 true，否则 false。
#### `BasicString::StartsWith`（方法）

```cpp
bool StartsWith(ViewType prefix) const noexcept
```

是否以指定视图开头（零拷贝）。

- 参数 `prefix`：前缀视图。
- 返回：是则为 true。
#### `BasicString::StartsWith`（方法）

```cpp
bool StartsWith(CharT prefix) const noexcept
```

判断是否以指定字符开头。

- 参数 `prefix`：要比较的首字符。
- 返回：非空串且首字符相同时返回 true。
#### `BasicString::StartsWithSpan`（方法）

```cpp
bool StartsWithSpan(const CharT* prefix, SizeType prefixLength) const noexcept
```

前缀判断的指针 + 长度核心，不构造临时字符串。

- 参数 `prefix`：前缀首地址。
- 参数 `prefixLength`：前缀字符数；为 0 时返回 true，大于本串长度时返回 false。
- 返回：开头完全匹配时返回 true，否则 false。
#### `BasicString::EndsWith`（方法）

```cpp
bool EndsWith(const BasicString& suffix) const noexcept
```

判断是否以指定子串结尾（序数比较）。

- 参数 `suffix`：后缀子串；空后缀恒为 true。
- 返回：末尾完全匹配时返回 true，否则 false。
#### `BasicString::EndsWith`（方法）

```cpp
bool EndsWith(const CharT* suffix) const noexcept
```

判断是否以 C 字符串表示的子串结尾。

- 参数 `suffix`：后缀 C 字符串，nullptr 视为空串。
- 返回：末尾完全匹配时返回 true，否则 false。
#### `BasicString::EndsWith`（方法）

```cpp
bool EndsWith(ViewType suffix) const noexcept
```

是否以指定视图结尾（零拷贝）。

- 参数 `suffix`：后缀视图。
- 返回：是则为 true。
#### `BasicString::EndsWith`（方法）

```cpp
bool EndsWith(CharT suffix) const noexcept
```

判断是否以指定字符结尾。

- 参数 `suffix`：要比较的末字符。
- 返回：非空串且末字符相同时返回 true。
#### `BasicString::EndsWithSpan`（方法）

```cpp
bool EndsWithSpan(const CharT* suffix, SizeType suffixLength) const noexcept
```

后缀判断的指针 + 长度核心，不构造临时字符串。

- 参数 `suffix`：后缀首地址。
- 参数 `suffixLength`：后缀字符数；为 0 时返回 true，大于本串长度时返回 false。
- 返回：末尾完全匹配时返回 true，否则 false。
#### `BasicString::Trim`（方法）

```cpp
BasicString Trim() const
```

去掉首尾的 ASCII 空白字符，返回新串（原串不变）。

- 返回：去掉首尾空白后的新字符串；全为空白时返回空串。
#### `BasicString::TrimStart`（方法）

```cpp
BasicString TrimStart() const
```

去掉开头的 ASCII 空白字符，返回新串。

- 返回：去掉首部空白后的新字符串。
#### `BasicString::TrimEnd`（方法）

```cpp
BasicString TrimEnd() const
```

去掉结尾的 ASCII 空白字符，返回新串。

- 返回：去掉尾部空白后的新字符串。
#### `BasicString::PadLeft`（方法）

```cpp
BasicString PadLeft(SizeType totalWidth, CharT padding = CharT(' ')) const
```

在左侧填充字符直到达到指定总宽度。

- 参数 `totalWidth`：目标总宽度（字符数）；不大于当前长度时返回内容相同的副本。
- 参数 `padding`：用于左侧填充的字符，默认为空格。
- 返回：左侧补齐后的新字符串，长度恰为 totalWidth。
#### `BasicString::PadRight`（方法）

```cpp
BasicString PadRight(SizeType totalWidth, CharT padding = CharT(' ')) const
```

在右侧填充字符直到达到指定总宽度。

- 参数 `totalWidth`：目标总宽度（字符数）；不大于当前长度时返回内容相同的副本。
- 参数 `padding`：用于右侧填充的字符，默认为空格。
- 返回：右侧补齐后的新字符串，长度恰为 totalWidth。
#### `BasicString::Replace`（方法）

```cpp
BasicString Replace(CharT oldValue, CharT newValue) const
```

字符替换

- 参数 `oldValue`：要被替换的字符。
- 参数 `newValue`：替换后的字符；与 oldValue 相等时不产生变化。
- 返回：所有匹配字符被替换后的新串；未出现时返回内容相同的副本。
#### `BasicString::Replace`（方法）

```cpp
BasicString Replace(const BasicString& oldValue, const BasicString& newValue) const
```

子串替换（全部出现位置）

- 参数 `oldValue`：要被替换的子串；为空或长度超过本串时不改动。
- 参数 `newValue`：用于替换的子串，可为空（表示删除所有匹配）。
- 返回：替换全部出现位置后的新字符串。
#### `BasicString::Replace`（方法）

```cpp
BasicString Replace(const CharT* oldValue, const CharT* newValue) const
```

字符串替换（C 字符串版，不构造临时 `BasicString`）

- 参数 `oldValue`：要替换的子串。
- 参数 `newValue`：替换成的子串。
- 返回：替换后的新串。
#### `BasicString::Replace`（方法）

```cpp
BasicString Replace(ViewType oldValue, ViewType newValue) const
```

字符串替换（视图版，零拷贝输入）。

- 参数 `oldValue`：要替换的子串。
- 参数 `newValue`：替换成的子串。
- 返回：替换后的新串。
#### `BasicString::Replace`（方法）

```cpp
BasicString Replace(const CharT* oldData, SizeType oldLength, const CharT* newData, SizeType newLength) const
```

字符串替换（指针 + 长度核心）

- 参数 `oldData`：原子串起始位置。
- 参数 `oldLength`：原子串长度。
- 参数 `newData`：新子串起始位置。
- 参数 `newLength`：新子串长度。
- 返回：替换后的新串。
#### `BasicString::ToLower`（方法）

```cpp
BasicString ToLower() const
```

把 ASCII 大写字母转为小写，返回新串（原串不变）。

- 返回：转换后的新字符串；空串返回内容相同的副本。
- 说明：非 ASCII 字节原样保留；无 ICU，不做 Unicode 大小写折叠。
#### `BasicString::ToUpper`（方法）

```cpp
BasicString ToUpper() const
```

把 ASCII 小写字母转为大写，返回新串（原串不变）。

- 返回：转换后的新字符串；空串返回内容相同的副本。
- 说明：非 ASCII 字节原样保留；无 ICU，不做 Unicode 大小写折叠。
#### `BasicString::Reverse`（方法）

```cpp
BasicString Reverse() const
```

返回字符顺序颠倒的新串（原串不变）。

- 返回：首尾颠倒后的新字符串；按字符而非字节反转。
#### `BasicString::Split`（方法）

```cpp
Collections::List<BasicString> Split(CharT separator) const
```

按分隔符切分，每段各自拥有内存。

- 参数 `separator`：用作分隔符的单个字符。
- 返回：切分出的字符串列表；连续分隔符会产生空串片段。
#### `BasicString::Join`（方法）

```cpp
static BasicString Join(CharT separator, const Collections::List<BasicString>& parts)
```

用分隔符连接多个字符串

- 参数 `separator`：各片段之间的分隔字符。
- 参数 `parts`：要连接的字符串列表；为空时返回空串。
- 返回：用分隔符连接后的新字符串。
#### `BasicString::IsNullOrEmpty`（方法）

```cpp
static bool IsNullOrEmpty(const BasicString& value) noexcept
```

对应 String.IsNullOrEmpty

- 参数 `value`：待判断的字符串；本重载接收引用，不存在真正的 null。
- 返回：Length() 为 0 时返回 true。
#### `BasicString::IsNullOrWhiteSpace`（方法）

```cpp
static bool IsNullOrWhiteSpace(const BasicString& value) noexcept
```

对应 String.IsNullOrWhiteSpace

- 参数 `value`：待判断的字符串。
- 返回：为空或全部由 ASCII 空白字符组成时返回 true。
#### `BasicString::Equals`（方法）

```cpp
static bool Equals(const BasicString& left, const BasicString& right, StringComparison comparison) noexcept
```

对应 String.Equals(a, b, StringComparison)

#### `BasicString::Compare`（方法）

```cpp
static int Compare(const BasicString& left, const BasicString& right) noexcept
```

对应 String.Compare(a, b)

- 参数 `left`：左侧字符串。
- 参数 `right`：右侧字符串。
- 返回：left 较小时返回负数，相等返回 0，较大返回正数。
#### `BasicString::Compare`（方法）

```cpp
static int Compare(const BasicString& left, const BasicString& right, StringComparison comparison) noexcept
```

对应 String.Compare(a, b, StringComparison)

#### `BasicString::CompareOrdinal`（方法）

```cpp
static int CompareOrdinal(const BasicString& left, const BasicString& right) noexcept
```

对应 String.CompareOrdinal

- 参数 `left`：左侧字符串。
- 参数 `right`：右侧字符串。
- 返回：按字符无符号值逐位比较的三路结果：负数 / 0 / 正数。
#### `BasicString::CompareOrdinalRaw`（方法）

```cpp
static int CompareOrdinalRaw(const CharT* left, SizeType leftLength, const CharT* right, SizeType rightLength) noexcept
```

序数比较核心（指针 + 长度，不构造 BasicString）。

- 参数 `left`：左串起始位置。
- 参数 `leftLength`：左串长度。
- 参数 `right`：右串起始位置。
- 参数 `rightLength`：右串长度。
- 返回：负数 / 0 / 正数。
#### `BasicString::CompareOrdinal`（方法）

```cpp
static int CompareOrdinal(const CharT* left, const CharT* right) noexcept
```

对应 String.CompareOrdinal（C 字符串版，不构造临时串）。

- 参数 `left`：左串。
- 参数 `right`：右串。
- 返回：负数 / 0 / 正数。
#### `BasicString::Compare`（方法）

```cpp
static int Compare(const CharT* left, const CharT* right) noexcept
```

对应 String.Compare（C 字符串版，序数比较）。

- 参数 `left`：左串。
- 参数 `right`：右串。
- 返回：负数 / 0 / 正数。
#### `BasicString::Equals`（方法）

```cpp
static bool Equals(const CharT* left, const CharT* right) noexcept
```

对应 String.Equals（C 字符串版，序数比较）。

- 参数 `left`：左串。
- 参数 `right`：右串。
- 返回：相等时为 true。
#### `BasicString::IsNullOrEmpty`（方法）

```cpp
static bool IsNullOrEmpty(const CharT* value) noexcept
```

对应 String.IsNullOrEmpty（不构造临时串）。

- 参数 `value`：待判断的 C 字符串，可为 nullptr。
- 返回：为 nullptr 或空串时返回 true。
#### `BasicString::IsNullOrWhiteSpace`（方法）

```cpp
static bool IsNullOrWhiteSpace(const CharT* value) noexcept
```

对应 String.IsNullOrWhiteSpace（不构造临时串）。

- 参数 `value`：待判断的 C 字符串，可为 nullptr。
- 返回：为 nullptr、空串或全空白时返回 true。
#### `BasicString::Concat`（方法）

```cpp
static BasicString Concat(const BasicString& left, const BasicString& right)
```

对应 String.Concat(a, b)（operator+ 的函数据版本，便于泛型调用）

- 参数 `left`：第一段字符串。
- 参数 `right`：第二段字符串，追加在 left 之后。
- 返回：两串依次拼接后的新字符串。
#### `BasicString::Join`（方法）

```cpp
static BasicString Join(const BasicString& separator, const Collections::List<BasicString>& parts)
```

对应 String.Join(string, IEnumerable<string>)

#### `BasicString::Join`（方法）

```cpp
static BasicString Join(const CharT* separator, const Collections::List<BasicString>& parts)
```

用 C 字符串分隔符连接（不构造临时 `BasicString`）。

- 参数 `separator`：分隔符文本。
- 参数 `parts`：要连接的片段。
- 返回：连接结果。
#### `BasicString::Join`（方法）

```cpp
static BasicString Join(ViewType separator, const Collections::List<BasicString>& parts)
```

用视图分隔符连接（零拷贝输入）。

- 参数 `separator`：分隔符视图。
- 参数 `parts`：要连接的片段。
- 返回：连接结果。
- 说明：旧实现是循环 `result = result + part`，每轮都重新分配并整段拷贝， 复杂度 O(n²)。这里先累加总长度，再一次分配写完。
#### `BasicString::Join`（方法）

```cpp
static BasicString Join(ViewType separator, const Collections::List<ViewType>& parts)
```

用视图分隔符连接一组**视图**片段（零拷贝输入、一次分配输出）。

- 参数 `separator`：分隔符视图。
- 参数 `parts`：要连接的片段视图。
- 返回：连接结果。
- 说明：与 `SplitView` 配对使用可以做到"切分与重新拼接全程不复制片段"： 只有最终结果分配一次内存。
#### `BasicString::Join`（方法）

```cpp
static BasicString Join(CharT separator, const Collections::List<ViewType>& parts)
```

用单字符分隔符连接一组视图片段。

- 参数 `separator`：分隔字符。
- 参数 `parts`：要连接的片段视图。
- 返回：连接结果。
#### `BasicString::Equals`（方法）

```cpp
bool Equals(const BasicString& other, StringComparison comparison) const noexcept
```

对应 String.Equals(string, StringComparison)（实例版本）

- 参数 `other`：要比较的另一个字符串。
- 参数 `comparison`：比较方式：Ordinal 逐字符，IgnoreCase 折叠 ASCII 大小写。
- 返回：两串长度相同且按指定方式逐字符相等时返回 true。
#### `BasicString::StartsWith`（方法）

```cpp
bool StartsWith(const BasicString& prefix, StringComparison comparison) const noexcept
```

对应 String.StartsWith(string, StringComparison)

- 参数 `prefix`：前缀字符串，空前缀恒为 true。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：开头按指定方式匹配时返回 true。
#### `BasicString::StartsWith`（方法）

```cpp
bool StartsWith(const CharT* prefix, StringComparison comparison) const noexcept
```

判断 C 字符串前缀（按指定比较方式）。

- 参数 `prefix`：前缀 C 字符串，nullptr 视为空串。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：开头按指定方式匹配时返回 true。
#### `BasicString::StartsWithSpan`（方法）

```cpp
bool StartsWithSpan(const CharT* prefix, SizeType prefixLength, StringComparison comparison) const noexcept
```

函数 `StartsWithSpan`：按参数完成对应操作。

- 参数 `prefix`：输入参数 `prefix`。
- 参数 `prefixLength`：输入参数 `prefixLength`。
- 参数 `comparison`：输入参数 `comparison`。
- 返回：操作结果。
#### `BasicString::EndsWith`（方法）

```cpp
bool EndsWith(const BasicString& suffix, StringComparison comparison) const noexcept
```

对应 String.EndsWith(string, StringComparison)

- 参数 `suffix`：后缀字符串，空后缀恒为 true。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：末尾按指定方式匹配时返回 true。
#### `BasicString::EndsWith`（方法）

```cpp
bool EndsWith(const CharT* suffix, StringComparison comparison) const noexcept
```

判断 C 字符串后缀（按指定比较方式）。

- 参数 `suffix`：后缀 C 字符串，nullptr 视为空串。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：末尾按指定方式匹配时返回 true。
#### `BasicString::EndsWithSpan`（方法）

```cpp
bool EndsWithSpan(const CharT* suffix, SizeType suffixLength, StringComparison comparison) const noexcept
```

函数 `EndsWithSpan`：按参数完成对应操作。

- 参数 `suffix`：输入参数 `suffix`。
- 参数 `suffixLength`：输入参数 `suffixLength`。
- 参数 `comparison`：输入参数 `comparison`。
- 返回：操作结果。
#### `BasicString::Contains`（方法）

```cpp
bool Contains(const BasicString& value, StringComparison comparison) const noexcept
```

对应 String.Contains(string, StringComparison)

- 参数 `value`：要查找的子串。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：存在按指定方式匹配的子串时返回 true。
#### `BasicString::Contains`（方法）

```cpp
bool Contains(const CharT* value, StringComparison comparison) const noexcept
```

按指定比较方式查找 C 字符串子串。

- 参数 `value`：要查找的 C 字符串，nullptr 视为空串。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：存在匹配子串时返回 true。
#### `BasicString::Contains`（方法）

```cpp
bool Contains(CharT value, StringComparison comparison) const noexcept
```

对应 String.Contains(char, StringComparison)（忽略大小写时的字符版）

- 参数 `value`：要查找的字符。
- 参数 `comparison`：比较方式；忽略大小写时按 ASCII 折叠后比较。
- 返回：存在匹配字符时返回 true，否则 false。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(const BasicString& pattern, StringComparison comparison) const noexcept
```

对应 String.IndexOf(string, StringComparison)

- 参数 `pattern`：要查找的子串，可为空串。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：首个匹配下标；未找到返回 InvalidIndex，空子串返回 0。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(const CharT* pattern, StringComparison comparison) const noexcept
```

按指定比较方式查找 C 字符串子串。

- 参数 `pattern`：要查找的 C 字符串，nullptr 视为空串。
- 参数 `comparison`：比较方式：Ordinal 或忽略 ASCII 大小写。
- 返回：首个匹配下标；未找到返回 InvalidIndex。
#### `BasicString::IndexOfSpan`（方法）

```cpp
SizeType IndexOfSpan(const CharT* pattern, SizeType patternLength, StringComparison comparison) const noexcept
```

函数 `IndexOfSpan`：按参数完成对应操作。

- 参数 `pattern`：输入参数 `pattern`。
- 参数 `patternLength`：输入参数 `patternLength`。
- 参数 `comparison`：输入参数 `comparison`。
- 返回：操作结果。
#### `BasicString::IndexOf`（方法）

```cpp
SizeType IndexOf(const BasicString& pattern, SizeType startIndex, StringComparison comparison) const noexcept
```

对应 String.IndexOf(string, int, StringComparison)

#### `BasicString::ToUpperInvariant`（方法）

```cpp
BasicString ToUpperInvariant() const
```

对应 String.ToUpperInvariant / ToLowerInvariant （本库无区域设置，Invariant 就是 ASCII 折叠）

- 返回：ASCII 大写化后的新字符串，等价于 ToUpper()。
#### `BasicString::ToLowerInvariant`（方法）

```cpp
BasicString ToLowerInvariant() const
```

转为小写，不依赖区域设置。

- 返回：ASCII 小写化后的新字符串，等价于 ToLower()。
#### `BasicString::TrimStart`（方法）

```cpp
BasicString TrimStart(CharT trimValue) const
```

对应 String.TrimStart(char) / TrimEnd(char)

- 参数 `trimValue`：要从开头连续去除的字符。
- 返回：去掉首部 trimValue 后的新字符串。
#### `BasicString::TrimEnd`（方法）

```cpp
BasicString TrimEnd(CharT trimValue) const
```

去掉结尾连续的指定字符，返回新串。

- 参数 `trimValue`：要从尾部连续去除的字符。
- 返回：去掉尾部 trimValue 后的新字符串。
#### `BasicString::Trim`（方法）

```cpp
BasicString Trim(CharT trimValue) const
```

对应 String.Trim(char) / Trim(char[])

- 参数 `trimValue`：要从首尾连续去除的字符。
- 返回：首尾 trimValue 均去除后的新字符串。
#### `BasicString::Insert`（方法）

```cpp
BasicString Insert(SizeType startIndex, const BasicString& value) const
```

对应 String.Insert(int, string)

- 参数 `startIndex`：插入位置下标；大于 Length() 时原样返回。
- 参数 `value`：要插入的字符串，可为空串。
- 返回：在指定位置插入 value 后的新字符串。
#### `BasicString::Insert`（方法）

```cpp
BasicString Insert(SizeType startIndex, const CharT* value) const
```

在指定位置插入子串（C 字符串版）

- 参数 `startIndex`：插入位置。
- 参数 `value`：要插入的文本。
- 返回：插入后的新串。
#### `BasicString::Insert`（方法）

```cpp
BasicString Insert(SizeType startIndex, ViewType value) const
```

在指定位置插入视图内容。

- 参数 `startIndex`：插入位置。
- 参数 `value`：要插入的视图。
- 返回：插入后的新串。
#### `BasicString::Insert`（方法）

```cpp
BasicString Insert(SizeType startIndex, const CharT* valueData, SizeType valueLength) const
```

在指定位置插入子串（指针 + 长度核心）

- 参数 `startIndex`：插入位置。
- 参数 `valueData`：要插入的文本起始位置。
- 参数 `valueLength`：要插入的字符数。
- 返回：插入后的新串。
#### `BasicString::Remove`（方法）

```cpp
BasicString Remove(SizeType startIndex) const
```

对应 String.Remove(int)

- 参数 `startIndex`：删除起点；大于等于 Length() 时原样返回。
- 返回：保留 [0, startIndex) 前缀的新字符串。
#### `BasicString::Remove`（方法）

```cpp
BasicString Remove(SizeType startIndex, SizeType count) const
```

对应 String.Remove(int, int)

- 参数 `startIndex`：删除起点；大于等于 Length() 时原样返回。
- 参数 `count`：要删除的字符数；为 0 时原样返回，超出剩余长度则删到末尾。
- 返回：删去指定区间后的新字符串。
#### `BasicString::Split`（方法）

```cpp
Collections::List<BasicString> Split(CharT separator, StringSplitOptions options) const
```

对应 String.Split(char, StringSplitOptions)

#### `BasicString::Split`（方法）

```cpp
Collections::List<BasicString> Split(const BasicString& separator, StringSplitOptions options) const
```

对应 String.Split(string, StringSplitOptions)

#### `BasicString::Split`（方法）

```cpp
Collections::List<BasicString> Split(const CharT* separator, StringSplitOptions options) const
```

按分隔串拆分（C 字符串版，不构造临时 `BasicString`）

- 参数 `separator`：分隔文本。
- 参数 `options`：拆分选项。
- 返回：拆分结果。
#### `BasicString::Split`（方法）

```cpp
Collections::List<BasicString> Split(const ViewType& separator, StringSplitOptions options) const
```

按视图分隔串拆分。

- 参数 `separator`：分隔视图。
- 参数 `options`：拆分选项。
- 返回：拆分结果。
#### `BasicString::Split`（方法）

```cpp
Collections::List<BasicString> Split(const CharT* separator, SizeType separatorLength, StringSplitOptions options) const
```

按分隔串拆分（指针 + 长度核心）

- 参数 `separator`：分隔文本起始位置。
- 参数 `separatorLength`：分隔文本长度。
- 参数 `options`：拆分选项。
- 返回：拆分结果。
#### `BasicString::SplitView`（方法）

```cpp
Collections::List<ViewType> SplitView( CharT separator, StringSplitOptions options = StringSplitOptions::None) const
```

按分隔符切分，但**不复制**每个片段，只返回指向本串的视图。

- 参数 `separator`：单个分隔字符。
- 参数 `options`：拆分选项；`TrimEntries` 会收缩视图的边界而非复制。
- 返回：片段视图列表；生命周期等同于本串。
- 说明：`Split` 对每个片段都要分配一次缓冲区：切 8 段就是 9 次分配。 只读消费（解析、匹配、求和）时用 `SplitView` 可以把它降到 1 次 （仅视图列表本身）。视图不拥有内存，原串被释放后再使用即为悬垂。
#### `BasicString::SplitView`（方法）

```cpp
Collections::List<ViewType> SplitView( const BasicString& separator, StringSplitOptions options = StringSplitOptions::None) const
```

按分隔串切分并返回视图（不复制片段）。

- 参数 `separator`：分隔文本。
- 参数 `options`：拆分选项。
- 返回：片段视图列表；生命周期等同于本串。
#### `BasicString::SplitView`（方法）

```cpp
Collections::List<ViewType> SplitView( const CharT* separator, StringSplitOptions options = StringSplitOptions::None) const
```

按分隔串切分并返回视图（C 字符串版）。

- 参数 `separator`：分隔文本。
- 参数 `options`：拆分选项。
- 返回：片段视图列表；生命周期等同于本串。
#### `BasicString::SplitView`（方法）

```cpp
Collections::List<ViewType> SplitView( const CharT* separator, SizeType separatorLength, StringSplitOptions options = StringSplitOptions::None) const
```

按分隔串切分并返回视图（指针 + 长度核心）。

- 参数 `separator`：分隔文本起始位置。
- 参数 `separatorLength`：分隔文本长度。
- 参数 `options`：拆分选项。
- 返回：片段视图列表；生命周期等同于本串。
#### `BasicString::SplitView`（方法）

```cpp
Collections::List<ViewType> SplitView( CharT separator, SizeType count, StringSplitOptions options = StringSplitOptions::None) const
```

按单个字符切分，最多 段（最后一段吃掉剩余部分）。

- 参数 `separator`：分隔字符。
- 参数 `count`：最大段数；0 返回空列表，1 返回整串。
- 参数 `options`：拆分选项。
- 返回：片段视图列表；生命周期等同于本串。
#### `BasicString::SplitAnyView`（方法）

```cpp
Collections::List<ViewType> SplitAnyView( ViewType separators, StringSplitOptions options = StringSplitOptions::None) const
```

按"任意一个分隔字符"切分并返回视图（对应 `String.Split(char[])`）。

- 参数 `separators`：分隔字符集合。
- 参数 `options`：拆分选项。
- 返回：片段视图列表；生命周期等同于本串。
#### `BasicString::SplitAny`（方法）

```cpp
Collections::List<BasicString> SplitAny( ViewType separators, StringSplitOptions options = StringSplitOptions::None) const
```

按"任意一个分隔字符"切分并复制片段（对应 `String.Split(char[])`）。

- 参数 `separators`：分隔字符集合。
- 参数 `options`：拆分选项。
- 返回：拆分结果。
#### `BasicString::Split`（方法）

```cpp
Collections::List<BasicString> Split( CharT separator, SizeType count, StringSplitOptions options = StringSplitOptions::None) const
```

按单个字符切分，最多 段，片段各自拥有内存。

- 参数 `separator`：分隔字符。
- 参数 `count`：最大段数；0 返回空列表，1 返回整串。
- 参数 `options`：拆分选项。
- 返回：拆分结果。
#### `BasicString::GetHashCode`（方法）

```cpp
SizeType GetHashCode() const noexcept
```

对应 String.GetHashCode()（FNV-1a，32 位）

- 返回：基于各字符无符号值的 32 位 FNV-1a 哈希；相同内容得到相同值。
- 说明：不同于 .NET：.NET 的哈希随进程随机化，本实现是确定性的。
#### `BasicString::Format`（方法）

```cpp
static BasicString Format(ViewType format, const Args&... args)
```

复合格式化（对应 `String.Format`）。

- 参数 `format`：格式串，含 `{index[,alignment][:spec]}` 占位符。
- 参数 `args`：按序号引用的参数，支持整型 / 浮点 / bool / 字符 / 字符串。
- 返回：格式化结果。
- 说明：实现在 `ASL/Text/StringFormat.h`：那里可以包含异常头 （Runtime/Exceptions.h 反过来依赖 String.h，不能在这里包含）， 因此占位符非法时能抛 `Runtime::FormatException`。
#### `BasicString::CopyTo`（方法）

```cpp
void CopyTo(SizeType sourceIndex, CharT* destination, SizeType destinationIndex, SizeType count) const
```

对应 String.CopyTo(int, char[], int, int)

- 参数 `sourceIndex`：源字符串起始下标。
- 参数 `destination`：目标字符数组指针，不得为 nullptr。
- 参数 `destinationIndex`：目标数组中的起始写入下标。
- 参数 `count`：要复制的字符数。
- 说明：无返回值；本重载不校验范围，调用方须保证源与目标区间有效。
#### `BasicString::CompareTo`（方法）

```cpp
int CompareTo(const BasicString& other) const noexcept
```

按序数规则与另一字符串比较。

- 参数 `other`：要比较的字符串。
- 返回：本串较小时返回负数，相等返回 0，较大返回正数。
#### `BasicString::CompareTo`（方法）

```cpp
int CompareTo(ViewType other) const noexcept
```

序数比较（视图版，零拷贝）。

- 参数 `other`：另一视图。
- 返回：负数 / 0 / 正数。
#### `BasicString::CompareTo`（方法）

```cpp
int CompareTo(const CharT* other) const noexcept
```

序数比较（C 字符串版）。

- 参数 `other`：另一文本。
- 返回：负数 / 0 / 正数。
#### `BasicString::Equals`（方法）

```cpp
bool Equals(const BasicString& other) const noexcept
```

按序数规则判断与另一字符串是否相等。

- 参数 `other`：要比较的字符串。
- 返回：长度相同且逐字符相等时返回 true。
#### `BasicString::Equals`（方法）

```cpp
bool Equals(ViewType other) const noexcept
```

序数相等比较（视图版，零拷贝）。

- 参数 `other`：另一视图。
- 返回：相等时为 true。
#### `BasicString::Equals`（方法）

```cpp
bool Equals(const CharT* other) const noexcept
```

序数相等比较（C 字符串版）。

- 参数 `other`：另一文本。
- 返回：相等时为 true。
#### `BasicString::operator`（方法）

```cpp
bool operator==(const BasicString& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
bool operator!=(const BasicString& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
bool operator<(const BasicString& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
bool operator>(const BasicString& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
bool operator<=(const BasicString& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
bool operator>=(const BasicString& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
bool operator==(const CharT* other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
bool operator!=(const CharT* other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
friend BasicString operator+(const BasicString& lhs, const BasicString& rhs)
```

函数 `operator`：按参数完成对应操作。

- 参数 `lhs`：输入参数 `lhs`。
- 参数 `rhs`：输入参数 `rhs`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
friend BasicString operator+(const BasicString& lhs, const CharT* rhs)
```

函数 `operator`：按参数完成对应操作。

- 参数 `lhs`：输入参数 `lhs`。
- 参数 `rhs`：输入参数 `rhs`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
friend BasicString operator+(const CharT* lhs, const BasicString& rhs)
```

函数 `operator`：按参数完成对应操作。

- 参数 `lhs`：输入参数 `lhs`。
- 参数 `rhs`：输入参数 `rhs`。
- 返回：操作结果。
#### `BasicString::operator`（方法）

```cpp
friend std::basic_ostream<CharT>& operator<<(std::basic_ostream<CharT>& stream, const BasicString& value)
```

函数 `operator`：按参数完成对应操作。

- 参数 `stream`：输入参数 `stream`。
- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
#### `ToString`（方法）

```cpp
inline BasicString<CharT, Traits> BasicStringView<CharT, Traits>::ToString() const
```

视图 → 拥有内存的字符串（唯一定义点：此时 `BasicString` 已完整）。

- 返回：新的字符串。
#### `U8String`（别名）

```cpp
using U8String = BasicString<char>
```

别名 `U8String`：等价于声明中的目标类型。

#### `String`（别名）

```cpp
using String = U8String
```

别名 `String`：等价于声明中的目标类型。

#### `Char16String`（别名）

```cpp
using Char16String = BasicString<char16_t>
```

宽度确定的类型：跨平台代码用这两个，不受 wchar_t 宽度影响

#### `Char32String`（别名）

```cpp
using Char32String = BasicString<char32_t>
```

别名 `Char32String`：等价于声明中的目标类型。

#### `U16String`（别名）

```cpp
using U16String = BasicString<wchar_t>
```

别名 `U16String`：等价于声明中的目标类型。

#### `WString`（别名）

```cpp
using WString = U16String
```

别名 `WString`：等价于声明中的目标类型。

#### `U16String`（别名）

```cpp
using U16String = Char16String
```

别名 `U16String`：等价于声明中的目标类型。

#### `WString`（别名）

```cpp
using WString = BasicString<wchar_t>
```

别名 `WString`：等价于声明中的目标类型。

#### `U32String`（别名）

```cpp
using U32String = Char32String
```

别名 `U32String`：等价于声明中的目标类型。

#### `U8StringView`（别名）

```cpp
using U8StringView = BasicStringView<char>
```

只读视图别名：与字符串别名一一对应

#### `StringView`（别名）

```cpp
using StringView = U8StringView
```

别名 `StringView`：等价于声明中的目标类型。

#### `Char16StringView`（别名）

```cpp
using Char16StringView = BasicStringView<char16_t>
```

别名 `Char16StringView`：等价于声明中的目标类型。

#### `Char32StringView`（别名）

```cpp
using Char32StringView = BasicStringView<char32_t>
```

别名 `Char32StringView`：等价于声明中的目标类型。

#### `U16StringView`（别名）

```cpp
using U16StringView = BasicStringView<wchar_t>
```

别名 `U16StringView`：等价于声明中的目标类型。

#### `WStringView`（别名）

```cpp
using WStringView = U16StringView
```

别名 `WStringView`：等价于声明中的目标类型。

#### `U16StringView`（别名）

```cpp
using U16StringView = BasicStringView<char16_t>
```

别名 `U16StringView`：等价于声明中的目标类型。

#### `WStringView`（别名）

```cpp
using WStringView = BasicStringView<wchar_t>
```

别名 `WStringView`：等价于声明中的目标类型。

#### `U32StringView`（别名）

```cpp
using U32StringView = Char32StringView
```

别名 `U32StringView`：等价于声明中的目标类型。

#### `BasicStringBuilder`（类型）

```cpp
class BasicStringBuilder {
```

类型 `BasicStringBuilder`：职责与用法见下列公开成员。

#### `BasicStringBuilder::CharacterType`（别名）

```cpp
using CharacterType = CharT
```

别名 `CharacterType`：等价于声明中的目标类型。

#### `BasicStringBuilder::StringType`（别名）

```cpp
using StringType = BasicString<CharT, Traits>
```

别名 `StringType`：等价于声明中的目标类型。

#### `BasicStringBuilder::ViewType`（别名）

```cpp
using ViewType = BasicStringView<CharT, Traits>
```

别名 `ViewType`：等价于声明中的目标类型。

#### `BasicStringBuilder::BasicStringBuilder`（方法）

```cpp
BasicStringBuilder()
```

构造空构建器。

- 说明：无返回值；内部字符串为空，首次追加按默认容量分配。
#### `BasicStringBuilder::BasicStringBuilder`（方法）

```cpp
explicit BasicStringBuilder(SizeType initialCapacity)
```

构造并预留容量。

- 参数 `initialCapacity`：要预留的字符容量；内容仍为空。
- 说明：无返回值；避免循环追加时反复重分配。
#### `BasicStringBuilder::BasicStringBuilder`（方法）

```cpp
explicit BasicStringBuilder(const StringType& initial) : storage(initial)
```

以已有字符串作为初始内容。

- 参数 `initial`：初始内容，按值复制。
- 说明：无返回值；构建器后续操作不影响源字符串。
#### `BasicStringBuilder::BasicStringBuilder`（方法）

```cpp
explicit BasicStringBuilder(ViewType initial)
```

以只读视图作为初始内容。

- 参数 `initial`：初始内容视图，按内容复制。
- 说明：无返回值；视图为空时构造出空构建器。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(const CharT* text, SizeType length)
```

追加一段文本。

- 参数 `text`：源起始位置。
- 参数 `length`：字符数。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(const CharT (&literal)[N])
```

追加字符串字面量（编译期长度，免 strlen）。

- 参数 `literal`：字符数组；长度按遇到第一个空字符为止计算。
- 类型参数 `N`：字符数组长度（含结尾空字符）。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(const CharT* text)
```

追加 C 字符串。

- 参数 `text`：源文本。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(CharT value)
```

追加单个字符。

- 参数 `value`：字符。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(CharT value, SizeType repeatCount)
```

重复追加同一个字符（对应 `StringBuilder.Append(char, int)`）。

- 参数 `value`：要重复的字符。
- 参数 `repeatCount`：重复次数。
- 返回：自身引用。
- 说明：扩容只做一次，填充用 memcpy 的宽幅写法，不做 repeatCount 次容量检查。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(ViewType value, SizeType startIndex, SizeType count)
```

追加视图的一段（对应 `StringBuilder.Append(string, int, int)`）。

- 参数 `value`：源视图。
- 参数 `startIndex`：起始下标。
- 参数 `count`：字符数。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(const StringType& value)
```

追加另一个字符串。

- 参数 `value`：源字符串。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(ViewType value)
```

追加只读视图（零拷贝输入）。

- 参数 `value`：源视图。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(const std::basic_string<CharT>& value)
```

从 std::basic_string 追加（互操作）。

- 参数 `value`：源字符串。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(Int32 value)
```

追加十进制整数。

- 参数 `value`：数值。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(UInt32 value)
```

追加无符号十进制整数。

- 参数 `value`：数值。
- 返回：自身引用。
#### `BasicStringBuilder::FormatDecimal`（方法）

```cpp
static SizeType FormatDecimal(CharT (&buffer)[24], UInt64 value) noexcept
```

把无符号十进制整数写进 24 字符缓冲尾部。

- 参数 `buffer`：24 字符目标缓冲。
- 参数 `value`：非负数值。
- 返回：数字起始下标（高位方向）。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(Int64 value)
```

追加十进制整数（带符号；符号与数字一次追加）。

- 参数 `value`：数值。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(UInt64 value)
```

追加无符号十进制整数（两位查表，一次 memcpy 写入）。

- 参数 `value`：数值。
- 返回：自身引用。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(double value)
```

追加浮点数（17 位有效数字一般格式，对 double 往返安全）。

- 参数 `value`：数值。
- 返回：自身引用。
- 说明：用 std::to_chars 取代 snprintf：实测 append double 快约 3 倍。
#### `BasicStringBuilder::Append`（方法）

```cpp
BasicStringBuilder& Append(float value)
```

追加单精度浮点数。

- 参数 `value`：数值。
- 返回：自身引用。
#### `BasicStringBuilder::AppendLine`（方法）

```cpp
BasicStringBuilder& AppendLine()
```

追加换行。

- 返回：自身引用。
#### `BasicStringBuilder::AppendLine`（方法）

```cpp
BasicStringBuilder& AppendLine(const CharT* text)
```

追加文本并换行。

- 参数 `text`：源文本。
- 返回：自身引用。
#### `BasicStringBuilder::AppendFormat`（方法）

```cpp
BasicStringBuilder& AppendFormat(ViewType format, const Args&... args)
```

追加复合格式串（对应 `StringBuilder.AppendFormat`）。

- 参数 `format`：格式串。
- 参数 `args`：按序号引用的参数。
- 返回：自身引用。
- 说明：实现在 `ASL/Text/StringFormat.h`，与 `String::Format` 共用同一个引擎。
#### `BasicStringBuilder::Insert`（方法）

```cpp
void Insert(SizeType index, const CharT* text, SizeType length)
```

在指定位置插入一段文本。

- 参数 `index`：插入位置（越界则追加到末尾）。
- 参数 `text`：源起始位置。
- 参数 `length`：要插入的字符数；为 0 时不动作。
- 说明：无返回值；源指向自身缓冲时先拷贝到临时缓冲，避免扩容后悬垂；index 越界时按末尾处理。
#### `BasicStringBuilder::Insert`（方法）

```cpp
void Insert(SizeType index, ViewType text)
```

在指定位置插入视图内容。

- 参数 `index`：插入位置；越界时按末尾处理。
- 参数 `text`：源视图，可为空。
- 说明：无返回值；委托指针 + 长度版本执行。
#### `BasicStringBuilder::Insert`（方法）

```cpp
void Insert(SizeType index, CharT value)
```

在指定位置插入单个字符（对应 `StringBuilder.Insert(int, char)`）。

- 参数 `index`：插入位置（越界则追加到末尾）。
- 参数 `value`：要插入的字符。
#### `BasicStringBuilder::Remove`（方法）

```cpp
void Remove(SizeType index, SizeType count)
```

删除一段字符。

- 参数 `index`：删除起点；越界时不动作。
- 参数 `count`：要删除的字符数；超出剩余长度时删到末尾。
- 说明：无返回值；原地左移后续字符。
#### `BasicStringBuilder::Replace`（方法）

```cpp
void Replace(CharT from, CharT to) noexcept
```

原地替换所有指定字符（现在的可变缓冲让这件事不需要重新构造）。

- 参数 `from`：被替换的字符。
- 参数 `to`：替换成的字符；与 from 相等时不动作。
- 说明：noexcept，无返回值；直接修改内部缓冲，不分配内存。
#### `BasicStringBuilder::Clear`（方法）

```cpp
void Clear() noexcept
```

清空内容但保留容量。

- 说明：noexcept，无返回值；委托内部字符串 Clear，容量不变。
#### `BasicStringBuilder::Length`（方法）

```cpp
SizeType Length() const noexcept
```

当前长度。

- 返回：字符数。
#### `BasicStringBuilder::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

当前容量。

- 返回：字符容量。
#### `BasicStringBuilder::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空时为 true。
#### `BasicStringBuilder::Reserve`（方法）

```cpp
void Reserve(SizeType capacity)
```

预留容量。

- 参数 `capacity`：期望的字符容量；不大于当前容量时不动作。
- 说明：无返回值；不改变已有内容。
#### `BasicStringBuilder::EnsureCapacity`（方法）

```cpp
SizeType EnsureCapacity(SizeType capacity)
```

确保容量至少为 capacity（对应 `StringBuilder.EnsureCapacity`）。

- 参数 `capacity`：需要的容量。
- 返回：本调用之前的容量。
#### `BasicStringBuilder::CopyTo`（方法）

```cpp
void CopyTo(SizeType sourceIndex, CharT* destination, SizeType destinationIndex, SizeType count) const
```

把一段内容拷到调用方缓冲（对应 `StringBuilder.CopyTo`）。

- 参数 `sourceIndex`：源起始下标。
- 参数 `destination`：目标缓冲。
- 参数 `destinationIndex`：目标起始下标。
- 参数 `count`：字符数。
#### `BasicStringBuilder::ToString`（方法）

```cpp
StringType ToString(SizeType startIndex, SizeType length) const
```

导出一段（对应 `StringBuilder.ToString(int, int)`）。

- 参数 `startIndex`：起始下标。
- 参数 `length`：字符数。
- 返回：新的字符串。
#### `BasicStringBuilder::operator`（方法）

```cpp
CharT operator[](SizeType index) const noexcept
```

按下标取字符。

- 参数 `index`：下标。
- 返回：字符值。
#### `BasicStringBuilder::Data`（方法）

```cpp
const CharT* Data() const noexcept
```

底层指针（不保证以 '\0' 结尾之后可写）。

- 返回：只读指针。
#### `BasicStringBuilder::View`（方法）

```cpp
ViewType View() const noexcept
```

只读视图（零拷贝）。

- 返回：指向构建器内部缓冲的视图。
- 说明：供「拼完就想读一下」的场景：`builder.View().StartsWith("x")`。 视图在构建器下一次扩容后失效。
#### `BasicStringBuilder::ToString`（方法）

```cpp
StringType ToString() const
```

复制成字符串（构建器内容保留，可继续追加）。

- 返回：新的字符串。
#### `BasicStringBuilder::ToStringMove`（方法）

```cpp
StringType ToStringMove() noexcept
```

移出字符串（零拷贝）。

- 返回：构建器当前内容，构建器随后变为空。
- 说明：与 `ToString` 相差一次整串拷贝：内容不再复用时优先用它。
#### `BasicStringBuilder::ToStdString`（方法）

```cpp
std::basic_string<CharT> ToStdString() const
```

转为 std::basic_string（互操作）。

- 返回：构建器当前内容的 std::basic_string 副本；构建器保持不变。
#### `U8StringBuilder`（别名）

```cpp
using U8StringBuilder = BasicStringBuilder<char>
```

别名 `U8StringBuilder`：等价于声明中的目标类型。

#### `StringBuilder`（别名）

```cpp
using StringBuilder = U8StringBuilder
```

别名 `StringBuilder`：等价于声明中的目标类型。

#### `Char16StringBuilder`（别名）

```cpp
using Char16StringBuilder = BasicStringBuilder<char16_t>
```

宽度确定的构建器

#### `Char32StringBuilder`（别名）

```cpp
using Char32StringBuilder = BasicStringBuilder<char32_t>
```

别名 `Char32StringBuilder`：等价于声明中的目标类型。

#### `U16StringBuilder`（别名）

```cpp
using U16StringBuilder = BasicStringBuilder<wchar_t>
```

别名 `U16StringBuilder`：等价于声明中的目标类型。

#### `WStringBuilder`（别名）

```cpp
using WStringBuilder = U16StringBuilder
```

别名 `WStringBuilder`：等价于声明中的目标类型。

#### `U16StringBuilder`（别名）

```cpp
using U16StringBuilder = Char16StringBuilder
```

别名 `U16StringBuilder`：等价于声明中的目标类型。

#### `WStringBuilder`（别名）

```cpp
using WStringBuilder = BasicStringBuilder<wchar_t>
```

别名 `WStringBuilder`：等价于声明中的目标类型。

#### `U32StringBuilder`（别名）

```cpp
using U32StringBuilder = Char32StringBuilder
```

别名 `U32StringBuilder`：等价于声明中的目标类型。

#### `EqualTo`（类型）

```cpp
struct EqualTo<BasicString<CharT, Traits>> {
```

字符串相等比较器：同时接受拥有串与视图，避免查表时构造临时串。

#### `EqualTo::operator`（方法）

```cpp
bool operator()(const BasicString<CharT, Traits>& left, const BasicString<CharT, Traits>& right) const noexcept
```

两个拥有串比较。

#### `EqualTo::operator`（方法）

```cpp
bool operator()(BasicStringView<CharT, Traits> left, const BasicString<CharT, Traits>& right) const noexcept
```

视图与拥有串比较（异构查找，零分配）。

#### `EqualTo::operator`（方法）

```cpp
bool operator()(const BasicString<CharT, Traits>& left, BasicStringView<CharT, Traits> right) const noexcept
```

拥有串与视图比较（异构查找，零分配）。

#### `EqualTo::operator`（方法）

```cpp
bool operator()(const CharT* left, const BasicString<CharT, Traits>& right) const noexcept
```

字面量与拥有串比较（C 字符串键，零分配）。

#### `EqualTo::operator`（方法）

```cpp
bool operator()(const BasicString<CharT, Traits>& left, const CharT* right) const noexcept
```

拥有串与字面量比较。

#### `Hash`（类型）

```cpp
struct Hash<BasicString<CharT, Traits>> {
```

类型 `Hash`：职责与用法见下列公开成员。

#### `Hash::operator`（方法）

```cpp
SizeType operator()(const BasicString<CharT, Traits>& value) const noexcept
```

计算字符串的哈希值，使 BasicString 可直接作为 Dictionary / HashSet 的键。

- 返回：基于字符字节内容的哈希值；内容相同的字符串哈希相同。
#### `Hash::operator`（方法）

```cpp
SizeType operator()(BasicStringView<CharT, Traits> value) const noexcept
```

哈希同字符类型视图，与拥有字符串保持相同的内容哈希。

- 参数 `value`：待哈希的非拥有字符串视图。
- 返回：与内容相同的 BasicString 一致的哈希值。