# ASL API 参考 · Resources

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 3 |
| 类型 / 别名 | 7 |
| 方法 / 函数 | 50 |
| 字段 | 1 |
| 枚举值 | 0 |
| 符号总数 | 58 |
| 已文档化 | 58 |

## 头文件

- `ASL/Resources/ResourceBundle.h`
- `ASL/Resources/ResourceKeyPerfKernels.h`
- `ASL/Resources/ResourceManager.h`

## ASL/Resources/ResourceBundle.h

#### `ParentCultureOf`（方法）

```cpp
inline String ParentCultureOf(const String& culture)
```

取 culture 的父级：从末尾截断最后一个 '-' 或 '_' 及其后内容，无分隔段时返回空串。

- 参数 `culture`：待截断的区域名。
- 返回：父级区域名；本身没有分隔段时为空字符串。
#### `ChainContains`（方法）

```cpp
inline bool ChainContains(const Collections::List<String>& chain, const String& value)
```

在区域回退链中判重；链元素按包含关系严格缩短，重复项只可能来自畸形输入。

#### `IsRegionSegment`（方法）

```cpp
inline bool IsRegionSegment(const String& segment)
```

判断末段是否为地区段：两位大写字母（ISO 3166）或三位数字（UN M.49）。

#### `name`（字段）

```cpp
String name
```

原始区域名，空串表示不变文化。

#### `CultureInfoLite`（方法）

```cpp
explicit CultureInfoLite(const String& name) : name(name)
```

用区域名构造；不做合法性裁剪，非法名仍可按段规则生成回退链。

- 参数 `name`：形如 "zh-Hans-CN"、"en-US" 或空串。
#### `Name`（方法）

```cpp
String Name() const noexcept
```

返回构造时传入的原始区域名。

#### `NeutralName`（方法）

```cpp
String NeutralName() const
```

去掉地区段后的中性区域名；末段不是地区（如脚本 Hans）时保持原样。

#### `Language`（方法）

```cpp
String Language() const
```

取第一段语言码；空串返回空串。

#### `FallbackChain`（方法）

```cpp
Collections::List<String> FallbackChain() const
```

生成由具体到一般的回退链，例如 zh-Hans-CN 得到 ["zh-Hans-CN", "zh-Hans", "zh", ""]；结果去重且以不变文化收尾。

#### `IsWellFormed`（方法）

```cpp
static bool IsWellFormed(const String& name)
```

校验区域名：空串合法；其余必须以 '-' 分段，每段非空且只含字母或数字。

#### `ResourceBundle`（类型）

```cpp
class ResourceBundle final {
```

类型 `ResourceBundle`：职责与用法见下列公开成员。

#### `ResourceBundle::Add`（方法）

```cpp
void Add(const String& culture, const ResourceSet& set)
```

按 culture 注册资源集；同名 culture 以本次内容覆盖。

- 参数 `culture`：区域名，可为空串。
- 参数 `set`：该区域下的键值集合。
#### `ResourceBundle::TryGetString`（方法）

```cpp
bool TryGetString(const String& culture, const String& key, String& out) const
```

按 CultureInfoLite::FallbackChain 逐层查找；全部未命中时返回 false 且不修改 out。

- 参数 `culture`：起始区域名。
- 参数 `key`：资源键。
- 参数 `out`：命中时写入对应字符串。
- 返回：找到返回 true，否则返回 false。
#### `ResourceBundle::GetStringOrDefault`（方法）

```cpp
String GetStringOrDefault(const String& culture, const String& key, const String& fallback) const
```

查找资源，未命中时返回调用方提供的兜底字符串。

#### `ResourceBundle::Contains`（方法）

```cpp
bool Contains(const String& culture, const String& key) const
```

判断按回退链能否取到指定键（包括不变文化层）。

#### `ResourceBundle::CultureCount`（方法）

```cpp
SizeType CultureCount() const noexcept
```

返回已注册的资源集个数。

#### `ResourceBundle::Cultures`（方法）

```cpp
Collections::List<String> Cultures() const
```

返回按字典序排列的全部 culture 名。

#### `ResourceBundle::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部区域资源集，对象可继续使用。

#### `ResourceBundle::ParentCulture`（方法）

```cpp
static String ParentCulture(const String& culture)
```

父级区域规则，与 ResourceManager 的 ParentCulture 对齐（支持 '-' 与 '_'）。

#### `ResourceFormatter`（类型）

```cpp
class ResourceFormatter final {
```

类型 `ResourceFormatter`：职责与用法见下列公开成员。

#### `ResourceFormatter::TryFormat`（方法）

```cpp
static bool TryFormat(const String& pattern, const Collections::List<String>& arguments, String& out)
```

逐字符展开 {0}/{1} 占位符；"{{" 与 "}}" 输出字面大括号且不会被二次扫描。

- 参数 `pattern`：含占位符的模板。
- 参数 `arguments`：按索引排列的替换值。
- 参数 `out`：写入展开结果；缺参数或越界时保留原占位符文本。
- 返回：所有占位符都有对应参数且无未闭合括号时返回 true。
#### `ResourceFormatter::Format`（方法）

```cpp
static String Format(const String& pattern, const Collections::List<String>& arguments)
```

调用 TryFormat 展开模板；失败时仍返回已写出的、保留原占位符的结果。

#### `ResourceFormatter::TryFormatNamed`（方法）

```cpp
static bool TryFormatNamed(const String& pattern, const Collections::Dictionary<String, String>& arguments, String& out)
```

按 {name} 展开命名占位符；转义规则与 TryFormat 相同，未知名字原样保留。

- 参数 `pattern`：含命名占位符的模板。
- 参数 `arguments`：名字到替换值的映射。
- 参数 `out`：写入展开结果。
- 返回：全部名字都能解析且无未闭合括号时返回 true。
#### `ResourceBinary`（类型）

```cpp
class ResourceBinary final {
```

类型 `ResourceBinary`：职责与用法见下列公开成员。

#### `ResourceBinary::Serialize`（方法）

```cpp
static bool Serialize(const ResourceBundle& bundle, Collections::List<UInt8>& bytes)
```

把资源包序列化为内存字节流，culture 与键按字典序输出以保证结果确定。

- 参数 `bundle`：待序列化的资源包。
- 参数 `bytes`：输出字节流；调用前先清空。
- 返回：长度字段未溢出时返回 true。
#### `ResourceBinary::Deserialize`（方法）

```cpp
static bool Deserialize(const UInt8* data, SizeType size, ResourceBundle& out, String& error)
```

从字节流还原资源包；任何字段越界、损坏或多余尾部都会给出具体 error。

- 参数 `data`：字节流起始地址。
- 参数 `size`：字节流长度。
- 参数 `out`：成功时写入还原出的资源包，失败时保持不变。
- 参数 `error`：失败原因。
- 返回：校验通过返回 true。
#### `ResourceBinary::Write`（方法）

```cpp
static bool Write(const ResourceBundle& bundle, const String& filePath, String& error)
```

序列化后写入文件；序列化或写盘失败时返回 false 并写入 error。

#### `ResourceBinary::Read`（方法）

```cpp
static bool Read(const String& filePath, ResourceBundle& out, String& error)
```

读取文件并反序列化；读盘失败或内容损坏时返回 false 并写入 error。

#### `ResourceFallbackChain`（类型）

```cpp
class ResourceFallbackChain final {
```

类型 `ResourceFallbackChain`：职责与用法见下列公开成员。

#### `ResourceFallbackChain::Build`（方法）

```cpp
static Collections::List<String> Build(const String& culture)
```

无需构造 CultureInfoLite 即可生成与其实例方法同语义的回退链。

## ASL/Resources/ResourceKeyPerfKernels.h

#### `ResourceKeyPerfKernels`（类型）

```cpp
class ResourceKeyPerfKernels final {
```

资源键哈希与扫描内核。

#### `ResourceKeyPerfKernels::ResourceKeyPerfKernels`（方法）

```cpp
ResourceKeyPerfKernels()
```

静态类，禁止实例化。

#### `ResourceKeyPerfKernels::ResourceKeyPerfKernelsHash64`（方法）

```cpp
static UInt64 ResourceKeyPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `ResourceKeyPerfKernels::ResourceKeyPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType ResourceKeyPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `ResourceKeyPerfKernels::ResourceKeyPerfKernelsCountByte`（方法）

```cpp
static SizeType ResourceKeyPerfKernelsCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计缓冲区中目标字节出现次数（AVX2 32 字节比较 + SWAR 兜底，无分支）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `target`：目标字节。
- 返回：目标字节出现次数。
## ASL/Resources/ResourceManager.h

#### `ResourceSet`（类型）

```cpp
class ResourceSet {
```

类型 `ResourceSet`：职责与用法见下列公开成员。

#### `ResourceSet::ResourceSet`（方法）

```cpp
ResourceSet()
```

提供 `ResourceSet` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ResourceSet::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ResourceSet::Add`（方法）

```cpp
void Add(const String& name, const String& value)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceSet::TryGetValue`（方法）

```cpp
bool TryGetValue(const String& name, String& value) const
```

尝试完成 `TryGetValue` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `name`：名称标识。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `ResourceSet::GetString`（方法）

```cpp
String GetString(const String& name, const String& fallback = String()) const
```

获取 `GetString` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 参数 `fallback`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ResourceSet::Contains`（方法）

```cpp
bool Contains(const String& name) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ResourceSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceSet::Entries`（方法）

```cpp
const Collections::Dictionary<String, String>& Entries() const noexcept
```

提供 `Entries` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager`（类型）

```cpp
class ResourceManager {
```

类型 `ResourceManager`：职责与用法见下列公开成员。

#### `ResourceManager::ResourceManager`（方法）

```cpp
explicit ResourceManager(const String& name) : baseName(name)
```

提供 `ResourceManager` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager::BaseName`（方法）

```cpp
const String& BaseName() const noexcept
```

提供 `BaseName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager::SetFallbackValue`（方法）

```cpp
void SetFallbackValue(const String& value)
```

查不到时返回的兜底值（默认空串）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager::AddResourceSet`（方法）

```cpp
void AddResourceSet(const String& culture, ResourceSet set)
```

载入某个 culture 的资源集（同名 culture 会被覆盖）

- 参数 `culture`：其类型与用途由方法签名决定。
- 参数 `set`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager::HasCulture`（方法）

```cpp
bool HasCulture(const String& culture) const
```

判断当前对象是否具有 `HasCulture` 描述的特征或成员。

- 参数 `culture`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ResourceManager::CultureCount`（方法）

```cpp
SizeType CultureCount() const noexcept
```

提供 `CultureCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager::TryGetString`（方法）

```cpp
bool TryGetString(const String& name, const String& culture, String& value) const
```

按 zh-CN → zh → 不变文化 的顺序查找

- 参数 `name`：名称标识。
- 参数 `culture`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager::GetString`（方法）

```cpp
String GetString(const String& name) const
```

获取 `GetString` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ResourceManager::GetString`（方法）

```cpp
String GetString(const String& name, const String& culture) const
```

获取 `GetString` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 参数 `culture`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ResourceManager::GetRequiredString`（方法）

```cpp
String GetRequiredString(const String& name, const String& culture = String()) const
```

取不到就抛 MissingManifestResourceException 语义的异常

- 参数 `name`：名称标识。
- 参数 `culture`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ResourceManager::Clear`（方法）

```cpp
void Clear() noexcept
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ResourceManager::FromJson`（方法）

```cpp
static ResourceManager FromJson(const String& jsonText, const String& name = String("resources"))
```

函数 `FromJson`：按参数完成对应操作。

- 参数 `jsonText`：输入参数 `jsonText`。
- 参数 `name`：输入参数 `name`。
- 返回：操作结果。