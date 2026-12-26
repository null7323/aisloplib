# ASL API 参考 · Microsoft

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 2 |
| 类型 / 别名 | 4 |
| 方法 / 函数 | 39 |
| 字段 | 0 |
| 枚举值 | 7 |
| 符号总数 | 50 |
| 已文档化 | 50 |

## 头文件

- `ASL/Microsoft/Win32TextPerfKernels.h`
- `ASL/Microsoft/Win32/Registry.h`

## ASL/Microsoft/Win32TextPerfKernels.h

#### `Win32TextPerfKernels`（类型）

```cpp
class Win32TextPerfKernels final {
```

Win32 文本与数值解析内核。

#### `Win32TextPerfKernels::Win32TextPerfKernels`（方法）

```cpp
Win32TextPerfKernels()
```

静态类，禁止实例化。

#### `Win32TextPerfKernels::Win32TextPerfKernelsParseUInt32`（方法）

```cpp
static bool Win32TextPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `Win32TextPerfKernels::Win32TextPerfKernelsCountAsciiClasses`（方法）

```cpp
static void Win32TextPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
#### `Win32TextPerfKernels::Win32TextPerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType Win32TextPerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
## ASL/Microsoft/Win32/Registry.h

#### `ToWide`（方法）

```cpp
inline std::wstring ToWide(const String& text)
```

执行 `ToWide` 定义的操作；具体语义见实现。

- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回格式化后的文本；失败或对象为空时返回空串。
#### `TryParseUnsigned`（方法）

```cpp
inline bool TryParseUnsigned(const String& text, UInt64& result) noexcept
```

尝试完成 `TryParseUnsigned` 描述的操作；失败时不抛异常，由返回值或输出参数报告结果。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：成功时返回 `true` 并写入输出参数；失败返回 `false`，不抛异常。
#### `FromWide`（方法）

```cpp
inline String FromWide(const wchar_t* text, int length = -1)
```

从输入构造或解析出 `FromWide` 对应的值；非法输入的处理方式见返回值说明。

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryValueKind`（类型）

```cpp
enum class RegistryValueKind : UInt32 {
```

注册表值类型（对应 RegistryValueKind 的常用子集）

#### `None`（枚举值）

```cpp
None = REG_NONE
```

枚举值 `None`。

#### `String`（枚举值）

```cpp
String = REG_SZ
```

枚举值 `String`。

#### `ExpandString`（枚举值）

```cpp
ExpandString = REG_EXPAND_SZ
```

枚举值 `ExpandString`。

#### `Binary`（枚举值）

```cpp
Binary = REG_BINARY
```

枚举值 `Binary`。

#### `DWord`（枚举值）

```cpp
DWord = REG_DWORD
```

枚举值 `DWord`。

#### `MultiString`（枚举值）

```cpp
MultiString = REG_MULTI_SZ
```

枚举值 `MultiString`。

#### `QWord`（枚举值）

```cpp
QWord = REG_QWORD
```

枚举值 `QWord`。

#### `RegistryKey`（类型）

```cpp
class RegistryKey {
```

类型 `RegistryKey`：职责与用法见下列公开成员。

#### `RegistryKey::RegistryKey`（方法）

```cpp
RegistryKey()
```

提供 `RegistryKey` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::RegistryKey`（方法）

```cpp
RegistryKey(HKEY handle, bool ownsHandle, String keyName) : keyHandle(handle) , owned(ownsHandle) , fullName(std::move(keyName))
```

提供 `RegistryKey` 相关的功能；具体语义见实现。

- 参数 `handle`：其类型与用途由方法签名决定。
- 参数 `ownsHandle`：其类型与用途由方法签名决定。
- 参数 `keyName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::~RegistryKey`（方法）

```cpp
~RegistryKey()
```

提供 `~RegistryKey` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::RegistryKey`（方法）

```cpp
RegistryKey(const RegistryKey&)
```

构造 `RegistryKey`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const RegistryKey&`。
#### `RegistryKey::operator`（方法）

```cpp
RegistryKey& operator=(const RegistryKey&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `RegistryKey::Name`（方法）

```cpp
const String& Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::Handle`（方法）

```cpp
void* Handle() const noexcept
```

提供 `Handle` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::SubKeyCount`（方法）

```cpp
SizeType SubKeyCount() const
```

提供 `SubKeyCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::ValueCount`（方法）

```cpp
SizeType ValueCount() const
```

提供 `ValueCount` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::OpenSubKey`（方法）

```cpp
Memory::SharedPointer<RegistryKey> OpenSubKey(const String& subKeyName, bool writable = false) const
```

函数 `OpenSubKey`：按参数完成对应操作。

- 参数 `subKeyName`：输入参数 `subKeyName`。
- 参数 `writable`：输入参数 `writable`。
- 返回：操作结果。
#### `RegistryKey::CreateSubKey`（方法）

```cpp
Memory::SharedPointer<RegistryKey> CreateSubKey(const String& subKeyName) const
```

构造并返回 `CreateSubKey` 描述的新实例或结果。

- 参数 `subKeyName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::DeleteSubKey`（方法）

```cpp
void DeleteSubKey(const String& subKeyName, bool throwOnMissing = true) const
```

移除 `DeleteSubKey` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `subKeyName`：其类型与用途由方法签名决定。
- 参数 `throwOnMissing`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::DeleteSubKeyTree`（方法）

```cpp
void DeleteSubKeyTree(const String& subKeyName, bool throwOnMissing = true) const
```

移除 `DeleteSubKeyTree` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `subKeyName`：其类型与用途由方法签名决定。
- 参数 `throwOnMissing`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::GetSubKeyNames`（方法）

```cpp
Collections::List<String> GetSubKeyNames() const
```

获取 `GetSubKeyNames` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RegistryKey::GetValueNames`（方法）

```cpp
Collections::List<String> GetValueNames() const
```

获取 `GetValueNames` 对应的值；只读，不改变对象状态。

- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RegistryKey::GetValue`（方法）

```cpp
String GetValue(const String& valueName, const String& defaultValue = String()) const
```

取值（文本形式）；不存在返回空串

#### `RegistryKey::TryGetValue`（方法）

```cpp
bool TryGetValue(const String& valueName, String& text, RegistryValueKind& kind) const
```

函数 `TryGetValue`：按参数完成对应操作。

- 参数 `valueName`：输入参数 `valueName`。
- 参数 `text`：输入参数 `text`。
- 参数 `kind`：输入参数 `kind`。
- 返回：操作结果。
#### `RegistryKey::SetValue`（方法）

```cpp
void SetValue(const String& valueName, const String& value)
```

设置 `SetValue` 对应的值；校验与副作用见实现。

- 参数 `valueName`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::SetDword`（方法）

```cpp
void SetDword(const String& valueName, UInt32 value)
```

设置 `SetDword` 对应的值；校验与副作用见实现。

- 参数 `valueName`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::SetQword`（方法）

```cpp
void SetQword(const String& valueName, UInt64 value)
```

设置 `SetQword` 对应的值；校验与副作用见实现。

- 参数 `valueName`：其类型与用途由方法签名决定。
- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::GetDword`（方法）

```cpp
UInt32 GetDword(const String& valueName, UInt32 defaultValue = 0) const
```

获取 `GetDword` 对应的值；只读，不改变对象状态。

- 参数 `valueName`：其类型与用途由方法签名决定。
- 参数 `defaultValue`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RegistryKey::GetQword`（方法）

```cpp
UInt64 GetQword(const String& valueName, UInt64 defaultValue = 0) const
```

获取 `GetQword` 对应的值；只读，不改变对象状态。

- 参数 `valueName`：其类型与用途由方法签名决定。
- 参数 `defaultValue`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `RegistryKey::DeleteValue`（方法）

```cpp
void DeleteValue(const String& valueName, bool throwOnMissing = true) const
```

移除 `DeleteValue` 对应的元素；元素不存在时的行为见实现说明。

- 参数 `valueName`：其类型与用途由方法签名决定。
- 参数 `throwOnMissing`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::Flush`（方法）

```cpp
void Flush() const
```

提供 `Flush` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RegistryKey::Close`（方法）

```cpp
void Close()
```

执行 `Close` 描述的读写或生命周期操作；失败条件见返回值说明。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry`（类型）

```cpp
class Registry final {
```

根键（对应 Microsoft.Win32.Registry 的静态属性）

#### `Registry::ClassesRoot`（方法）

```cpp
static Memory::SharedPointer<RegistryKey> ClassesRoot()
```

提供 `ClassesRoot` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry::CurrentUser`（方法）

```cpp
static Memory::SharedPointer<RegistryKey> CurrentUser()
```

提供 `CurrentUser` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry::LocalMachine`（方法）

```cpp
static Memory::SharedPointer<RegistryKey> LocalMachine()
```

提供 `LocalMachine` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry::Users`（方法）

```cpp
static Memory::SharedPointer<RegistryKey> Users()
```

提供 `Users` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry::CurrentConfig`（方法）

```cpp
static Memory::SharedPointer<RegistryKey> CurrentConfig()
```

提供 `CurrentConfig` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry::PerformanceData`（方法）

```cpp
static Memory::SharedPointer<RegistryKey> PerformanceData()
```

提供 `PerformanceData` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registry::OpenBaseKey`（方法）

```cpp
static Memory::SharedPointer<RegistryKey> OpenBaseKey(const String& name)
```

按根键简称打开（"HKCU" / "HKLM" / "HKCR" / "HKU" / "HKCC"）

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。