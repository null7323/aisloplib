# ASL API 参考 · Configuration

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 13 |
| 类型 / 别名 | 39 |
| 方法 / 函数 | 206 |
| 字段 | 28 |
| 枚举值 | 20 |
| 符号总数 | 293 |
| 已文档化 | 293 |

## 头文件

- `ASL/Configuration/BoolParseLite.h`
- `ASL/Configuration/ConfigKeyPerfKernels.h`
- `ASL/Configuration/Configuration.h`
- `ASL/Configuration/ConfigurationBuilder.h`
- `ASL/Configuration/ConfigurationManager.h`
- `ASL/Configuration/EnvFlag.h`
- `ASL/Configuration/FeatureToggle.h`
- `ASL/Configuration/KeyValueLine.h`
- `ASL/Configuration/PolicyEvaluator.h`
- `ASL/Configuration/SectionJoin.h`
- `Extension/Configuration/ConfigProfile.h`
- `Extension/Configuration/EnvFile.h`
- `Extension/Configuration/FeatureFlags.h`

## ASL/Configuration/BoolParseLite.h

#### `BoolParseLite`（类型）

```cpp
class BoolParseLite final {
```

布尔文本解析。

#### `BoolParseLite::BoolParseLite`（方法）

```cpp
BoolParseLite()
```

静态类，禁止实例化。

#### `BoolParseLite::Parse`（方法）

```cpp
static bool Parse(StringView text, bool& output) noexcept
```

解析常见布尔文本（1/0、true/false、yes/no、on/off，大小写不敏感）。

- 参数 `text`：输入文本。
- 参数 `output`：输出布尔值。
- 返回：解析成功返回 true。
#### `BoolParseLite::Enabled`（方法）

```cpp
static bool Enabled(StringView text) noexcept
```

解析布尔文本，非法按 false 处理。

- 参数 `text`：输入文本。
- 返回：开关是否启用。
#### `BoolParseLite::Disabled`（方法）

```cpp
static bool Disabled(StringView text) noexcept
```

判定文本是否显式表示关闭。

- 参数 `text`：输入文本。
- 返回：显式关闭返回 true。
#### `BoolParseLite::TrimKey`（方法）

```cpp
static StringView TrimKey(StringView text) noexcept
```

去掉等号前的键名两侧空白。

- 参数 `text`：输入文本。
- 返回：键名视图。
## ASL/Configuration/ConfigKeyPerfKernels.h

#### `ConfigKeyPerfKernels`（类型）

```cpp
class ConfigKeyPerfKernels final {
```

配置键哈希与值解析内核。

#### `ConfigKeyPerfKernels::ConfigKeyPerfKernels`（方法）

```cpp
ConfigKeyPerfKernels()
```

静态类，禁止实例化。

#### `ConfigKeyPerfKernels::ConfigKeyPerfKernelsHash64`（方法）

```cpp
static UInt64 ConfigKeyPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `ConfigKeyPerfKernels::ConfigKeyPerfKernelsParseUInt32`（方法）

```cpp
static bool ConfigKeyPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `ConfigKeyPerfKernels::ConfigKeyPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType ConfigKeyPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
## ASL/Configuration/Configuration.h

#### `EnvExpand`（类型）

```cpp
class EnvExpand final {
```

环境变量占位符展开工具。

#### `EnvExpand::EnvExpand`（方法）

```cpp
EnvExpand()
```

静态类，禁止实例化。

#### `EnvExpand::IsValidName`（方法）

```cpp
static bool IsValidName(StringView name) noexcept
```

判断名称是否由字母/下划线开头且仅含字母数字下划线。

- 参数 `name`：变量名。
- 返回：合法返回 true；空串或含非法字符返回 false。
#### `EnvExpand::Expand`（方法）

```cpp
static SizeType Expand(StringView text, TResolver resolve, String& output)
```

使用回调解析变量并展开文本。

- 参数 `text`：含占位符的文本。
- 参数 `resolve`：变量解析回调；未知变量返回空视图表示展开为空。
- 参数 `output`：输出字符串，先清空后写入。
- 类型参数 `TResolver`：可调用类型，接收变量名 StringView 并返回 StringView 替换值。
- 返回：输出字节数。
#### `EnvExpand::ExpandTable`（方法）

```cpp
static SizeType ExpandTable(StringView text, const StringView* names, const StringView* values, SizeType count, String& output)
```

使用名称/值表展开文本（同名取第一次出现）。

- 参数 `text`：含占位符的文本。
- 参数 `names`：变量名数组。
- 参数 `values`：变量值数组，与 names 等长。
- 参数 `count`：表项个数。
- 参数 `output`：输出字符串，先清空后写入。
- 返回：输出字节数。
#### `IniScan`（类型）

```cpp
class IniScan final {
```

INI 文件解析器与条目查询工具。

#### `IniScan::Entry`（类型）

```cpp
struct Entry {
```

解析出的一条键值配置项。

#### `IniScan::Entry::Section`（字段）

```cpp
String Section
```

所属节名（全局节为空串）。

#### `IniScan::Entry::Key`（字段）

```cpp
String Key
```

键名（已去除两端空白）。

#### `IniScan::Entry::Value`（字段）

```cpp
String Value
```

值文本（已去除两端空白，保留内部内容）。

#### `IniScan::Entry::Line`（字段）

```cpp
SizeType Line
```

物理行号（从 1 开始，含注释与空行）。

#### `IniScan::IniScan`（方法）

```cpp
IniScan()
```

静态类，禁止实例化。

#### `IniScan::Parse`（方法）

```cpp
static bool Parse(StringView text, Collections::List<Entry>& output, String* error = nullptr)
```

解析 INI 文本为条目列表。

- 参数 `text`：INI 文本。
- 参数 `output`：成功时覆盖写入条目；失败保持不变。
- 参数 `error`：可选：失败时写入含行号的错误说明。
- 返回：全部行合法返回 true；空节名、未闭合节头或缺少等号返回 false。
#### `IniScan::TryGet`（方法）

```cpp
static bool TryGet(const Collections::List<Entry>& entries, StringView section, StringView key, String& value)
```

按节名与键名查询首个匹配值。

- 参数 `entries`：已解析条目列表。
- 参数 `section`：节名，全局节传空视图。
- 参数 `key`：键名（区分大小写精确匹配）。
- 参数 `value`：命中时写入值副本，未命中保持不变。
- 返回：找到返回 true。
#### `SettingMerge`（类型）

```cpp
class SettingMerge final {
```

有序配置键值表的查询与分层合并工具。

#### `SettingMerge::SettingMerge`（方法）

```cpp
SettingMerge()
```

静态类，禁止实例化。

#### `SettingMerge::Lookup`（方法）

```cpp
static bool Lookup(const StringView* keys, const UInt64* values, SizeType count, StringView key, UInt64& value) noexcept
```

在升序配置表中二分查找键。

- 参数 `keys`：升序键数组。
- 参数 `values`：值数组。
- 参数 `count`：条目数。
- 参数 `key`：目标键。
- 参数 `value`：成功时写入值。
- 返回：找到返回 true。
#### `SettingMerge::Merge`（方法）

```cpp
static SizeType Merge( const StringView* baseKeys, const UInt64* baseValues, SizeType baseCount, const StringView* overrideKeys, const UInt64* overrideValues, SizeType overrideCount, StringView* outKeys, UInt64* outValues, SizeType capacity) noexcept
```

合并默认层与覆盖层（覆盖层优先）。

- 参数 `baseKeys`：默认层升序键数组。
- 参数 `baseValues`：默认层值数组。
- 参数 `baseCount`：默认层条目数。
- 参数 `overrideKeys`：覆盖层升序键数组。
- 参数 `overrideValues`：覆盖层值数组。
- 参数 `overrideCount`：覆盖层条目数。
- 参数 `outKeys`：输出升序键数组。
- 参数 `outValues`：输出值数组。
- 参数 `capacity`：输出容量。
- 返回：实际写出条目数；参数非法返回 0。
#### `SettingMerge::CountOverrides`（方法）

```cpp
static SizeType CountOverrides( const StringView* baseKeys, const UInt64* baseValues, SizeType baseCount, const StringView* overrideKeys, const UInt64* overrideValues, SizeType overrideCount) noexcept
```

统计覆盖层带来的新增或值变更项数。

- 参数 `baseKeys`：默认层升序键数组。
- 参数 `baseValues`：默认层值数组。
- 参数 `baseCount`：默认层条目数。
- 参数 `overrideKeys`：覆盖层升序键数组。
- 参数 `overrideValues`：覆盖层值数组。
- 参数 `overrideCount`：覆盖层条目数。
- 返回：新增或改写的配置项数。
## ASL/Configuration/ConfigurationBuilder.h

#### `NormalizeKey`（方法）

```cpp
inline String NormalizeKey(const String& key)
```

把配置键规范化为内部保存形式：去掉首尾空白并转为小写。

- 参数 `key`：调用方给出的键，允许混合大小写。
- 返回：可用于字典查找的小写键；输入为空时返回空串。
#### `IndexText`（方法）

```cpp
inline String IndexText(SizeType index)
```

把无符号序号转成十进制文本，供数组下标扁平化使用。

- 参数 `index`：数组元素的零基下标。
- 返回：十进制数字串。
#### `ScalarText`（方法）

```cpp
inline String ScalarText(const Serialization::JsonValue& value)
```

把 JSON 叶子值转成配置文本。

- 参数 `value`：已解析的 JSON 值，调用方保证它不是对象或数组。
- 返回：字符串原样返回，布尔为 true/false，数字用最短往返表示，null 为空串。
#### `JoinKey`（方法）

```cpp
inline String JoinKey(const String& prefix, const String& segment)
```

把两段路径拼成层级键。

- 参数 `prefix`：已有的父路径，可为空。
- 参数 `segment`：追加的子路径，可为空。
- 返回：prefix 非空时为 "prefix:segment"，否则为 segment。
#### `IConfigurationProvider`（类型）

```cpp
class IConfigurationProvider {
```

只读取值的配置源；键比较大小写不敏感，层级用冒号分隔。

#### `IConfigurationProvider::~IConfigurationProvider`（方法）

```cpp
virtual ~IConfigurationProvider()
```

虚析构保证经基类指针删除具体 provider 时资源被正确释放。

#### `IConfigurationProvider::TryGet`（方法）

```cpp
virtual bool TryGet(const String& key, String& out) const
```

按大小写不敏感的键查找值。

- 参数 `key`：完整层级键，如 "Logging:Level"。
- 参数 `out`：命中时写入对应值的输出参数。
- 返回：找到键返回 true，否则返回 false 且不修改 out。
#### `IConfigurationProvider::Keys`（方法）

```cpp
virtual Collections::List<String> Keys() const
```

列出本 provider 当前持有的全部键。

- 返回：键列表；顺序由具体 provider 决定，不保证已排序。
#### `IRefreshableConfigurationProvider`（类型）

```cpp
class IRefreshableConfigurationProvider {
```

可选接口：实现者能被 ConfigurationRoot::Reload 触发重新读取。

- 说明：没有重新读取概念的 provider（如内存源）不应实现本接口。
#### `IRefreshableConfigurationProvider::~IRefreshableConfigurationProvider`（方法）

```cpp
virtual ~IRefreshableConfigurationProvider()
```

虚析构保证经本接口指针删除对象时行为正确。

#### `IRefreshableConfigurationProvider::Refresh`（方法）

```cpp
virtual void Refresh()
```

用构造或上次加载时保存的输入重新填充数据。

- 说明：重新读取失败时保留原有数据，避免配置瞬间清空。
#### `InMemoryConfigurationProvider`（类型）

```cpp
class InMemoryConfigurationProvider final : public IConfigurationProvider {
```

用字典保存配置的内存源，键在写入时统一转小写。

#### `InMemoryConfigurationProvider::InMemoryConfigurationProvider`（方法）

```cpp
InMemoryConfigurationProvider()
```

构造空的内存源。

#### `InMemoryConfigurationProvider::InMemoryConfigurationProvider`（方法）

```cpp
explicit InMemoryConfigurationProvider( const Collections::Dictionary<String, String>& initial)
```

用已有键值字典初始化内存源。

- 参数 `initial`：初始条目；若多个键仅大小写不同，后遍历到的覆盖先前的。
#### `InMemoryConfigurationProvider::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

写入或覆盖一个键值对。

- 参数 `key`：完整层级键；空白键被忽略。
- 参数 `value`：要保存的值，按原样保留。
#### `InMemoryConfigurationProvider::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& out) const override
```

按大小写不敏感的键查找值。

- 参数 `key`：完整层级键。
- 参数 `out`：命中时写入对应值。
- 返回：找到返回 true，否则返回 false。
#### `InMemoryConfigurationProvider::Keys`（方法）

```cpp
Collections::List<String> Keys() const override
```

列出当前持有的全部小写键。

- 返回：键列表，顺序取决于内部字典。
#### `InMemoryConfigurationProvider::Remove`（方法）

```cpp
void Remove(const String& key)
```

删除一个键；键不存在时不产生任何效果。

- 参数 `key`：待删除的完整层级键，大小写不敏感。
#### `EnvironmentVariablesProvider`（类型）

```cpp
class EnvironmentVariablesProvider final : public IConfigurationProvider, public IRefreshableConfigurationProvider {
```

读取进程环境变量的源；双下划线映射为层级冒号。

#### `EnvironmentVariablesProvider::Refresh`（方法）

```cpp
void Refresh() override
```

重新从进程环境读取；使用上一次 Load 的前缀。

- 说明：未成功加载过时保持现有数据不变。
#### `EnvironmentVariablesProvider::Load`（方法）

```cpp
bool Load(const String& prefix = String())
```

枚举环境变量并映射到配置键；每次调用会清空旧数据。

- 参数 `prefix`：只接收以该前缀加双下划线开头的变量，如 "ASL" 匹配 "ASL__A__B"； 前缀末尾的下划线会被忽略。传空串时读入全部环境变量。
- 返回：成功枚举到环境块返回 true；平台 API 失败返回 false。
#### `EnvironmentVariablesProvider::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& out) const override
```

按大小写不敏感的键查找值。

- 参数 `key`：完整层级键。
- 参数 `out`：命中时写入对应值。
- 返回：找到返回 true，否则返回 false。
#### `EnvironmentVariablesProvider::Keys`（方法）

```cpp
Collections::List<String> Keys() const override
```

列出当前持有的全部配置键。

- 返回：键列表，顺序取决于枚举顺序。
#### `CommandLineConfigurationProvider`（类型）

```cpp
class CommandLineConfigurationProvider final : public IConfigurationProvider, public IRefreshableConfigurationProvider {
```

解析命令行选项的源，支持多种前缀写法。

- 说明：支持 --key=value、--key value、/key:value 与单独的 --key（值为 true）。 --key 后的下一个参数仅在它不以 -- 或 / 开头时才被当作值； 重复键由最后出现的选项覆盖。其他参数一律忽略。
#### `CommandLineConfigurationProvider::Parse`（方法）

```cpp
bool Parse(const Collections::List<String>& args)
```

解析一组命令行参数并替换现有数据。

- 参数 `args`：参数列表，可包含程序名等非选项参数。
- 返回：解析入口总是返回 true；没有可识别选项时得到空配置。
#### `CommandLineConfigurationProvider::Refresh`（方法）

```cpp
void Refresh() override
```

用上一次 Parse 的参数重新解析。

#### `CommandLineConfigurationProvider::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& out) const override
```

按大小写不敏感的键查找值。

- 参数 `key`：完整层级键。
- 参数 `out`：命中时写入对应值。
- 返回：找到返回 true，否则返回 false。
#### `CommandLineConfigurationProvider::Keys`（方法）

```cpp
Collections::List<String> Keys() const override
```

列出当前持有的全部配置键。

- 返回：键列表，顺序与命令行出现顺序一致。
#### `JsonConfigurationProvider`（类型）

```cpp
class JsonConfigurationProvider final : public IConfigurationProvider, public IRefreshableConfigurationProvider {
```

把嵌套 JSON 展开成层级配置键的源。

#### `JsonConfigurationProvider::Load`（方法）

```cpp
static bool Load(const String& jsonText, JsonConfigurationProvider& out, String& error)
```

解析 JSON 文本并把对象与数组递归展开为扁平键。

- 参数 `jsonText`：待解析的 JSON 文本，根节点须为对象。
- 参数 `out`：成功时写入展开结果，失败时保持原样。
- 参数 `error`：成功时写为空串，失败时写入含偏移量的错误描述。
- 返回：解析并展开成功返回 true；语法错误或根节点不是对象返回 false。
#### `JsonConfigurationProvider::Refresh`（方法）

```cpp
void Refresh() override
```

用上一次成功加载的 JSON 文本重新展开。

- 说明：未成功加载过时保持现有数据不变。
#### `JsonConfigurationProvider::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& out) const override
```

按大小写不敏感的键查找值。

- 参数 `key`：完整层级键。
- 参数 `out`：命中时写入对应值。
- 返回：找到返回 true，否则返回 false。
#### `JsonConfigurationProvider::Keys`（方法）

```cpp
Collections::List<String> Keys() const override
```

列出当前持有的全部配置键。

- 返回：键列表，顺序取决于 JSON 成员顺序。
#### `GetString`（方法）

```cpp
String GetString(const String& relativeKey, const String& fallback = String()) const
```

用相对键在所属节内查找值，找不到时返回给定默认值。

- 参数 `relativeKey`：相对于本节前缀的键，不带节前缀。
- 参数 `fallback`：键不存在时返回的默认值。
- 返回：命中的配置值或 fallback。
#### `Keys`（方法）

```cpp
Collections::List<String> Keys() const
```

列出本节下所有键，已剥离节前缀并保持排序去重。

- 返回：相对键列表；本节没有键时返回空列表。
#### `ConfigurationRoot`（字段）

```cpp
friend class ConfigurationRoot
```

字段 `ConfigurationRoot`：保存所属类型的状态。

#### `ConfigurationView`（方法）

```cpp
ConfigurationView(const ConfigurationRoot* owner, String sectionPrefix) : root(owner) , prefix(std::move(sectionPrefix))
```

用所属 root 与已规范化的节前缀构造视图。

- 参数 `owner`：提供数据的 root，不得为空。
- 参数 `sectionPrefix`：已转小写的节前缀。
#### `root`（字段）

```cpp
const ConfigurationRoot* root
```

提供数据的配置根节点，仅作观察。

#### `prefix`（字段）

```cpp
String prefix
```

本节对应的小写前缀。

#### `ConfigurationRoot`（类型）

```cpp
class ConfigurationRoot final {
```

按加入顺序叠加多个配置源的只读视图。

- 说明：后加入的 provider 优先级更高；默认不接管外部 provider 的所有权， 调用方必须保证外部 provider 的生命周期长于本对象。 析构时只释放通过 owns 参数移交或由 builder 转移而来的 provider。
#### `ConfigurationRoot::ConfigurationRoot`（方法）

```cpp
ConfigurationRoot()
```

构造不含任何配置源的空 root。

#### `ConfigurationRoot::~ConfigurationRoot`（方法）

```cpp
~ConfigurationRoot()
```

析构时释放被本对象拥有的配置源。

#### `ConfigurationRoot::ConfigurationRoot`（方法）

```cpp
ConfigurationRoot(const ConfigurationRoot&)
```

构造 `ConfigurationRoot`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ConfigurationRoot&`。
#### `ConfigurationRoot::operator`（方法）

```cpp
ConfigurationRoot& operator=(const ConfigurationRoot&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ConfigurationRoot&`。
- 返回：操作结果。
#### `ConfigurationRoot::ConfigurationRoot`（方法）

```cpp
ConfigurationRoot(ConfigurationRoot&& other) noexcept
```

移动构造，把配置源所有权转移到新对象。

- 参数 `other`：源对象，移动后不再持有配置源。
#### `ConfigurationRoot::operator`（方法）

```cpp
ConfigurationRoot& operator=(ConfigurationRoot&& other) noexcept
```

移动赋值，先释放本对象已有的配置源再接管源对象的内容。

- 参数 `other`：源对象，移动后不再持有配置源。
- 返回：本对象的引用。
#### `ConfigurationRoot::AddProvider`（方法）

```cpp
void AddProvider(IConfigurationProvider* provider, bool owns = false)
```

追加一个配置源；后加入者在查询时优先。

- 参数 `provider`：配置源指针，不可为空。
- 参数 `owns`：为 true 时本对象负责在析构时释放该 provider； 默认 false，适用于栈上或由其他对象持有的外部 provider。
#### `ConfigurationRoot::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& out) const
```

按从高到低的优先级查找键。

- 参数 `key`：完整层级键，大小写不敏感。
- 参数 `out`：命中时写入值。
- 返回：任一 provider 命中即返回 true；全部未命中返回 false。
#### `ConfigurationRoot::GetString`（方法）

```cpp
String GetString(const String& key, const String& fallback = String()) const
```

读取字符串值。

- 参数 `key`：完整层级键，大小写不敏感。
- 参数 `fallback`：键不存在时返回的默认值。
- 返回：命中的配置值或 fallback。
#### `ConfigurationRoot::GetBool`（方法）

```cpp
bool GetBool(const String& key, bool fallback = false) const
```

读取布尔值，识别 1/0 与 true/false（大小写不敏感）。

- 参数 `key`：完整层级键。
- 参数 `fallback`：键缺失或文本无法解析时返回的默认值。
- 返回：解析得到的布尔值或 fallback。
#### `ConfigurationRoot::GetInt64`（方法）

```cpp
Int64 GetInt64(const String& key, Int64 fallback = 0) const
```

读取 64 位整数，仅接受十进制整串。

- 参数 `key`：完整层级键。
- 参数 `fallback`：键缺失、溢出或文本无法解析时返回的默认值。
- 返回：解析得到的整数或 fallback。
#### `ConfigurationRoot::GetDouble`（方法）

```cpp
double GetDouble(const String& key, double fallback = 0.0) const
```

读取双精度浮点数，小数点按不变文化的点号解释。

- 参数 `key`：完整层级键。
- 参数 `fallback`：键缺失或文本无法解析时返回的默认值。
- 返回：解析得到的浮点数或 fallback。
#### `ConfigurationRoot::Keys`（方法）

```cpp
Collections::List<String> Keys() const
```

汇总所有 provider 的键，去重并按字典序升序排列。

- 返回：去重排序后的键列表。
#### `ConfigurationRoot::GetSection`（方法）

```cpp
ConfigurationView GetSection(const String& prefix) const
```

取得某个层级前缀的只读视图。

- 参数 `prefix`：节前缀，大小写不敏感；空串表示整棵配置树。
- 返回：绑定到本 root 的视图；调用方须保证视图不比本 root 活得更久。
#### `ConfigurationRoot::Reload`（方法）

```cpp
void Reload()
```

通知所有支持刷新的 provider 重新读取其原始输入。

- 说明：未实现 IRefreshableConfigurationProvider 的源保持不变；刷新失败保留旧值。
#### `GetString`（方法）

```cpp
inline String ConfigurationView::GetString(const String& relativeKey, const String& fallback) const
```

函数 `GetString`：按参数完成对应操作。

- 参数 `relativeKey`：输入参数 `relativeKey`。
- 参数 `fallback`：输入参数 `fallback`。
- 返回：操作结果。
#### `Keys`（方法）

```cpp
inline Collections::List<String> ConfigurationView::Keys() const
```

函数 `Keys`：按参数完成对应操作。

- 返回：操作结果。
#### `GetSection`（方法）

```cpp
inline ConfigurationView ConfigurationRoot::GetSection(const String& prefix) const
```

函数 `GetSection`：按参数完成对应操作。

- 参数 `prefix`：输入参数 `prefix`。
- 返回：操作结果。
#### `ConfigurationBuilder`（类型）

```cpp
class ConfigurationBuilder final {
```

按顺序组装配置源，并把所有权一次性移交给 Build 返回的 root。

#### `ConfigurationBuilder::ConfigurationBuilder`（方法）

```cpp
ConfigurationBuilder()
```

构造不含配置源的 builder。

#### `ConfigurationBuilder::ConfigurationBuilder`（方法）

```cpp
ConfigurationBuilder(const ConfigurationBuilder&)
```

构造 `ConfigurationBuilder`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ConfigurationBuilder&`。
#### `ConfigurationBuilder::operator`（方法）

```cpp
ConfigurationBuilder& operator=(const ConfigurationBuilder&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ConfigurationBuilder&`。
- 返回：操作结果。
#### `ConfigurationBuilder::ConfigurationBuilder`（方法）

```cpp
ConfigurationBuilder(ConfigurationBuilder&& other) noexcept
```

移动构造，把尚未移交的配置源转移到新 builder。

- 参数 `other`：源 builder，移动后不再持有配置源。
#### `ConfigurationBuilder::operator`（方法）

```cpp
ConfigurationBuilder& operator=(ConfigurationBuilder&& other) noexcept
```

移动赋值，接管源 builder 尚未移交的配置源。

- 参数 `other`：源 builder，移动后不再持有配置源。
- 返回：本对象的引用。
#### `ConfigurationBuilder::AddInMemory`（方法）

```cpp
ConfigurationBuilder& AddInMemory()
```

加入一个空的内存源，可用返回前的引用继续写入——如需写入请改用 provider 指针。

- 返回：本 builder 的引用，支持链式调用。
#### `ConfigurationBuilder::AddEnvironmentVariables`（方法）

```cpp
ConfigurationBuilder& AddEnvironmentVariables(const String& prefix = String())
```

加入环境变量源并立即加载。

- 参数 `prefix`：要剥离的环境变量前缀，如 "ASL"；空串读入全部变量。
- 返回：本 builder 的引用；加载失败时该源为空。
#### `ConfigurationBuilder::AddCommandLine`（方法）

```cpp
ConfigurationBuilder& AddCommandLine(const Collections::List<String>& args)
```

加入命令行源并立即解析参数。

- 参数 `args`：命令行参数列表。
- 返回：本 builder 的引用，支持链式调用。
#### `ConfigurationBuilder::AddJson`（方法）

```cpp
ConfigurationBuilder& AddJson(const String& jsonText, String& error)
```

加入 JSON 源并立即展开；解析失败时不加入任何源。

- 参数 `jsonText`：待解析的 JSON 文本。
- 参数 `error`：成功时写为空串，失败时写入错误描述。
- 返回：本 builder 的引用；调用方可检查 error 判断是否加入成功。
#### `ConfigurationBuilder::Build`（方法）

```cpp
ConfigurationRoot Build()
```

交出全部配置源的所有权并构造 root；builder 随后变为空。

- 返回：拥有全部已加入配置源的 root；重复调用只会得到空 root。
#### `ConfigurationBuilder::ProviderCount`（方法）

```cpp
SizeType ProviderCount() const noexcept
```

返回尚未移交的配置源数量。

- 返回：已加入但尚未被 Build 取走的配置源个数。
#### `ConfigurationChangeToken`（类型）

```cpp
class ConfigurationChangeToken final {
```

一次性变更通知令牌：首次触发后回调只执行一次，之后不再触发。

- 说明：回调按注册顺序调用；RaiseChanged 之前注册的回调在首次触发时执行， 之后的回调不再执行（可在注册前先检查 HasChanged）。回调抛出的异常不会传播。
#### `ConfigurationChangeToken::RaiseChanged`（方法）

```cpp
void RaiseChanged()
```

首次触发所有已注册回调并把状态置为已变更；重复调用无效。

#### `ConfigurationChangeToken::HasChanged`（方法）

```cpp
bool HasChanged() const noexcept
```

判断令牌是否已经触发过。

- 返回：触发过返回 true，否则返回 false。
#### `ConfigurationChangeToken::AddCallback`（方法）

```cpp
void AddCallback(Delegate<void()> callback)
```

注册一个无参回调。

- 参数 `callback`：要注册的委托，可为空委托（触发时跳过）。
- 说明：令牌已触发后注册不会被调用。
## ASL/Configuration/ConfigurationManager.h

#### `ConfigurationErrorsException`（类型）

```cpp
class ConfigurationErrorsException : public Runtime::SystemException {
```

类型 `ConfigurationErrorsException`：职责与用法见下列公开成员。

#### `ConfigurationErrorsException::ConfigurationErrorsException`（方法）

```cpp
ConfigurationErrorsException() noexcept : Runtime::SystemException(String("Configuration error"))
```

提供 `ConfigurationErrorsException` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationErrorsException::ConfigurationErrorsException`（方法）

```cpp
explicit ConfigurationErrorsException(String text) noexcept : Runtime::SystemException(std::move(text))
```

提供 `ConfigurationErrorsException` 相关的功能；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppSettingsSection`（类型）

```cpp
class AppSettingsSection {
```

类型 `AppSettingsSection`：职责与用法见下列公开成员。

#### `AppSettingsSection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `AppSettingsSection::Get`（方法）

```cpp
String Get(const String& key) const
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `AppSettingsSection::operator`（方法）

```cpp
String operator[](const String& key) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `key`：输入参数 `key`。
- 返回：操作结果。
#### `AppSettingsSection::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

设置 `Set` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppSettingsSection::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `AppSettingsSection::Keys`（方法）

```cpp
Collections::List<String> Keys() const
```

提供 `Keys` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppSettingsSection::Remove`（方法）

```cpp
void Remove(const String& key)
```

移除 `Remove` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `AppSettingsSection::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettings`（类型）

```cpp
class ConnectionStringSettings {
```

类型 `ConnectionStringSettings`：职责与用法见下列公开成员。

#### `ConnectionStringSettings::ConnectionStringSettings`（方法）

```cpp
ConnectionStringSettings()
```

提供 `ConnectionStringSettings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettings::ConnectionStringSettings`（方法）

```cpp
ConnectionStringSettings(String settingsName, String settingsConnectionString, String settingsProviderName = String()) : name(std::move(settingsName)) , connectionString(std::move(settingsConnectionString)) , providerName(std::move(settingsProviderName))
```

构造 `ConnectionStringSettings`：按参数初始化实例。

- 参数 `settingsName`：输入参数 `settingsName`。
- 参数 `settingsConnectionString`：输入参数 `settingsConnectionString`。
- 参数 `settingsProviderName`：输入参数 `settingsProviderName`。
#### `ConnectionStringSettings::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettings::ConnectionString`（方法）

```cpp
const String& ConnectionString() const noexcept
```

提供 `ConnectionString` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettings::ProviderName`（方法）

```cpp
const String& ProviderName() const noexcept
```

提供 `ProviderName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettings::SetConnectionString`（方法）

```cpp
void SetConnectionString(const String& value)
```

设置 `SetConnectionString` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettings::SetProviderName`（方法）

```cpp
void SetProviderName(const String& value)
```

设置 `SetProviderName` 对应的值；校验与副作用见实现。

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettingsCollection`（类型）

```cpp
class ConnectionStringSettingsCollection {
```

类型 `ConnectionStringSettingsCollection`：职责与用法见下列公开成员。

#### `ConnectionStringSettingsCollection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ConnectionStringSettingsCollection::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

判断 `IsEmpty` 描述的条件是否成立。

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConnectionStringSettingsCollection::Add`（方法）

```cpp
void Add(const ConnectionStringSettings& settings)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `settings`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettingsCollection::operator`（方法）

```cpp
ConnectionStringSettings operator[](SizeType index) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `index`：输入参数 `index`。
- 返回：操作结果。
#### `ConnectionStringSettingsCollection::operator`（方法）

```cpp
ConnectionStringSettings operator[](const String& name) const
```

函数 `operator`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `ConnectionStringSettingsCollection::Contains`（方法）

```cpp
bool Contains(const String& name) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `name`：名称标识。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConnectionStringSettingsCollection::Clear`（方法）

```cpp
void Clear()
```

清空当前对象的全部内容并恢复到初始空状态；对象本身仍可继续使用。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConnectionStringSettingsCollection::Items`（方法）

```cpp
const Collections::List<ConnectionStringSettings>& Items() const noexcept
```

提供 `Items` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationSection`（类型）

```cpp
class ConfigurationSection {
```

类型 `ConfigurationSection`：职责与用法见下列公开成员。

#### `ConfigurationSection::ConfigurationSection`（方法）

```cpp
ConfigurationSection()
```

提供 `ConfigurationSection` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationSection::ConfigurationSection`（方法）

```cpp
explicit ConfigurationSection(String sectionName) : name(std::move(sectionName))
```

提供 `ConfigurationSection` 相关的功能；具体语义见实现。

- 参数 `sectionName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationSection::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationSection::Get`（方法）

```cpp
String Get(const String& key) const
```

获取 `Get` 对应的值；只读，不改变对象状态。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ConfigurationSection::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

设置 `Set` 对应的值；校验与副作用见实现。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationSection::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

判断指定元素或键是否存在；比较规则由元素类型的相等语义决定。

- 参数 `key`：用于定位条目的键；比较规则由容器实现决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `ConfigurationSection::Count`（方法）

```cpp
SizeType Count() const noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `ConfigurationSection::Keys`（方法）

```cpp
Collections::List<String> Keys() const
```

提供 `Keys` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration`（类型）

```cpp
class Configuration {
```

类型 `Configuration`：职责与用法见下列公开成员。

#### `Configuration::Configuration`（方法）

```cpp
Configuration()
```

提供 `Configuration` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::AppSettings`（方法）

```cpp
AppSettingsSection& AppSettings() noexcept
```

提供 `AppSettings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::AppSettings`（方法）

```cpp
const AppSettingsSection& AppSettings() const noexcept
```

提供 `AppSettings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::ConnectionStrings`（方法）

```cpp
ConnectionStringSettingsCollection& ConnectionStrings() noexcept
```

提供 `ConnectionStrings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::ConnectionStrings`（方法）

```cpp
const ConnectionStringSettingsCollection& ConnectionStrings() const noexcept
```

提供 `ConnectionStrings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::Sections`（方法）

```cpp
ConfigurationSection& Sections(const String& name)
```

取（必要时创建）自定义节

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::GetSection`（方法）

```cpp
ConfigurationSection* GetSection(const String& name)
```

获取 `GetSection` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Configuration::GetSection`（方法）

```cpp
const ConfigurationSection* GetSection(const String& name) const
```

获取 `GetSection` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `Configuration::FilePath`（方法）

```cpp
const String& FilePath() const noexcept
```

提供 `FilePath` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::LoadFromFile`（方法）

```cpp
static Configuration LoadFromFile(const String& path)
```

执行 `LoadFromFile` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::LoadFromXml`（方法）

```cpp
static Configuration LoadFromXml(const String& xml)
```

执行 `LoadFromXml` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `xml`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::Save`（方法）

```cpp
bool Save(const String& path) const
```

执行 `Save` 描述的读写或生命周期操作；失败条件见返回值说明。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Configuration::ToXml`（方法）

```cpp
String ToXml() const
```

提供 `ToXml` 相关的功能；具体语义见实现。

- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `ConfigurationManager`（类型）

```cpp
class ConfigurationManager {
```

类型 `ConfigurationManager`：职责与用法见下列公开成员。

#### `ConfigurationManager::SetConfigurationFile`（方法）

```cpp
static void SetConfigurationFile(const String& path)
```

设置 `SetConfigurationFile` 对应的值；校验与副作用见实现。

- 参数 `path`：文件或路径字符串。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationManager::ConfigurationFile`（方法）

```cpp
static const String& ConfigurationFile()
```

提供 `ConfigurationFile` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationManager::OpenExeConfiguration`（方法）

```cpp
static Configuration& OpenExeConfiguration()
```

执行 `OpenExeConfiguration` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationManager::AppSettings`（方法）

```cpp
static AppSettingsSection AppSettings()
```

提供 `AppSettings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationManager::ConnectionStrings`（方法）

```cpp
static ConnectionStringSettingsCollection ConnectionStrings()
```

提供 `ConnectionStrings` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ConfigurationManager::GetSection`（方法）

```cpp
static ConfigurationSection* GetSection(const String& name)
```

获取 `GetSection` 对应的值；只读，不改变对象状态。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `ConfigurationManager::Refresh`（方法）

```cpp
static void Refresh()
```

重新从磁盘读取（修改配置文件后调用）

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
## ASL/Configuration/EnvFlag.h

#### `EnvFlag`（类型）

```cpp
class EnvFlag final {
```

环境变量布尔开关。

#### `EnvFlag::EnvFlag`（方法）

```cpp
EnvFlag()
```

静态类，禁止实例化。

#### `EnvFlag::Parse`（方法）

```cpp
static bool Parse(StringView text, bool& output) noexcept
```

解析常见布尔文本（1/0、true/false、yes/no、on/off，大小写不敏感）。

- 参数 `text`：输入文本。
- 参数 `output`：输出布尔值。
- 返回：解析成功返回 true。
#### `EnvFlag::Enabled`（方法）

```cpp
static bool Enabled(StringView text) noexcept
```

解析布尔文本，非法按 false 处理。

- 参数 `text`：输入文本。
- 返回：开关是否启用。
#### `EnvFlag::Disabled`（方法）

```cpp
static bool Disabled(StringView text) noexcept
```

判定文本是否显式表示关闭。

- 参数 `text`：输入文本。
- 返回：显式关闭返回 true。
#### `EnvFlag::TrimKey`（方法）

```cpp
static StringView TrimKey(StringView text) noexcept
```

去掉等号前的键名两侧空白。

- 参数 `text`：输入文本。
- 返回：键名视图。
## ASL/Configuration/FeatureToggle.h

#### `FeatureToggle`（类型）

```cpp
struct FeatureToggle final {
```

一条功能开关的定义。

#### `FeatureToggle::Key`（字段）

```cpp
String Key
```

开关的唯一键；注册与查询都以它为准。

#### `FeatureToggle::Enabled`（字段）

```cpp
bool Enabled = false
```

总开关；为 false 时该开关对所有 subject 关闭。

#### `FeatureToggle::RolloutPercentage`（字段）

```cpp
UInt32 RolloutPercentage
```

放量百分比，取值 0..100；100 表示全量，0 表示不放量。

#### `FeatureToggle::Seed`（字段）

```cpp
Int32 Seed
```

灰度哈希种子，参与确定性分桶。

#### `FeatureToggle::AllowedSubjects`（字段）

```cpp
Collections::List<String> AllowedSubjects
```

subject 白名单；为空表示不限制。

#### `FeatureToggleEvaluator`（类型）

```cpp
class FeatureToggleEvaluator final {
```

功能开关求值器：维护注册表并提供确定性灰度判定。

#### `FeatureToggleEvaluator::Register`（方法）

```cpp
void Register(const FeatureToggle& toggle)
```

注册一条开关；同 Key 重复注册覆盖已有条目。

- 参数 `toggle`：待注册的开关，按其 `Key` 建立索引。
#### `FeatureToggleEvaluator::IsEnabled`（方法）

```cpp
bool IsEnabled(StringView key, StringView subject = StringView()) const
```

判断某个 key 对给定 subject 是否启用。

- 参数 `key`：开关键；未注册返回 false。
- 参数 `subject`：主体标识；白名单与百分比分桶都使用它。
- 返回：启用返回 true，否则返回 false。
#### `FeatureToggleEvaluator::Contains`（方法）

```cpp
bool Contains(StringView key) const noexcept
```

查询某个 key 是否已注册。

- 参数 `key`：开关键。
- 返回：已注册返回 true，否则返回 false。
#### `FeatureToggleEvaluator::Clear`（方法）

```cpp
void Clear() noexcept
```

清空所有已注册开关。

## ASL/Configuration/KeyValueLine.h

#### `KeyValueLine`（类型）

```cpp
class KeyValueLine final {
```

键值行解析。

#### `KeyValueLine::KeyValueLine`（方法）

```cpp
KeyValueLine()
```

静态类，禁止实例化。

#### `KeyValueLine::Split`（方法）

```cpp
static bool Split(StringView line, StringView& key, StringView& value) noexcept
```

按首个等号切分键值行并裁剪两侧空白。

- 参数 `line`：输入行。
- 参数 `key`：输出键名。
- 参数 `value`：输出值。
- 返回：含等号返回 true。
#### `KeyValueLine::Join`（方法）

```cpp
static String Join(StringView key, StringView value) noexcept
```

拼接 key=value 文本。

- 参数 `key`：键名。
- 参数 `value`：值文本。
- 返回：键值行。
#### `KeyValueLine::IsComment`（方法）

```cpp
static bool IsComment(StringView line) noexcept
```

判定行是否为以 # 或 ; 开头的注释（忽略前导空白）。

- 参数 `line`：输入行。
- 返回：注释行返回 true。
#### `KeyValueLine::IsSection`（方法）

```cpp
static bool IsSection(StringView line) noexcept
```

判定行是否为方括号包裹的节名。

- 参数 `line`：输入行。
- 返回：节行返回 true。
## ASL/Configuration/PolicyEvaluator.h

#### `PolicyEffect`（类型）

```cpp
enum class PolicyEffect {
```

策略判定结果。

#### `None`（枚举值）

```cpp
None
```

无匹配规则（不表态）。

#### `Allow`（枚举值）

```cpp
Allow
```

允许。

#### `Deny`（枚举值）

```cpp
Deny
```

拒绝。

#### `PolicyRule`（类型）

```cpp
struct PolicyRule final {
```

一条策略规则。

#### `PolicyRule::Action`（字段）

```cpp
String Action
```

动作字段模式；空串在加入求值器时按 "*" 处理。

#### `PolicyRule::Resource`（字段）

```cpp
String Resource
```

资源字段模式；"*" 匹配任意资源。

#### `PolicyRule::Subject`（字段）

```cpp
String Subject
```

主体字段模式；"*" 匹配任意主体。

#### `PolicyRule::Effect`（字段）

```cpp
PolicyEffect Effect = PolicyEffect::Allow
```

规则的判定效果，默认为 Allow。

#### `PolicyRule::Priority`（字段）

```cpp
Int32 Priority
```

优先级，数值大者优先，默认为 0。

#### `PolicyEvaluator`（类型）

```cpp
class PolicyEvaluator final {
```

策略求值器：维护一组规则，并对给定的 (action, resource, subject) 三元组 按「优先级高者胜、同级 Deny 胜」的规则给出判定。

#### `PolicyEvaluator::AddRule`（方法）

```cpp
void AddRule(const PolicyRule& rule)
```

增加一条规则。若 rule.Action 为空串，则按 "*" 存储（匹配任意动作）。

- 参数 `rule`：待加入的规则（按值拷贝）。
#### `PolicyEvaluator::Evaluate`（方法）

```cpp
PolicyEffect Evaluate(StringView action, StringView resource, StringView subject) const
```

对三元组求值：返回所有命中规则中优先级最高者的效果； 优先级相同则 Deny 胜出；无命中规则返回 PolicyEffect::None。 比较大小写敏感。

- 参数 `action`：待判定的动作。
- 参数 `resource`：待判定的资源。
- 参数 `subject`：待判定的主体。
- 返回：判定结果。
#### `PolicyEvaluator::RuleCount`（方法）

```cpp
SizeType RuleCount() const noexcept
```

返回当前规则数量。

- 返回：规则条数。
#### `PolicyEvaluator::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部规则。

## ASL/Configuration/SectionJoin.h

#### `SectionJoin`（类型）

```cpp
class SectionJoin final {
```

配置节路径拼接。

#### `SectionJoin::SectionJoin`（方法）

```cpp
SectionJoin()
```

静态类，禁止实例化。

#### `SectionJoin::Join`（方法）

```cpp
static String Join(StringView section, StringView key) noexcept
```

把节名与键名拼成 section.key 路径。

- 参数 `section`：节名。
- 参数 `key`：键名。
- 返回：配置路径。
#### `SectionJoin::Parent`（方法）

```cpp
static StringView Parent(StringView path) noexcept
```

取配置路径父节（最后一个点号之前）。

- 参数 `path`：配置路径。
- 返回：父节视图。
#### `SectionJoin::Leaf`（方法）

```cpp
static StringView Leaf(StringView path) noexcept
```

取配置路径最后一段。

- 参数 `path`：配置路径。
- 返回：末段视图。
#### `SectionJoin::Depth`（方法）

```cpp
static SizeType Depth(StringView path) noexcept
```

统计配置路径的点分隔层级（空路径返回 0）。

- 参数 `path`：配置路径。
- 返回：层级数。
## Extension/Configuration/ConfigProfile.h

#### `ConfigLayer`（类型）

```cpp
enum class ConfigLayer : UInt8 {
```

配置来源层，数值越大优先级越高。

#### `Defaults`（枚举值）

```cpp
Defaults = 0
```

代码内置默认值。

#### `File`（枚举值）

```cpp
File = 1
```

配置文件。

#### `Environment`（枚举值）

```cpp
Environment = 2
```

环境变量。

#### `Overrides`（枚举值）

```cpp
Overrides = 3
```

命令行 / 运行时显式覆盖。

#### `ConfigChangeKind`（类型）

```cpp
enum class ConfigChangeKind : UInt8 {
```

配置差异类型。

#### `Added`（枚举值）

```cpp
Added
```

目标新增了键。

#### `Removed`（枚举值）

```cpp
Removed
```

目标移除了键。

#### `Modified`（枚举值）

```cpp
Modified
```

有效值发生变化。

#### `ConfigChange`（类型）

```cpp
struct ConfigChange {
```

一条配置差异。

#### `ConfigChange::Key`（字段）

```cpp
String Key
```

键（已小写规范化）。

#### `ConfigChange::OldValue`（字段）

```cpp
String OldValue
```

当前有效值；Added 时为空。

#### `ConfigChange::NewValue`（字段）

```cpp
String NewValue
```

目标有效值；Removed 时为空。

#### `ConfigChange::Kind`（字段）

```cpp
ConfigChangeKind Kind = ConfigChangeKind::Modified
```

差异类型。

#### `ConfigProfile`（类型）

```cpp
class ConfigProfile final {
```

分层配置表。

#### `ConfigProfile::ConfigProfile`（方法）

```cpp
ConfigProfile()
```

构造空配置表。

#### `ConfigProfile::Set`（方法）

```cpp
bool Set(ConfigLayer layer, const String& key, const String& value)
```

写入一条配置（同层同名键覆盖）。

- 参数 `layer`：来源层。
- 参数 `key`：键。
- 参数 `value`：原始值，可含 ${Key} 占位符。
- 返回：键合法时 true。
#### `ConfigProfile::Remove`（方法）

```cpp
bool Remove(ConfigLayer layer, const String& key)
```

删除某层的一条配置。

- 参数 `layer`：来源层。
- 参数 `key`：键。
- 返回：原本存在时 true。
#### `ConfigProfile::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& value) const
```

读取插值后的有效值。

- 参数 `key`：键。
- 参数 `value`：找到时写入有效值。
- 返回：键存在时 true。
#### `ConfigProfile::Get`（方法）

```cpp
String Get(const String& key, const String& fallback) const
```

读取有效值，不存在时返回默认值。

- 参数 `key`：键。
- 参数 `fallback`：默认值。
- 返回：有效值或默认值。
#### `ConfigProfile::TryGetLayer`（方法）

```cpp
bool TryGetLayer(const String& key, ConfigLayer& layer) const
```

查询某个键的生效来源层。

- 参数 `key`：键。
- 参数 `layer`：生效层。
- 返回：键存在时 true。
#### `ConfigProfile::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

是否包含键。

- 参数 `key`：键。
- 返回：存在时 true。
#### `ConfigProfile::Keys`（方法）

```cpp
Collections::List<String> Keys() const
```

全部键（已小写规范化并按字典序排列）。

- 返回：键列表。
#### `ConfigProfile::Snapshot`（方法）

```cpp
Collections::Dictionary<String, String> Snapshot() const
```

插值后的全量快照。

- 返回：键到有效值的字典。
#### `ConfigProfile::Count`（方法）

```cpp
SizeType Count() const
```

合并后键的数量。

- 返回：去重后的键数量。
#### `ConfigProfile::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部条目（保留插值开关）。

#### `ConfigProfile::SetInterpolationEnabled`（方法）

```cpp
void SetInterpolationEnabled(bool enabled) noexcept
```

开关占位符插值。

- 参数 `enabled`：是否启用。
#### `ConfigProfile::IsInterpolationEnabled`（方法）

```cpp
bool IsInterpolationEnabled() const noexcept
```

插值是否启用。

- 返回：启用时 true。
#### `ConfigProfile::HasUnresolvedPlaceholders`（方法）

```cpp
bool HasUnresolvedPlaceholders() const
```

是否存在未解析的占位符（未知键、循环引用或深度超限）。

- 返回：存在时 true。
#### `ConfigProfile::TryGetInt32`（方法）

```cpp
bool TryGetInt32(const String& key, Int32& value) const
```

整串读取 Int32。

- 参数 `key`：键。
- 参数 `value`：解析结果。
- 返回：存在且整串可解析时 true。
#### `ConfigProfile::TryGetFloat64`（方法）

```cpp
bool TryGetFloat64(const String& key, Float64& value) const
```

整串读取 Float64。

- 参数 `key`：键。
- 参数 `value`：解析结果。
- 返回：存在且整串可解析时 true。
#### `ConfigProfile::TryGetBool`（方法）

```cpp
bool TryGetBool(const String& key, bool& value) const
```

读取布尔值。

- 参数 `key`：键。
- 参数 `value`：解析结果。
- 返回：存在且是受支持的布尔字面量时 true。
#### `ConfigProfile::Diff`（方法）

```cpp
Collections::List<ConfigChange> Diff( const ConfigProfile& other) const
```

与另一份配置比较有效值差异。

- 参数 `other`：目标配置。
- 返回：按键排序的差异列表。
#### `ConfigProfile::LayerName`（方法）

```cpp
static String LayerName(ConfigLayer layer)
```

配置层的可读名称。

- 参数 `layer`：层。
- 返回：名称。
## Extension/Configuration/EnvFile.h

#### `EnvironmentFile`（类型）

```cpp
class EnvironmentFile final {
```

.env 文件解析结果（内存键值表）。

#### `EnvironmentFile::EnvironmentFile`（方法）

```cpp
EnvironmentFile()
```

构造空配置表。

#### `EnvironmentFile::Parse`（方法）

```cpp
void Parse(const String& text)
```

解析整段 .env 文本（可重复调用，后解析的键覆盖同名前值）。

- 参数 `text`：文件内容。
#### `EnvironmentFile::TryGet`（方法）

```cpp
bool TryGet(const String& key, String& value) const
```

按键读取，找不到时返回 false。

- 参数 `key`：键。
- 参数 `value`：值输出。
- 返回：找到时 true。
#### `EnvironmentFile::Get`（方法）

```cpp
String Get(const String& key, const String& fallback) const
```

按键读取，找不到时返回给定默认值。

- 参数 `key`：键。
- 参数 `fallback`：默认值。
- 返回：值。
#### `EnvironmentFile::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

是否包含某键。

- 参数 `key`：键。
- 返回：存在时 true。
#### `EnvironmentFile::Count`（方法）

```cpp
SizeType Count() const noexcept
```

键值数量。

- 返回：数量。
#### `EnvironmentFile::Keys`（方法）

```cpp
Collections::List<String> Keys() const
```

全部键（按首次出现顺序）。

- 返回：键列表。
#### `EnvironmentFile::Set`（方法）

```cpp
void Set(const String& key, const String& value)
```

直接设置一个键值（同名覆盖）。

- 参数 `key`：键。
- 参数 `value`：值。
#### `EnvironmentFile::Clear`（方法）

```cpp
void Clear() noexcept
```

清空配置表。

## Extension/Configuration/FeatureFlags.h

#### `FeatureFlagReason`（类型）

```cpp
enum class FeatureFlagReason : UInt8 {
```

开关命中 / 未命中的原因（便于审计与日志）。

#### `NotFound`（枚举值）

```cpp
NotFound
```

开关未注册。

#### `ExplicitOff`（枚举值）

```cpp
ExplicitOff
```

显式关闭。

#### `DependencyDisabled`（枚举值）

```cpp
DependencyDisabled
```

依赖开关未启用。

#### `DependencyCycle`（枚举值）

```cpp
DependencyCycle
```

依赖链成环。

#### `ExplicitOn`（枚举值）

```cpp
ExplicitOn
```

显式开启。

#### `AllowList`（枚举值）

```cpp
AllowList
```

命中白名单。

#### `PercentageRollout`（枚举值）

```cpp
PercentageRollout
```

由百分比放量决定。

#### `DefaultOn`（枚举值）

```cpp
DefaultOn
```

默认开启。

#### `DefaultOff`（枚举值）

```cpp
DefaultOff
```

默认关闭。

#### `MissingBucketKey`（枚举值）

```cpp
MissingBucketKey
```

缺少分桶键，回落默认值。

#### `FeatureFlagContext`（类型）

```cpp
struct FeatureFlagContext {
```

一次开关求值的上下文。

#### `FeatureFlagContext::UserId`（字段）

```cpp
String UserId
```

用户标识。

#### `FeatureFlagContext::TenantId`（字段）

```cpp
String TenantId
```

租户标识。

#### `FeatureFlagContext::BucketKey`（字段）

```cpp
String BucketKey
```

分桶键；为空时回退 UserId。

#### `FeatureFlagResult`（类型）

```cpp
struct FeatureFlagResult {
```

开关求值结果。

#### `FeatureFlagResult::Enabled`（字段）

```cpp
bool Enabled = false
```

是否启用。

#### `FeatureFlagResult::Reason`（字段）

```cpp
FeatureFlagReason Reason = FeatureFlagReason::NotFound
```

决策原因。

#### `FeatureFlagResult::Bucket`（字段）

```cpp
UInt32 Bucket
```

计算得到的桶号（0..99）。

#### `FeatureFlagResult::Percentage`（字段）

```cpp
UInt32 Percentage
```

生效的放量百分比。

#### `FeatureFlags`（类型）

```cpp
class FeatureFlags final {
```

特性开关注册表与求值器。

#### `FeatureFlags::FeatureFlags`（方法）

```cpp
FeatureFlags()
```

构造空注册表。

#### `FeatureFlags::BucketOf`（方法）

```cpp
static UInt32 BucketOf(const String& flagKey, const String& bucketKey, const String& salt = String())
```

稳定分桶：FNV-1a 64 对输入取模 100。

- 参数 `flagKey`：开关名。
- 参数 `bucketKey`：分桶键。
- 参数 `salt`：盐值，可为空。
- 返回：0..99 的桶号。
#### `FeatureFlags::Register`（方法）

```cpp
bool Register(const String& key, bool defaultEnabled = false)
```

注册一个开关（重名返回 false，不覆盖已有规则）。

- 参数 `key`：开关名。
- 参数 `defaultEnabled`：默认值。
- 返回：注册成功时 true。
#### `FeatureFlags::Remove`（方法）

```cpp
bool Remove(const String& key)
```

删除一个开关。

- 参数 `key`：开关名。
- 返回：原本存在时 true。
#### `FeatureFlags::Contains`（方法）

```cpp
bool Contains(const String& key) const
```

是否注册了某开关。

- 参数 `key`：开关名。
- 返回：存在时 true。
#### `FeatureFlags::Count`（方法）

```cpp
SizeType Count() const noexcept
```

开关数量。

- 返回：数量。
#### `FeatureFlags::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部开关（保留盐值）。

#### `FeatureFlags::SetSalt`（方法）

```cpp
void SetSalt(const String& salt)
```

设置分桶盐值。

- 参数 `salt`：盐值。
#### `FeatureFlags::Salt`（方法）

```cpp
String Salt() const
```

读取分桶盐值。

- 返回：盐值。
#### `FeatureFlags::SetExplicit`（方法）

```cpp
bool SetExplicit(const String& key, bool enabled)
```

设置显式覆盖（最高优先级的开或关）。

- 参数 `key`：开关名。
- 参数 `enabled`：开启或关闭。
- 返回：开关存在时 true。
#### `FeatureFlags::ClearExplicit`（方法）

```cpp
bool ClearExplicit(const String& key)
```

清除显式覆盖。

- 参数 `key`：开关名。
- 返回：开关存在时 true。
#### `FeatureFlags::SetRollout`（方法）

```cpp
bool SetRollout(const String& key, UInt32 percentage)
```

设置百分比放量（0..100）。

- 参数 `key`：开关名。
- 参数 `percentage`：百分比，超出范围时拒绝且不改动规则。
- 返回：配置成功时 true。
#### `FeatureFlags::ClearRollout`（方法）

```cpp
bool ClearRollout(const String& key)
```

清除百分比放量。

- 参数 `key`：开关名。
- 返回：开关存在时 true。
#### `FeatureFlags::AddAllowListEntry`（方法）

```cpp
bool AddAllowListEntry(const String& key, const String& identity)
```

追加白名单条目（自动去重）。

- 参数 `key`：开关名。
- 参数 `identity`：用户 / 租户 / 分桶键原文。
- 返回：配置成功时 true。
#### `FeatureFlags::ClearAllowList`（方法）

```cpp
bool ClearAllowList(const String& key)
```

清空白名单。

- 参数 `key`：开关名。
- 返回：开关存在时 true。
#### `FeatureFlags::AllowListCount`（方法）

```cpp
SizeType AllowListCount(const String& key) const
```

白名单条目数量。

- 参数 `key`：开关名。
- 返回：数量；不存在时返回 0。
#### `FeatureFlags::SetDependency`（方法）

```cpp
bool SetDependency(const String& key, const String& requiresKey)
```

设置依赖开关；空串表示清除依赖。

- 参数 `key`：开关名。
- 参数 `requiresKey`：依赖的开关名，允许尚未注册。
- 返回：开关存在时 true。
#### `FeatureFlags::HasDependencyCycle`（方法）

```cpp
bool HasDependencyCycle(const String& key) const
```

检测依赖链是否成环（含自依赖）。

- 参数 `key`：起始开关名。
- 返回：成环时 true。
#### `FeatureFlags::Evaluate`（方法）

```cpp
FeatureFlagResult Evaluate(const String& key, const FeatureFlagContext& context) const
```

求值一个开关。

- 参数 `key`：开关名。
- 参数 `context`：上下文。
- 返回：是否启用、原因与桶号。
#### `FeatureFlags::IsEnabled`（方法）

```cpp
bool IsEnabled(const String& key, const FeatureFlagContext& context) const
```

求值一个开关的布尔结果。

- 参数 `key`：开关名。
- 参数 `context`：上下文。
- 返回：启用时 true。