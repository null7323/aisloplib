# ASL API 参考 · Dynamic

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 30 |
| 方法 / 函数 | 154 |
| 字段 | 11 |
| 枚举值 | 13 |
| 符号总数 | 208 |
| 已文档化 | 208 |

## 头文件

- `ASL/Dynamic/Dynamic.h`
- `ASL/Dynamic/DynamicCoercion.h`
- `ASL/Dynamic/DynamicDiff.h`
- `ASL/Dynamic/DynamicDispatch.h`
- `ASL/Dynamic/DynamicQuery.h`
- `ASL/Dynamic/DynamicTemplate.h`
- `ASL/Dynamic/ExpandoObject.h`
- `ASL/Dynamic/Variant.h`
- `ASL/Dynamic/VariantFormat.h`
- `ASL/Dynamic/VariantJson.h`
- `ASL/Dynamic/VariantPerfKernels.h`

## ASL/Dynamic/Dynamic.h

#### `DynamicPath`（类型）

```cpp
class DynamicPath final {
```

动态值路径预编译器与求值器。

#### `DynamicPath::Segment`（类型）

```cpp
struct Segment {
```

路径中的单个段：对象键名或数组下标。

#### `DynamicPath::Segment::Name`（字段）

```cpp
String Name
```

对象键名（IsIndex 为 false 时有效）。

#### `DynamicPath::Segment::Index`（字段）

```cpp
SizeType Index
```

数组下标（IsIndex 为 true 时有效）。

#### `DynamicPath::Segment::IsIndex`（字段）

```cpp
bool IsIndex = false
```

true 表示数组下标段，false 表示对象键段。

#### `DynamicPath::CompiledPath`（类型）

```cpp
struct CompiledPath {
```

编译后的路径段序列。

#### `DynamicPath::CompiledPath::Segments`（字段）

```cpp
Collections::List<Segment> Segments
```

按访问顺序排列的段列表。

#### `DynamicPath::CompiledPath::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空路径（直接代表根值）。

- 返回：无段时返回 true。
#### `DynamicPath::DynamicPath`（方法）

```cpp
DynamicPath()
```

静态类，禁止实例化。

#### `DynamicPath::Compile`（方法）

```cpp
static bool Compile(StringView path, CompiledPath& output, String* error = nullptr)
```

把路径文本编译为段序列。

- 参数 `path`：路径文本，支持 "a.b[0].c" 语法；空串表示根值。
- 参数 `output`：成功时写入编译结果；失败保持不变。
- 参数 `error`：可选：失败时写入原因说明。
- 返回：路径合法返回 true；空段、非法括号或未闭合括号返回 false。
#### `DynamicPath::TryGet`（方法）

```cpp
static bool TryGet(const DynamicValue& root, const CompiledPath& path, const DynamicValue*& output) noexcept
```

按预编译路径在动态值中查找子值。

- 参数 `root`：根动态值。
- 参数 `path`：已编译路径。
- 参数 `output`：命中时写入值指针；未命中保持不变。
- 返回：路径存在返回 true。
#### `NumericCoerce`（类型）

```cpp
class NumericCoerce final {
```

动态数值饱和转换与溢出检测工具。

#### `NumericCoerce::NumericCoerce`（方法）

```cpp
NumericCoerce()
```

静态类，禁止实例化。

#### `NumericCoerce::ToInt64Saturated`（方法）

```cpp
static Int64 ToInt64Saturated(UInt64 value) noexcept
```

把无符号 64 位值饱和转换为有符号 64 位。

- 参数 `value`：输入值。
- 返回：不超过 Int64 最大值时保持原值，否则返回 Int64 最大值。
#### `NumericCoerce::ToUInt64Saturated`（方法）

```cpp
static UInt64 ToUInt64Saturated(Int64 value) noexcept
```

把有符号 64 位值饱和转换为无符号 64 位。

- 参数 `value`：输入值。
- 返回：负数返回 0，其余保持原值。
#### `NumericCoerce::ClampInt64`（方法）

```cpp
static Int64 ClampInt64(Int64 value, Int64 low, Int64 high) noexcept
```

把整数钳制到闭区间 [low, high]（上下界颠倒时先交换）。

- 参数 `value`：输入值。
- 参数 `low`：下界。
- 参数 `high`：上界。
- 返回：钳制后的值。
#### `NumericCoerce::DoubleToInt64`（方法）

```cpp
static bool DoubleToInt64(double value, Int64& output) noexcept
```

把 double 安全转换为 Int64（向零截断）。

- 参数 `value`：输入浮点数。
- 参数 `output`：成功时写入整数结果。
- 返回：NaN、无穷或超出 Int64 范围返回 false，输出不变。
#### `NumericCoerce::TryAddInt64`（方法）

```cpp
static bool TryAddInt64(Int64 left, Int64 right, Int64& output) noexcept
```

检测两个 Int64 相加是否溢出。

- 参数 `left`：第一个加数。
- 参数 `right`：第二个加数。
- 参数 `output`：成功时写入和。
- 返回：不溢出返回 true；溢出返回 false 且输出不变。
#### `VariantCompare`（类型）

```cpp
class VariantCompare final {
```

动态标量三路比较工具。

#### `VariantCompare::VariantCompare`（方法）

```cpp
VariantCompare()
```

静态类，禁止实例化。

#### `VariantCompare::CompareInt64`（方法）

```cpp
static Int32 CompareInt64(Int64 left, Int64 right) noexcept
```

比较两个有符号 64 位整数。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：-1、0 或 1。
#### `VariantCompare::CompareUInt64`（方法）

```cpp
static Int32 CompareUInt64(UInt64 left, UInt64 right) noexcept
```

比较两个无符号 64 位整数。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：-1、0 或 1。
#### `VariantCompare::CompareInt64UInt64`（方法）

```cpp
static Int32 CompareInt64UInt64(Int64 left, UInt64 right) noexcept
```

安全比较有符号与无符号 64 位整数（负数恒小于非负数）。

- 参数 `left`：有符号左值。
- 参数 `right`：无符号右值。
- 返回：-1、0 或 1。
#### `VariantCompare::CompareDouble`（方法）

```cpp
static Int32 CompareDouble(double left, double right) noexcept
```

比较两个 double（NaN 与任何数视为相等）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：-1、0 或 1。
#### `VariantCompare::CompareString`（方法）

```cpp
static Int32 CompareString(StringView left, StringView right) noexcept
```

按无符号字节字典序比较两个视图。

- 参数 `left`：左视图。
- 参数 `right`：右视图。
- 返回：-1、0 或 1。
#### `VariantCompare::CompareBool`（方法）

```cpp
static Int32 CompareBool(bool left, bool right) noexcept
```

比较两个布尔值（false 小于 true）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：-1、0 或 1。
#### `VariantHash`（类型）

```cpp
class VariantHash final {
```

动态标量值的稳定哈希计算与混合工具。

#### `VariantHash::VariantHash`（方法）

```cpp
VariantHash()
```

静态类，禁止实例化。

#### `VariantHash::Combine`（方法）

```cpp
static UInt32 Combine(UInt32 seed, UInt32 part) noexcept
```

混合两段 32 位值（32 位 finalizer 风格）。

- 参数 `seed`：累积种子。
- 参数 `part`：新加入的 32 位片段。
- 返回：混合后的种子。
#### `VariantHash::HashBool`（方法）

```cpp
static UInt32 HashBool(bool value) noexcept
```

计算布尔值哈希。

- 参数 `value`：布尔值。
- 返回：32 位哈希。
#### `VariantHash::HashInt64`（方法）

```cpp
static UInt32 HashInt64(Int64 value) noexcept
```

计算有符号 64 位整数哈希。

- 参数 `value`：输入值。
- 返回：32 位哈希。
#### `VariantHash::HashUInt64`（方法）

```cpp
static UInt32 HashUInt64(UInt64 value) noexcept
```

计算无符号 64 位整数哈希。

- 参数 `value`：输入值。
- 返回：32 位哈希。
#### `VariantHash::HashDouble`（方法）

```cpp
static UInt32 HashDouble(double value) noexcept
```

按 IEEE 754 位模式计算 double 哈希。

- 参数 `value`：输入浮点数。
- 返回：32 位哈希。
#### `VariantHash::HashString`（方法）

```cpp
static UInt32 HashString(StringView text) noexcept
```

按字节计算字符串视图哈希。

- 参数 `text`：输入文本。
- 返回：32 位哈希。
#### `VariantHash::HashTagged`（方法）

```cpp
static UInt32 HashTagged(UInt8 tag, UInt64 bits) noexcept
```

把类型标签与 64 位有效负载混合为带类型哈希。

- 参数 `tag`：类型标签。
- 参数 `bits`：类型位模式或负载。
- 返回：32 位哈希。
#### `VariantKey`（类型）

```cpp
class VariantKey final {
```

字符串键到 UInt64 值槽的查找与更新工具。

#### `VariantKey::VariantKey`（方法）

```cpp
VariantKey()
```

静态类，禁止实例化。

#### `VariantKey::Hash`（方法）

```cpp
static UInt32 Hash(StringView key) noexcept
```

计算属性键的 32 位 FNV-1a 哈希。

- 参数 `key`：属性键。
- 返回：哈希值。
#### `VariantKey::Find`（方法）

```cpp
static SizeType Find(const StringView* keys, const UInt32* hashes, SizeType count, StringView key) noexcept
```

按键查找值槽下标。

- 参数 `keys`：键数组。
- 参数 `hashes`：哈希数组。
- 参数 `count`：表项数。
- 参数 `key`：目标键。
- 返回：找到返回下标；未找到返回 count。
#### `VariantKey::TryGet`（方法）

```cpp
static bool TryGet(const StringView* keys, const UInt32* hashes, const UInt64* values, SizeType count, StringView key, UInt64& value) noexcept
```

按键读取值。

- 参数 `keys`：键数组。
- 参数 `hashes`：哈希数组。
- 参数 `values`：值数组。
- 参数 `count`：表项数。
- 参数 `key`：目标键。
- 参数 `value`：成功时写入值。
- 返回：找到返回 true；否则返回 false。
#### `VariantKey::Upsert`（方法）

```cpp
static SizeType Upsert(StringView* keys, UInt32* hashes, UInt64* values, SizeType& count, SizeType capacity, StringView key, UInt64 value)
```

设置键对应的值；键不存在时尝试追加新项。

- 参数 `keys`：键数组。
- 参数 `hashes`：哈希数组。
- 参数 `values`：值数组。
- 参数 `count`：当前项数，追加成功时加 1。
- 参数 `capacity`：数组容量。
- 参数 `key`：属性键。
- 参数 `value`：待写入值。
- 返回：写入下标；表满或参数非法时返回当前 count 且不修改。
#### `VariantKey::RemoveAt`（方法）

```cpp
static bool RemoveAt(StringView* keys, UInt32* hashes, UInt64* values, SizeType& count, SizeType index) noexcept
```

按下标删除键并前移后续元素。

- 参数 `keys`：键数组。
- 参数 `hashes`：哈希数组。
- 参数 `values`：值数组。
- 参数 `count`：当前项数，成功时减 1。
- 参数 `index`：待删除下标。
- 返回：下标合法返回 true。
#### `VariantMerge`（类型）

```cpp
class VariantMerge final {
```

两张升序键值表的交、并、差归并工具。

#### `VariantMerge::VariantMerge`（方法）

```cpp
VariantMerge()
```

静态类，禁止实例化。

#### `VariantMerge::CompareKeys`（方法）

```cpp
static Int32 CompareKeys(StringView left, StringView right) noexcept
```

比较两个键的字典序。

- 参数 `left`：左键。
- 参数 `right`：右键。
- 返回：left 小于 right 返回 -1，大于返回 1，相等返回 0。
#### `VariantMerge::Intersect`（方法）

```cpp
static SizeType Intersect( const StringView* keysA, const UInt64* valuesA, SizeType countA, const StringView* keysB, const UInt64* valuesB, SizeType countB, StringView* outKeys, UInt64* outA, UInt64* outB, SizeType capacity) noexcept
```

求两张升序表键的交集并输出两侧对应值。

- 参数 `keysA`：左键数组。
- 参数 `valuesA`：左值数组。
- 参数 `countA`：左表长度。
- 参数 `keysB`：右键数组。
- 参数 `valuesB`：右值数组。
- 参数 `countB`：右表长度。
- 参数 `outKeys`：输出键数组。
- 参数 `outA`：输出左值数组。
- 参数 `outB`：输出右值数组。
- 参数 `capacity`：输出容量。
- 返回：实际写出的公共项数。
#### `VariantMerge::Union`（方法）

```cpp
static SizeType Union( const StringView* keysA, const UInt64* valuesA, SizeType countA, const StringView* keysB, const UInt64* valuesB, SizeType countB, StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
```

求两张升序表键的并集（同键取左值）。

- 参数 `keysA`：左键数组。
- 参数 `valuesA`：左值数组。
- 参数 `countA`：左表长度。
- 参数 `keysB`：右键数组。
- 参数 `valuesB`：右值数组。
- 参数 `countB`：右表长度。
- 参数 `outKeys`：输出键数组。
- 参数 `outValues`：输出值数组。
- 参数 `capacity`：输出容量。
- 返回：实际写出的项数。
#### `VariantMerge::Difference`（方法）

```cpp
static SizeType Difference( const StringView* keysA, const UInt64* valuesA, SizeType countA, const StringView* keysB, SizeType countB, StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
```

求左表相对于右表的差集（仅保留左表独有键）。

- 参数 `keysA`：左键数组。
- 参数 `valuesA`：左值数组。
- 参数 `countA`：左表长度。
- 参数 `keysB`：右键数组。
- 参数 `countB`：右表长度。
- 参数 `outKeys`：输出键数组。
- 参数 `outValues`：输出左值数组。
- 参数 `capacity`：输出容量。
- 返回：实际写出的项数。
## ASL/Dynamic/DynamicCoercion.h

#### `DynamicCoercion`（类型）

```cpp
class DynamicCoercion final {
```

动态值路径访问与标量强转工具。

#### `DynamicCoercion::FindPath`（方法）

```cpp
static bool FindPath(const DynamicValue& root, StringView path, const DynamicValue*& output)
```

按键/下标路径查找值指针。

- 参数 `root`：根值。
- 参数 `path`：路径（点分隔键与 [下标]）；空路径返回根。
- 参数 `output`：输出：命中值指针；失败时不变。
- 返回：路径存在返回 true。
#### `DynamicCoercion::GetPathOr`（方法）

```cpp
static DynamicValue GetPathOr(const DynamicValue& root, StringView path, const DynamicValue& fallback)
```

按路径读取值，缺失时返回回退值副本。

- 参数 `root`：根值。
- 参数 `path`：路径。
- 参数 `fallback`：缺失回退值。
- 返回：命中的值副本或 fallback。
#### `DynamicCoercion::TryGetInt64`（方法）

```cpp
static bool TryGetInt64(const DynamicValue& value, Int64& output) noexcept
```

尝试把动态值转换为整数。

- 参数 `value`：输入值。
- 参数 `output`：输出：整数；失败时不变。
- 返回：转换成功返回 true。
#### `DynamicCoercion::ToInt64`（方法）

```cpp
static Int64 ToInt64(const DynamicValue& value, Int64 fallback = 0) noexcept
```

把动态值转换为整数，失败返回回退值。

- 参数 `value`：输入值。
- 参数 `fallback`：回退值。
- 返回：整数值或回退值。
#### `DynamicCoercion::TryGetDouble`（方法）

```cpp
static bool TryGetDouble(const DynamicValue& value, Float64& output) noexcept
```

尝试把动态值转换为浮点数。

- 参数 `value`：输入值。
- 参数 `output`：输出：浮点值；失败时不变。
- 返回：转换成功返回 true。
#### `DynamicCoercion::ToDouble`（方法）

```cpp
static Float64 ToDouble(const DynamicValue& value, Float64 fallback = 0.0) noexcept
```

把动态值转换为浮点数，失败返回回退值。

- 参数 `value`：输入值。
- 参数 `fallback`：回退值。
- 返回：浮点值或回退值。
#### `DynamicCoercion::ToBoolean`（方法）

```cpp
static bool ToBoolean(const DynamicValue& value, bool& output) noexcept
```

按文档化真值规则把动态值转换为布尔。

- 参数 `value`：输入值。
- 参数 `output`：输出：布尔值。
- 返回：恒为 true。
#### `DynamicCoercion::ToString`（方法）

```cpp
static String ToString(const DynamicValue& value)
```

把动态值转换为文本。

- 参数 `value`：输入值。
- 返回：文本表示。
#### `DynamicCoercion::ToStringList`（方法）

```cpp
static Collections::List<String> ToStringList(const DynamicValue& value)
```

把数组逐元素转为文本列表；非数组返回空列表。

- 参数 `value`：输入值。
- 返回：文本列表。
#### `DynamicCoercion::GetInt64`（方法）

```cpp
static Int64 GetInt64(const DynamicValue& root, StringView path, Int64 fallback = 0) noexcept
```

按路径读取整数值（借助默认值回退）。

- 参数 `root`：根值。
- 参数 `path`：路径。
- 参数 `fallback`：缺失或无法转换时的回退值。
- 返回：整数值或回退值。
#### `DynamicCoercion::GetString`（方法）

```cpp
static String GetString(const DynamicValue& root, StringView path, const String& fallback = String())
```

按路径读取文本值（缺失或非标量返回回退值）。

- 参数 `root`：根值。
- 参数 `path`：路径。
- 参数 `fallback`：缺失时的回退值。
- 返回：文本值或回退值。
#### `DynamicCoercion::GetBool`（方法）

```cpp
static bool GetBool(const DynamicValue& root, StringView path, bool fallback = false) noexcept
```

按路径读取布尔值。

- 参数 `root`：根值。
- 参数 `path`：路径。
- 参数 `fallback`：缺失时的回退值。
- 返回：布尔值或回退值。
## ASL/Dynamic/DynamicDiff.h

#### `DynamicDiff`（类型）

```cpp
class DynamicDiff final {
```

DynamicValue 树的结构差异计算与补丁应用工具。

#### `DynamicDiff::ChangeKind`（类型）

```cpp
enum class ChangeKind : UInt8 {
```

单条差异的类型。

#### `DynamicDiff::Added`（枚举值）

```cpp
Added = 0
```

右侧新增（左侧不存在）。

#### `DynamicDiff::Removed`（枚举值）

```cpp
Removed = 1
```

右侧删除（左侧存在）。

#### `DynamicDiff::Changed`（枚举值）

```cpp
Changed = 2
```

两侧均存在但值不同。

#### `DynamicDiff::Change`（类型）

```cpp
struct Change final {
```

一条结构差异记录。

#### `DynamicDiff::Change::Path`（字段）

```cpp
String Path
```

目标路径（根为空串）。

#### `DynamicDiff::Change::Kind`（字段）

```cpp
ChangeKind Kind = ChangeKind::Changed
```

差异类型。

#### `DynamicDiff::Change::Left`（字段）

```cpp
DynamicValue Left
```

左侧旧值（Added 时为 null）。

#### `DynamicDiff::Change::Right`（字段）

```cpp
DynamicValue Right
```

右侧新值（Removed 时为 null）。

#### `DynamicDiff::Diff`（方法）

```cpp
static bool Diff(const DynamicValue& left, const DynamicValue& right, Collections::List<Change>& changes, String* error = nullptr)
```

递归比较两棵 DynamicValue 树。

- 参数 `left`：左侧（旧）值。
- 参数 `right`：右侧（新）值。
- 参数 `changes`：输出：差异列表（先清空）。
- 参数 `error`：可选错误输出（当前保留参数以统一接口）。
- 返回：成功返回 true。
#### `DynamicDiff::Apply`（方法）

```cpp
static bool Apply(const DynamicValue& target, const Collections::List<Change>& changes, DynamicValue& output, String* error = nullptr)
```

把差异列表应用到目标值上。

- 参数 `target`：原始值。
- 参数 `changes`：差异列表。
- 参数 `output`：输出：应用后的新值；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：全部差异成功应用返回 true。
#### `DynamicDiff::Format`（方法）

```cpp
static String Format(const Collections::List<Change>& changes)
```

把差异列表格式化为文本行。

- 参数 `changes`：差异列表。
- 返回：每行一条：changed 用 "~ path: old => new"，added 用 "+ path: value"， removed 用 "- path: value"。
## ASL/Dynamic/DynamicDispatch.h

#### `DynamicValueOps`（类型）

```cpp
class DynamicValueOps final {
```

对 `DynamicValue` 做类型探测、转换、克隆与判等的纯静态工具；不引入新的值类型。

#### `DynamicValueOps::IsNull`（方法）

```cpp
static bool IsNull(const DynamicValue& value) noexcept
```

判断值是否为 JSON null。

- 参数 `value`：待检查的值。
- 返回：类型为 Null 时返回 `true`，否则返回 `false`。
#### `DynamicValueOps::TryGetInt64`（方法）

```cpp
static bool TryGetInt64(const DynamicValue& value, Int64& out) noexcept
```

把 JSON number 读为 64 位有符号整数。

- 参数 `value`：来源值；仅 Number 类型可转换。
- 参数 `out`：输出：成功时写入整数位模式，或由浮点向零截断的结果。
- 返回：类型为 Number 时返回 `true`；否则返回 `false` 且不修改 `out`。
#### `DynamicValueOps::TryGetDouble`（方法）

```cpp
static bool TryGetDouble(const DynamicValue& value, double& out) noexcept
```

把 JSON number 读为双精度浮点。

- 参数 `value`：来源值；仅 Number 类型可转换。
- 参数 `out`：输出：成功时写入数值的浮点视图。
- 返回：类型为 Number 时返回 `true`；否则返回 `false` 且不修改 `out`。
#### `DynamicValueOps::TryGetString`（方法）

```cpp
static bool TryGetString(const DynamicValue& value, String& out)
```

把 JSON string 读为 `String`。

- 参数 `value`：来源值；仅 String 类型可转换，不做数字到文本的隐式转换。
- 参数 `out`：输出：成功时写入字符串内容。
- 返回：类型为 String 时返回 `true`；否则返回 `false` 且不修改 `out`。
#### `DynamicValueOps::TryGetBool`（方法）

```cpp
static bool TryGetBool(const DynamicValue& value, bool& out) noexcept
```

把 JSON boolean 读为 `bool`。

- 参数 `value`：来源值；仅 Boolean 类型可转换，不使用 `AsBool` 的真值规则。
- 参数 `out`：输出：成功时写入布尔值。
- 返回：类型为 Boolean 时返回 `true`；否则返回 `false` 且不修改 `out`。
#### `DynamicValueOps::AsBool`（方法）

```cpp
static bool AsBool(const DynamicValue& value) noexcept
```

按脚本语言的真值规则求布尔：null、false、数值 0、空串为假，其余（含数组/对象）为真。

- 参数 `value`：待求值的值。
- 返回：假值集合之外返回 `true`。
#### `DynamicValueOps::Clone`（方法）

```cpp
static DynamicValue Clone(const DynamicValue& value)
```

深拷贝一个值：数组/对象容器及其所有后代都不与原值共享。

- 参数 `value`：源值。
- 返回：与 `value` 等价但容器完全独立的新值。
- 说明：JsonValue 的拷贝构造调用 CopyFrom，对每个非空容器执行 `new ArrayStorage(*other)` 或 `new ObjectStorage(*other)`；List 的元素拷贝又走 JsonValue 拷贝构造， 于是递归完成整棵树的复制。因此 JsonValue 的值语义本身就是深拷贝， `return value;` 触发的正是这条路径，无需再手工递归克隆。
#### `DynamicValueOps::ToDisplayString`（方法）

```cpp
static String ToDisplayString(const DynamicValue& value)
```

生成适合日志与 UI 展示的文本。

- 参数 `value`：待展示的值。
- 返回：String 类型直接返回其内容（不带引号）；其余类型返回紧凑 JSON 文本。
#### `DynamicValueOps::Equals`（方法）

```cpp
static bool Equals(const DynamicValue& left, const DynamicValue& right)
```

按 JSON 值语义递归判等：类型须一致，对象按键集合与对应值比较（与成员顺序无关）。

- 参数 `left`：左侧值。
- 参数 `right`：右侧值。
- 返回：两值结构及内容相同时返回 `true`。
- 说明：数字比较：两者均为整数时按位模式及有无符号标记比较，否则按浮点视图比较，故 `2` 与 `2.0` 相等。
#### `DynamicInvoker`（类型）

```cpp
class DynamicInvoker final {
```

名称到处理器的注册表；只负责分发，不校验参数的个数与类型（由处理器自行校验）。

#### `DynamicInvoker::Handler`（别名）

```cpp
using Handler = Delegate<DynamicValue(const Collections::List<DynamicValue>&)>
```

处理器签名：接收参数列表，返回 `DynamicValue`。

#### `DynamicInvoker::Register`（方法）

```cpp
void Register(const String& name, Handler handler)
```

注册处理器；同名重复注册直接覆盖旧处理器，不报错也不保留旧值。

- 参数 `name`：处理器名称，区分大小写。
- 参数 `handler`：要登记的处理器，可为空；空处理器注册后视为不可调用。
#### `DynamicInvoker::TryInvoke`（方法）

```cpp
bool TryInvoke(const String& name, const Collections::List<DynamicValue>& args, DynamicValue& result) const
```

按名称调用处理器；未注册、已注销、处理器为空或处理器抛异常时返回 `false`。

- 参数 `name`：要调用的名称。
- 参数 `args`：原样转发给处理器的参数列表。
- 参数 `result`：输出：仅处理器成功返回时写入，其余情况保持不变。
- 返回：成功分发并拿到返回值时为 `true`。
- 说明：异常在此转为 `false`，保证本方法不向外抛异常；参数校验完全交给处理器。
#### `DynamicInvoker::Contains`（方法）

```cpp
bool Contains(const String& name) const noexcept
```

判断名称是否已注册（含注册了空处理器的情况）。

- 参数 `name`：要查询的名称。
- 返回：名称存在返回 `true`。
#### `DynamicInvoker::Names`（方法）

```cpp
Collections::List<String> Names() const
```

返回当前已注册的名称快照，顺序由内部哈希表决定。

- 返回：名称列表；无注册项时为空列表。
#### `DynamicInvoker::Unregister`（方法）

```cpp
void Unregister(const String& name)
```

注销名称；名称不存在时静默返回，不改变注册表。

- 参数 `name`：要注销的名称。
#### `DynamicPropertyBag`（类型）

```cpp
class DynamicPropertyBag final {
```

以 JSON object 为存储的键值包，支持 `"a.b.c"` 形式的分层点路径。

#### `DynamicPropertyBag::DynamicPropertyBag`（方法）

```cpp
DynamicPropertyBag() : root(Serialization::JsonValue::MakeObject())
```

构造一个根节点为空对象、且未绑定任何 `DynamicInvoker` 的属性包。

#### `DynamicPropertyBag::Set`（方法）

```cpp
bool Set(const String& path, const DynamicValue& value)
```

按点路径写入值；缺失的中间层自动创建为空对象，已存在的对象层直接复用。

- 参数 `path`：点分隔路径，如 `"a.b.c"`；每段须非空且不含空段。
- 参数 `value`：要写入叶子位置的值，按深拷贝保存。
- 返回：路径合法且可写入时返回 `true`。
- 说明：写入前先在根节点的克隆上完整走通整条路径，全部成功才提交回根节点。 因此空段（`"a..b"`、首尾的点）、非对象中间层、空路径等任何失败 都不会留下部分写入，原状态保持不变。
#### `DynamicPropertyBag::TryGet`（方法）

```cpp
bool TryGet(const String& path, DynamicValue& out) const
```

读取点路径对应的值。

- 参数 `path`：点分隔路径。
- 参数 `out`：输出：仅路径完整存在时写入，否则保持不变。
- 返回：所有段都存在且中间层均为对象时返回 `true`。
#### `DynamicPropertyBag::Contains`（方法）

```cpp
bool Contains(const String& path) const
```

判断点路径是否存在（叶子的值即使是 JSON null 也算存在）。

- 参数 `path`：点分隔路径。
- 返回：路径可完整解析时返回 `true`。
#### `DynamicPropertyBag::Remove`（方法）

```cpp
bool Remove(const String& path)
```

删除点路径对应的叶子成员；中间层对象保留，不做空对象清理。

- 参数 `path`：点分隔路径。
- 返回：路径合法且叶子确实被删除时返回 `true`；失败时不修改任何状态。
#### `DynamicPropertyBag::SetInvoker`（方法）

```cpp
void SetInvoker(const DynamicInvoker* invoker) noexcept
```

绑定一个可选的调用器；本类只保存裸指针，不拥有其生命周期。

- 参数 `invoker`：调用器指针，`nullptr` 表示解除绑定。
- 说明：调用方必须保证指针在本对象使用期间有效；由 `FromJson` 重载数据时绑定保持不变。
#### `DynamicPropertyBag::TryCall`（方法）

```cpp
bool TryCall(const String& name, const Collections::List<DynamicValue>& args, DynamicValue& out) const
```

把调用请求转发给已绑定的 `DynamicInvoker`。

- 参数 `name`：处理器名称。
- 参数 `args`：转发给处理器的参数列表。
- 参数 `out`：输出：仅成功时写入。
- 返回：未绑定调用器或调用器未成功处理时返回 `false`。
#### `DynamicPropertyBag::ToJson`（方法）

```cpp
String ToJson() const
```

把整棵属性树序列化为紧凑 JSON 文本。

- 返回：根节点对象对应的 JSON 文本。
#### `DynamicPropertyBag::FromJson`（方法）

```cpp
static bool FromJson(const String& json, DynamicPropertyBag& out, String& error)
```

从 JSON 文本整体替换属性树；根节点必须是 object。

- 参数 `json`：待解析的 JSON 文本。
- 参数 `out`：输出：成功时写入新的属性包；失败时保持不变。
- 参数 `error`：输出：失败原因；成功时为空串。
- 返回：解析成功且根节点为对象时返回 `true`。
- 说明：JsonValue 的解析失败本身不抛异常；这里仍捕获所有异常以满足本头"不向外抛异常"的约束。
#### `DynamicBinder`（类型）

```cpp
class DynamicBinder final {
```

把属性包的字段绑定到强类型委托；通过 Delegate 与编译期类型分派实现，不使用 RTTI。

#### `DynamicBinder::DynamicBinder`（方法）

```cpp
explicit DynamicBinder(DynamicPropertyBag& bag) noexcept : bag(&bag)
```

绑定到指定属性包；本类只保存引用，调用方需保证属性包活过本对象。

- 参数 `bag`：被读写的属性包。
#### `DynamicBinder::Bind`（方法）

```cpp
void Bind(const String& path, Delegate<T()> getter, Delegate<void(T)> setter)
```

注册或替换一个路径的 getter/setter；同一路径重复绑定覆盖旧条目。

- 参数 `path`：属性包中的点路径。
- 参数 `getter`：读取强类型值的委托。
- 参数 `setter`：写入强类型值的委托。
- 类型参数 `T`：支持 `String`、`bool`、整型与浮点型； 转换分别走 DynamicValueOps 的 TryGetString / TryGetBool / TryGetInt64 / TryGetDouble。
- 说明：Pull 从属性包读出并调用 setter；Push 调用 getter 并写回属性包。
#### `DynamicBinder::Pull`（方法）

```cpp
bool Pull(const String& path)
```

从属性包读取字段、转换类型并调用 setter。

- 参数 `path`：已绑定的点路径。
- 返回：字段存在、类型转换成功且 setter 正常返回时为 `true`；否则为 `false` 且属性包不变。
- 说明：未绑定、路径不存在、类型不符或委托抛异常均返回 `false`；异常被吞掉以满足不抛异常约束。
#### `DynamicBinder::Push`（方法）

```cpp
bool Push(const String& path)
```

调用 getter、把强类型值转换为 DynamicValue 并写回属性包。

- 参数 `path`：已绑定的点路径。
- 返回：getter 正常返回且点路径可写入时为 `true`；否则为 `false`。
- 说明：getter 抛异常或路径非法时返回 `false`，不向外抛异常。
#### `DynamicBinder::BoundCount`（方法）

```cpp
SizeType BoundCount() const noexcept
```

返回当前已注册的绑定数量。

- 返回：绑定条目数；无绑定时返回 0。
## ASL/Dynamic/DynamicQuery.h

#### `DynamicQuery`（类型）

```cpp
class DynamicQuery final {
```

DynamicValue 数组的查询与聚合工具。

#### `DynamicQuery::Filter`（方法）

```cpp
static bool Filter(const DynamicValue& array, StringView path, const DynamicValue& expected, DynamicValue& output, String* error = nullptr)
```

按路径解析结果与期望值判等来过滤数组元素。

- 参数 `array`：输入数组。
- 参数 `path`：元素内的取值路径；空路径表示元素本身。
- 参数 `expected`：期望值（JSON 等值比较）。
- 参数 `output`：输出：匹配元素组成的新数组；失败时不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `DynamicQuery::Count`（方法）

```cpp
static bool Count(const DynamicValue& array, StringView path, const DynamicValue& expected, SizeType& count, String* error = nullptr)
```

统计满足条件的数组元素数量。

- 参数 `array`：输入数组。
- 参数 `path`：元素内的取值路径；空路径表示元素本身。
- 参数 `expected`：期望值。
- 参数 `count`：输出：匹配数量；失败时不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `DynamicQuery::Select`（方法）

```cpp
static bool Select(const DynamicValue& array, StringView path, DynamicValue& output, String* error = nullptr)
```

投影数组：取每个元素指定路径的值组成新数组（缺失写 null）。

- 参数 `array`：输入数组。
- 参数 `path`：取值路径；空路径表示元素本身。
- 参数 `output`：输出：投影数组；失败时不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `DynamicQuery::Sum`（方法）

```cpp
static bool Sum(const DynamicValue& array, StringView path, Float64& sum, String* error = nullptr)
```

对指定路径的数值字段求和。

- 参数 `array`：输入数组。
- 参数 `path`：数值字段路径。
- 参数 `sum`：输出：总和；失败时不变。
- 参数 `error`：可选错误消息输出。
- 返回：所有元素均解析到数字时返回 true。
#### `DynamicQuery::OrderBy`（方法）

```cpp
static bool OrderBy(const DynamicValue& array, StringView path, bool descending, DynamicValue& output, String* error = nullptr)
```

按路径值排序（稳定排序，缺失值按 null 排在最前）。

- 参数 `array`：输入数组。
- 参数 `path`：排序键路径。
- 参数 `descending`：true 为降序，false 为升序。
- 参数 `output`：输出：排序后的新数组；失败时不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `DynamicQuery::Distinct`（方法）

```cpp
static bool Distinct(const DynamicValue& array, StringView path, DynamicValue& output, String* error = nullptr)
```

按路径值去重，保留首次出现的元素。

- 参数 `array`：输入数组。
- 参数 `path`：去重键路径。
- 参数 `output`：输出：去重后的新数组；失败时不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
#### `DynamicQuery::GroupBy`（方法）

```cpp
static bool GroupBy(const DynamicValue& array, StringView path, DynamicValue& output, String* error = nullptr)
```

按键路径分组：输出对象，键为分组值的文本表示，值为元素数组。

- 参数 `array`：输入数组。
- 参数 `path`：分组键路径。
- 参数 `output`：输出：分组对象；失败时不变。
- 参数 `error`：可选错误消息输出。
- 返回：成功返回 true。
- 说明：字符串键取原文本，数字/布尔取紧凑 JSON 文本，null 取 "null"， 路径缺失取空串键。
## ASL/Dynamic/DynamicTemplate.h

#### `DynamicTemplate`（类型）

```cpp
class DynamicTemplate final {
```

基于 DynamicValue 上下文的文本模板渲染器。

#### `DynamicTemplate::MissingPolicy`（类型）

```cpp
enum class MissingPolicy : UInt8 {
```

占位符路径缺失时的处理策略。

#### `DynamicTemplate::Empty`（枚举值）

```cpp
Empty = 0
```

替换为空串。

#### `DynamicTemplate::Keep`（枚举值）

```cpp
Keep = 1
```

原样保留占位符（含两侧花括号）。

#### `DynamicTemplate::Error`（枚举值）

```cpp
Error = 2
```

视为渲染错误并返回 false。

#### `DynamicTemplate::Options`（类型）

```cpp
struct Options final {
```

渲染选项。

#### `DynamicTemplate::Options::EscapeHtml`（字段）

```cpp
bool EscapeHtml = false
```

是否对替换文本做 HTML 实体转义。

#### `DynamicTemplate::Options::Missing`（字段）

```cpp
MissingPolicy Missing = MissingPolicy::Empty
```

缺失路径处理策略。

#### `DynamicTemplate::Render`（方法）

```cpp
static bool Render(const DynamicValue& context, StringView templateText, const Options& options, String& output, String& error)
```

按选项渲染模板。

- 参数 `context`：取值上下文（通常为对象）。
- 参数 `templateText`：模板文本。
- 参数 `options`：渲染选项。
- 参数 `output`：输出：渲染结果；失败时保持不变。
- 参数 `error`：输出：失败原因；成功时清空。
- 返回：渲染成功返回 true。
#### `DynamicTemplate::Render`（方法）

```cpp
static bool Render(const DynamicValue& context, StringView templateText, String& output, String& error)
```

以默认选项（缺失为空串、不转义）渲染模板。

- 参数 `context`：取值上下文。
- 参数 `templateText`：模板文本。
- 参数 `output`：输出：渲染结果；失败时保持不变。
- 参数 `error`：输出：失败原因。
- 返回：渲染成功返回 true。
#### `DynamicTemplate::EscapeHtml`（方法）

```cpp
static String EscapeHtml(StringView text)
```

HTML 实体转义：& < > &quot; &#39;。

- 参数 `text`：原始文本。
- 返回：转义后文本。
## ASL/Dynamic/ExpandoObject.h

#### `DynamicValue`（别名）

```cpp
using DynamicValue = Serialization::JsonValue
```

成员值统一用 JsonValue 承载（字符串 / 数字 / 布尔 / 嵌套对象都能放）

#### `DynamicObject`（类型）

```cpp
class DynamicObject {
```

类型 `DynamicObject`：职责与用法见下列公开成员。

#### `DynamicObject::~DynamicObject`（方法）

```cpp
virtual ~DynamicObject()
```

提供 `~DynamicObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DynamicObject::TryGetMember`（方法）

```cpp
virtual bool TryGetMember(const String& name, DynamicValue& result) const
```

对应 DynamicObject.TryGetMember

- 参数 `name`：名称标识。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DynamicObject::TrySetMember`（方法）

```cpp
virtual bool TrySetMember(const String& name, const DynamicValue& value)
```

对应 DynamicObject.TrySetMember

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DynamicObject::TryInvokeMember`（方法）

```cpp
virtual bool TryInvokeMember(const String& name, DynamicValue& result)
```

对应 DynamicObject.TryInvokeMember（无参版本）

- 参数 `name`：名称标识。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `DynamicObject::GetDynamicMemberNames`（方法）

```cpp
virtual Collections::List<String> GetDynamicMemberNames() const
```

对应 DynamicObject.GetDynamicMemberNames

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpandoObject`（类型）

```cpp
class ExpandoObject : public DynamicObject {
```

类型 `ExpandoObject`：职责与用法见下列公开成员。

#### `ExpandoObject::ExpandoObject`（方法）

```cpp
ExpandoObject()
```

提供 `ExpandoObject` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpandoObject::operator`（方法）

```cpp
DynamicValue& operator[](const String& name)
```

对应 ExpandoObject 的索引器（成员不存在时抛 KeyNotFoundException）

#### `ExpandoObject::operator`（方法）

```cpp
const DynamicValue& operator[](const String& name) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `ExpandoObject::Add`（方法）

```cpp
void Add(const String& name, const DynamicValue& value)
```

对应 IDictionary<string, object>.Add

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpandoObject::Add`（方法）

```cpp
void Add(const String& name, DynamicValue&& value)
```

对应 IDictionary<string, object>.TryAdd / TryGetValue 右值重载：值被移动进成员表

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpandoObject::TryAdd`（方法）

```cpp
bool TryAdd(const String& name, const DynamicValue& value)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ExpandoObject::TryAdd`（方法）

```cpp
bool TryAdd(const String& name, DynamicValue&& value)
```

尝试完成 `TryAdd` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ExpandoObject::TryGetMember`（方法）

```cpp
bool TryGetMember(const String& name, DynamicValue& result) const override
```

尝试完成 `TryGetMember` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ExpandoObject::TrySetMember`（方法）

```cpp
bool TrySetMember(const String& name, const DynamicValue& value) override
```

尝试完成 `TrySetMember` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ExpandoObject::TrySetMember`（方法）

```cpp
bool TrySetMember(const String& name, DynamicValue&& value)
```

尝试完成 `TrySetMember` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ExpandoObject::ContainsKey`（方法）

```cpp
bool ContainsKey(const String& name) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ExpandoObject::Remove`（方法）

```cpp
bool Remove(const String& name)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpandoObject::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExpandoObject::Count`（方法）

```cpp
SizeType Count() const
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ExpandoObject::GetDynamicMemberNames`（方法）

```cpp
Collections::List<String> GetDynamicMemberNames() const override
```

获取 `GetDynamicMemberNames` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `DynamicObjectExtensions`（类型）

```cpp
class DynamicObjectExtensions {
```

类型 `DynamicObjectExtensions`：职责与用法见下列公开成员。

#### `DynamicObjectExtensions::GetMember`（方法）

```cpp
static DynamicValue GetMember(const DynamicObject& target, const String& name)
```

等价于在 C# 里写 `dynamic d = ...; var v = d.Name;`

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `DynamicObjectExtensions::SetMember`（方法）

```cpp
static void SetMember(DynamicObject& target, const String& name, const DynamicValue& value)
```

等价于 `d.Name = value;`

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `DynamicObjectExtensions::IsMemberDefined`（方法）

```cpp
static bool IsMemberDefined(const DynamicObject& target, const String& name)
```

判断 `IsMemberDefined` 描述的条件是否成立。

- 参数 `target`：其类型与用途由方法签名决定。
- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Dynamic/Variant.h

#### `VariantKind`（类型）

```cpp
enum class VariantKind : UInt8 {
```

Variant 承载的类型。

#### `Empty`（枚举值）

```cpp
Empty = 0
```

空。

#### `Integer`（枚举值）

```cpp
Integer = 1
```

Int64。

#### `Real`（枚举值）

```cpp
Real = 2
```

Float64。

#### `Boolean`（枚举值）

```cpp
Boolean = 3
```

布尔。

#### `Pointer`（枚举值）

```cpp
Pointer = 4
```

裸指针。

#### `Text`（枚举值）

```cpp
Text = 5
```

文本（拥有）。

#### `View`（枚举值）

```cpp
View = 6
```

文本视图（不拥有）。

#### `Variant`（类型）

```cpp
class Variant final {
```

小型动态值（无 RTTI、无引用计数）。

#### `Variant::InlineTextCapacity`（字段）

```cpp
static constexpr SizeType InlineTextCapacity = 15
```

短文本内联容量（另留 1 字节存长度）。

#### `Variant::Variant`（方法）

```cpp
Variant() noexcept
```

构造 `Variant`：按参数初始化实例。

#### `Variant::Variant`（方法）

```cpp
Variant(Int32 value) noexcept
```

构造 `Variant`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `Variant::Variant`（方法）

```cpp
Variant(Int64 value) noexcept
```

构造 `Variant`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `Variant::Variant`（方法）

```cpp
Variant(UInt64 value) noexcept
```

构造 `Variant`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `Variant::Variant`（方法）

```cpp
Variant(Float64 value) noexcept
```

构造 `Variant`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `Variant::Variant`（方法）

```cpp
Variant(bool value) noexcept
```

构造 `Variant`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `Variant::Variant`（方法）

```cpp
Variant(void* value) noexcept
```

构造 `Variant`：按参数初始化实例。

- 参数 `value`：输入参数 `value`。
#### `Variant::Variant`（方法）

```cpp
Variant(const char* text)
```

构造 `Variant`：按参数初始化实例。

- 参数 `text`：输入参数 `text`。
#### `Variant::Variant`（方法）

```cpp
Variant(StringView text)
```

构造 `Variant`：按参数初始化实例。

- 参数 `text`：输入参数 `text`。
#### `Variant::Variant`（方法）

```cpp
Variant(const String& text)
```

构造 `Variant`：按参数初始化实例。

- 参数 `text`：输入参数 `text`。
#### `Variant::~Variant`（方法）

```cpp
~Variant()
```

函数 `~Variant`：按参数完成对应操作。

- 返回：操作结果。
#### `Variant::Variant`（方法）

```cpp
Variant(const Variant& other)
```

构造 `Variant`：按参数初始化实例。

- 参数 `other`：输入参数 `other`。
#### `Variant::Variant`（方法）

```cpp
Variant(Variant&& other) noexcept
```

构造 `Variant`：按参数初始化实例。

- 参数 `other`：输入参数 `other`。
#### `Variant::operator`（方法）

```cpp
Variant& operator=(const Variant& other)
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Variant::operator`（方法）

```cpp
Variant& operator=(Variant&& other) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `Variant::Swap`（方法）

```cpp
void Swap(Variant& other) noexcept
```

交换两个值。

#### `Variant::Kind`（方法）

```cpp
VariantKind Kind() const noexcept
```

当前类型。

#### `Variant::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

#### `Variant::IsTextInline`（方法）

```cpp
bool IsTextInline() const noexcept
```

文本是否内联存储（无堆分配）。

#### `Variant::AsInt64`（方法）

```cpp
Int64 AsInt64(Int64 fallback = 0) const noexcept
```

读取整数；类型不符返回默认值。

#### `Variant::AsDouble`（方法）

```cpp
Float64 AsDouble(Float64 fallback = 0) const noexcept
```

读取实数；类型不符返回默认值。

#### `Variant::AsBool`（方法）

```cpp
bool AsBool(bool fallback = false) const noexcept
```

读取布尔（非 0 为真）。

#### `Variant::AsPointer`（方法）

```cpp
void* AsPointer() const noexcept
```

读取指针；类型不符返回 nullptr。

#### `Variant::AsView`（方法）

```cpp
StringView AsView() const noexcept
```

读取文本视图（不复制）。

#### `Variant::Equals`（方法）

```cpp
bool Equals(const Variant& other) const noexcept
```

值相等（文本按内容比较，不区分内联/堆存储）。

## ASL/Dynamic/VariantFormat.h

#### `VariantFormat`（类型）

```cpp
class VariantFormat final {
```

Variant 文本格式化、解析、比较与哈希工具。

#### `VariantFormat::ToText`（方法）

```cpp
static String ToText(const Variant& value, bool quoteText = false)
```

把 Variant 格式化为可读文本。

- 参数 `value`：输入变体。
- 参数 `quoteText`：为 true 时文本值加双引号并转义控制字符。
- 返回：格式化文本。
#### `VariantFormat::TryParse`（方法）

```cpp
static bool TryParse(StringView text, Variant& output)
```

尝试解析文本为布尔、整数或实数（失败不修改输出）。

- 参数 `text`：输入文本（前后空白忽略）。
- 参数 `output`：输出：解析结果。
- 返回：识别成功返回 true。
#### `VariantFormat::TryParseInt`（方法）

```cpp
static bool TryParseInt(StringView text, Int64& output) noexcept
```

严格解析十进制整数（可带 +/- 符号）。

- 参数 `text`：输入文本。
- 参数 `output`：输出：整数值；失败时不变。
- 返回：合法整数返回 true。
#### `VariantFormat::TryParseReal`（方法）

```cpp
static bool TryParseReal(StringView text, Float64& output) noexcept
```

解析实数（整数、小数或科学计数法形式）。

- 参数 `text`：输入文本。
- 参数 `output`：输出：浮点值；失败时不变。
- 返回：合法实数返回 true。
#### `VariantFormat::Compare`（方法）

```cpp
static int Compare(const Variant& left, const Variant& right) noexcept
```

按文档化规则比较两个 Variant。

- 参数 `left`：左侧值。
- 参数 `right`：右侧值。
- 返回：负数表示 left 小，0 表示相等，正数表示 left 大。
#### `VariantFormat::Hash`（方法）

```cpp
static UInt64 Hash(const Variant& value) noexcept
```

计算 Variant 的 FNV-1a 64 位哈希（与 Compare 相等语义一致）。

- 参数 `value`：输入变体。
- 返回：哈希值。
## ASL/Dynamic/VariantJson.h

#### `VariantJson`（类型）

```cpp
class VariantJson final {
```

Variant 与 JSON 值/文本之间的标量转换工具。

#### `VariantJson::ToJson`（方法）

```cpp
static Serialization::JsonValue ToJson(const Variant& value)
```

把 Variant 转为 JSON 值（Pointer 与 Empty 均为 null）。

- 参数 `value`：输入变体。
- 返回：对应的 JSON 标量值。
#### `VariantJson::TryFromJson`（方法）

```cpp
static bool TryFromJson(const Serialization::JsonValue& value, Variant& output)
```

尝试把 JSON 标量值转为 Variant。

- 参数 `value`：输入 JSON 值。
- 参数 `output`：输出：转换结果；失败时保持不变。
- 返回：输入为标量（null/布尔/数字/字符串）时返回 true。
#### `VariantJson::FromJson`（方法）

```cpp
static Variant FromJson(const Serialization::JsonValue& value)
```

把 JSON 值转为 Variant；容器与未知类型返回 Empty。

- 参数 `value`：输入 JSON 值。
- 返回：转换结果（失败返回空 Variant）。
#### `VariantJson::ToJsonText`（方法）

```cpp
static String ToJsonText(const Variant& value)
```

把 Variant 序列化为 JSON 标量文本。

- 参数 `value`：输入变体。
- 返回：JSON 文本（字符串带引号与转义，Pointer/Empty 为 "null"）。
#### `VariantJson::FromJsonText`（方法）

```cpp
static bool FromJsonText(StringView text, Variant& output, String* error = nullptr)
```

解析 JSON 标量文本为 Variant。

- 参数 `text`：JSON 文本。
- 参数 `output`：输出：解析结果；失败时保持不变。
- 参数 `error`：可选错误消息输出。
- 返回：解析到标量并转换成功返回 true。
#### `VariantJson::TryGetInt64`（方法）

```cpp
static bool TryGetInt64(const Variant& value, Int64& output) noexcept
```

尝试读取整数（仅 Integer 类型）。

- 参数 `value`：输入变体。
- 参数 `output`：输出：整数值；失败时不变。
- 返回：类型为 Integer 时返回 true。
#### `VariantJson::TryGetDouble`（方法）

```cpp
static bool TryGetDouble(const Variant& value, Float64& output) noexcept
```

尝试读取浮点数（Integer 与 Real 均可）。

- 参数 `value`：输入变体。
- 参数 `output`：输出：浮点值；失败时不变。
- 返回：类型为 Integer 或 Real 时返回 true。
## ASL/Dynamic/VariantPerfKernels.h

#### `VariantPerfKernels`（类型）

```cpp
class VariantPerfKernels final {
```

动态值标签与位统计内核。

#### `VariantPerfKernels::VariantPerfKernels`（方法）

```cpp
VariantPerfKernels()
```

静态类，禁止实例化。

#### `VariantPerfKernels::VariantPerfKernelsTrailingZeros64`（方法）

```cpp
static int VariantPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
#### `VariantPerfKernels::VariantPerfKernelsHash64`（方法）

```cpp
static UInt64 VariantPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `VariantPerfKernels::VariantPerfKernelsPopCountWords`（方法）

```cpp
static SizeType VariantPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。