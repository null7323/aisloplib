# ASL API 参考 · Reflection

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 11 |
| 类型 / 别名 | 36 |
| 方法 / 函数 | 337 |
| 字段 | 47 |
| 枚举值 | 88 |
| 符号总数 | 508 |
| 已文档化 | 508 |

## 头文件

- `ASL/Reflection/Activator.h`
- `ASL/Reflection/MetadataPerfKernels.h`
- `ASL/Reflection/Reflection.h`
- `ASL/Reflection/TypeInfo.h`
- `ASL/Reflection/TypeRegistry.h`
- `ASL/Reflection/Emit/AssemblyBuilder.h`
- `ASL/Reflection/Emit/ILGenerator.h`
- `ASL/Reflection/Metadata/Metadata.h`
- `ASL/Reflection/Metadata/MetadataAssembly.h`
- `ASL/Reflection/Metadata/MetadataReader.h`
- `ASL/Reflection/Metadata/PeImage.h`

## ASL/Reflection/Activator.h

#### `Activator`（类型）

```cpp
class Activator {
```

类型 `Activator`：职责与用法见下列公开成员。

#### `Activator::Factory`（别名）

```cpp
using Factory = Delegate<void*()>
```

别名 `Factory`：等价于声明中的目标类型。

#### `Activator::Activator`（方法）

```cpp
Activator()
```

提供 `Activator` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activator::RegisterType`（方法）

```cpp
static void RegisterType(const String& typeName, Factory factory)
```

登记一个“无参构造”的类型；同名重复登记会覆盖（便于测试与热替换）

- 参数 `typeName`：其类型与用途由方法签名决定。
- 参数 `factory`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activator::Register`（方法）

```cpp
static void Register(const String& typeName)
```

便捷重载：Register<Person>("Person")

- 参数 `typeName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activator::Register`（方法）

```cpp
static void Register(const String& typeName, TArgs&&... args)
```

带构造参数的登记：Register<Person>("Person", 42, String("x"))

- 参数 `typeName`：其类型与用途由方法签名决定。
- 参数 `args`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activator::CreateInstance`（方法）

```cpp
static void* CreateInstance(const String& typeName)
```

按名字创建；未登记返回 nullptr（与 .NET 抛异常不同，这里给调用方选择权）

- 参数 `typeName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activator::CreateInstance`（方法）

```cpp
static T* CreateInstance(const String& typeName)
```

按名字创建并转成具体类型；未登记返回 nullptr

- 参数 `typeName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activator::CreateInstanceOrThrow`（方法）

```cpp
static void* CreateInstanceOrThrow(const String& typeName)
```

严格版：未登记时抛 InvalidOperationException（贴近 .NET 的行为）

- 参数 `typeName`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Activator::IsRegistered`（方法）

```cpp
static bool IsRegistered(const String& typeName)
```

判断 `IsRegistered` 描述的条件是否成立。

- 参数 `typeName`：其类型与用途由方法签名决定。
- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Activator::RegisteredTypeNames`（方法）

```cpp
static Collections::List<String> RegisteredTypeNames()
```

已登记的类型名（诊断用；顺序不保证）

- 返回：条件成立时返回 `true`，否则返回 `false`。
#### `Activator::Clear`（方法）

```cpp
static void Clear()
```

清空注册表（测试用）

- 返回：条件成立时返回 `true`，否则返回 `false`。
## ASL/Reflection/MetadataPerfKernels.h

#### `MetadataPerfKernels`（类型）

```cpp
class MetadataPerfKernels final {
```

元数据名字哈希与位内核。

#### `MetadataPerfKernels::MetadataPerfKernels`（方法）

```cpp
MetadataPerfKernels()
```

静态类，禁止实例化。

#### `MetadataPerfKernels::MetadataPerfKernelsHash64`（方法）

```cpp
static UInt64 MetadataPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `MetadataPerfKernels::MetadataPerfKernelsPopCountWords`（方法）

```cpp
static SizeType MetadataPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `MetadataPerfKernels::MetadataPerfKernelsTrailingZeros64`（方法）

```cpp
static int MetadataPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
## ASL/Reflection/TypeInfo.h

#### `FieldCodec`（类型）

```cpp
struct FieldCodec {
```

类型 `FieldCodec`：职责与用法见下列公开成员。

#### `FieldCodec::IsDefined`（字段）

```cpp
static constexpr bool IsDefined = false
```

保存 `IsDefined` 的状态；类型与取值范围见声明。

#### `FieldCodec::IsJson`（字段）

```cpp
static constexpr bool IsJson = false
```

编码结果是 JSON 片段（数组 / 对象），而不是普通字符串。 容器类型的编解码器把这个标记置为 true，序列化层据此决定 是"包成 JSON 字符串"还是"直接解析成结构"。

#### `FieldKind`（类型）

```cpp
enum class FieldKind : UInt8 {
```

类型 `FieldKind`：职责与用法见下列公开成员。

#### `Opaque`（枚举值）

```cpp
Opaque = 0,        // 未识别类型：只显示类型名
```

枚举值 `Opaque`。

#### `Boolean`（枚举值）

```cpp
Boolean = 1
```

枚举值 `Boolean`。

#### `SignedInteger`（枚举值）

```cpp
SignedInteger = 2
```

枚举值 `SignedInteger`。

#### `UnsignedInteger`（枚举值）

```cpp
UnsignedInteger = 3
```

枚举值 `UnsignedInteger`。

#### `SinglePrecision`（枚举值）

```cpp
SinglePrecision = 4
```

枚举值 `SinglePrecision`。

#### `DoublePrecision`（枚举值）

```cpp
DoublePrecision = 5
```

枚举值 `DoublePrecision`。

#### `Text`（枚举值）

```cpp
Text = 6           // ASL::String / std::string
```

枚举值 `Text`。

#### `RawSignature`（方法）

```cpp
constexpr std::string_view RawSignature() noexcept
```

执行 `RawSignature` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `RawSignature`（方法）

```cpp
constexpr std::string_view RawSignature() noexcept
```

执行 `RawSignature` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ExtractTypeName`（方法）

```cpp
constexpr std::string_view ExtractTypeName(std::string_view signature) noexcept
```

执行 `ExtractTypeName` 定义的操作；具体语义见实现。

- 参数 `signature`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeNameView`（方法）

```cpp
constexpr std::string_view TypeNameView() noexcept
```

执行 `TypeNameView` 定义的操作；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ToTextValue`（方法）

```cpp
inline String ToTextValue(const T& value)
```

把任意值转成可读文本（反射字段 / 方法返回值共用）

- 参数 `value`：要写入、比较或匹配的值。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClassifyField`（方法）

```cpp
constexpr FieldKind ClassifyField() noexcept
```

由类型推导字段类别

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo`（类型）

```cpp
class FieldInfo {
```

类型 `FieldInfo`：职责与用法见下列公开成员。

#### `FieldInfo::FieldInfo`（方法）

```cpp
FieldInfo() noexcept : name("") , typeName() , size(0) , kind(FieldKind::Opaque) , accessor(nullptr) , constAccessor(nullptr) , textProvider(nullptr) , nestedTypeProvider(nullptr) , textEncoder(nullptr) , textDecoder(nullptr) , encodesJsonText(false)
```

提供 `FieldInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::FieldInfo`（方法）

```cpp
FieldInfo(const char* fieldName, std::string_view fieldTypeName, SizeType fieldSize, FieldKind fieldKind, void* (*fieldAccessor)(void*), const void* (*fieldConstAccessor)(const void*), String (*fieldTextProvider)(const void*) = nullptr, const TypeInfo* (*fieldNestedTypeProvider)() = nullptr, Stri...
```

构造 `FieldInfo`：按参数初始化实例。

#### `FieldInfo::Name`（方法）

```cpp
const char* Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::TypeName`（方法）

```cpp
std::string_view TypeName() const noexcept
```

提供 `TypeName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::SizeInBytes`（方法）

```cpp
SizeType SizeInBytes() const noexcept
```

返回 `SizeInBytes` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `FieldInfo::Kind`（方法）

```cpp
FieldKind Kind() const noexcept
```

提供 `Kind` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::NestedType`（方法）

```cpp
const TypeInfo* NestedType() const noexcept
```

成员类型本身是否已登记；是则返回它的 TypeInfo，否则返回 nullptr

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::HasTextCodec`（方法）

```cpp
bool HasTextCodec() const noexcept
```

该字段是否注册了自定义文本编解码器

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::EncodeText`（方法）

```cpp
String EncodeText(const void* fieldPointer) const
```

用自定义编解码器把字段编码成文本。 参数是**字段地址**（调用方通常已通过 Pointer(instance) 取得）， 不要传整个结构体——这里不再做成员偏移解析。

- 参数 `fieldPointer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::DecodeText`（方法）

```cpp
bool DecodeText(const char* text, SizeType length, void* fieldPointer) const
```

用自定义编解码器从文本还原字段；无编解码器或格式不符返回 false

- 参数 `text`：输入文本（UTF-8 编码）。
- 参数 `length`：长度（元素个数或字节数）。
- 参数 `fieldPointer`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::EncodesJsonText`（方法）

```cpp
bool EncodesJsonText() const noexcept
```

该字段的文本编解码器输出的是"JSON 片段"而不是普通字符串

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::Pointer`（方法）

```cpp
void* Pointer(void* instance) const noexcept
```

取得字段地址（实例可为 const，这里用 const 重载保证安全）

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::Pointer`（方法）

```cpp
const void* Pointer(const void* instance) const noexcept
```

提供 `Pointer` 相关的功能；具体语义见实现。

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `FieldInfo::GetText`（方法）

```cpp
String GetText(const void* instance) const
```

读取字段值并格式化为文本

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MethodInfo`（类型）

```cpp
class MethodInfo {
```

类型 `MethodInfo`：职责与用法见下列公开成员。

#### `MethodInfo::MethodInfo`（方法）

```cpp
MethodInfo() noexcept : name("") , returnTypeName() , invoker(nullptr)
```

提供 `MethodInfo` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MethodInfo::MethodInfo`（方法）

```cpp
MethodInfo(const char* methodName, std::string_view methodReturnType, String (*methodInvoker)(void*)) noexcept : name(methodName) , returnTypeName(methodReturnType) , invoker(methodInvoker)
```

构造 `MethodInfo`：按参数初始化实例。

- 参数 `methodName`：输入参数 `methodName`。
- 参数 `methodReturnType`：输入参数 `methodReturnType`。
- 参数 `arg3`：输入参数 `String (*methodInvoker)(void*)`。
#### `MethodInfo::Name`（方法）

```cpp
const char* Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MethodInfo::ReturnTypeName`（方法）

```cpp
std::string_view ReturnTypeName() const noexcept
```

提供 `ReturnTypeName` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `MethodInfo::Invoke`（方法）

```cpp
String Invoke(void* instance) const
```

调用并返回文本结果（无返回值时为空串）

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo`（类型）

```cpp
class TypeInfo {
```

类型 `TypeInfo`：职责与用法见下列公开成员。

#### `TypeInfo::TypeInfo`（方法）

```cpp
TypeInfo(const char* typeName = "", SizeType typeSize = 0, SizeType typeAlignment = 0) : name(typeName) , size(typeSize) , alignment(typeAlignment)
```

提供 `TypeInfo` 相关的功能；具体语义见实现。

- 参数 `typeName`：其类型与用途由方法签名决定。
- 参数 `typeSize`：其类型与用途由方法签名决定。
- 参数 `typeAlignment`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo::Name`（方法）

```cpp
const char* Name() const noexcept
```

提供 `Name` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo::SizeInBytes`（方法）

```cpp
SizeType SizeInBytes() const noexcept
```

返回 `SizeInBytes` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `TypeInfo::Alignment`（方法）

```cpp
SizeType Alignment() const noexcept
```

提供 `Alignment` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo::Fields`（方法）

```cpp
const Collections::List<FieldInfo>& Fields() const noexcept
```

提供 `Fields` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo::Methods`（方法）

```cpp
const Collections::List<MethodInfo>& Methods() const noexcept
```

提供 `Methods` 相关的功能；具体语义见实现。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo::FindField`（方法）

```cpp
const FieldInfo* FindField(const char* fieldName) const noexcept
```

提供 `FindField` 相关的功能；具体语义见实现。

- 参数 `fieldName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TypeInfo::FindMethod`（方法）

```cpp
const MethodInfo* FindMethod(const char* methodName) const noexcept
```

提供 `FindMethod` 相关的功能；具体语义见实现。

- 参数 `methodName`：其类型与用途由方法签名决定。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TypeInfo::AddField`（方法）

```cpp
void AddField(const FieldInfo& field)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `field`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo::AddMethod`（方法）

```cpp
void AddMethod(const MethodInfo& method)
```

向当前对象追加内容；容量不足时的扩容策略由实现决定。

- 参数 `method`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfo::Describe`（方法）

```cpp
String Describe(const void* instance) const
```

把实例的全部字段拼成 "Type { Field=Value, ... }"

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Reflection/TypeRegistry.h

#### `Reflector`（类型）

```cpp
struct Reflector {
```

类型 `Reflector`：职责与用法见下列公开成员。

#### `Reflector::IsReflected`（字段）

```cpp
static constexpr bool IsReflected = false
```

标记该类型是否已登记（供 IsReflectedV 与 Field 的嵌套描述使用）

#### `Reflector::StaticName`（字段）

```cpp
static constexpr const char* StaticName = ""
```

保存 `StaticName` 的状态；类型与取值范围见声明。

#### `Reflector::Describe`（方法）

```cpp
static void Describe(TypeInfoBuilder<T>& builder)
```

提供 `Describe` 相关的功能；具体语义见实现。

- 参数 `builder`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `IsReflectedV`（字段）

```cpp
inline constexpr bool IsReflectedV = Reflector<RemoveCvRef<T>>::IsReflected
```

保存 `IsReflectedV` 的状态；类型与取值范围见声明。

#### `TypeRegistry`（类型）

```cpp
class TypeRegistry {
```

类型 `TypeRegistry`：职责与用法见下列公开成员。

#### `TypeRegistry::TypeOf`（方法）

```cpp
static const TypeInfo& TypeOf()
```

取得（必要时构建）类型描述

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeRegistry::Register`（方法）

```cpp
static void Register(const char* name)
```

按名字登记类型（幂等：重复登记同名类型只保留第一份）

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeRegistry::Find`（方法）

```cpp
static const TypeInfo* Find(const char* name) noexcept
```

按名字查找

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeRegistry::Find`（方法）

```cpp
static const TypeInfo* Find(std::string_view name) noexcept
```

提供 `Find` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回查询到的值；不存在时返回类型默认值或哨兵值（以方法说明为准）。
#### `TypeRegistry::Count`（方法）

```cpp
static SizeType Count() noexcept
```

返回 `Count` 表示的计数或容量；空对象返回 0。

- 返回：返回计数、长度或容量；空对象返回 0。
#### `TypeRegistry::At`（方法）

```cpp
static const TypeInfo& At(SizeType index) noexcept
```

提供 `At` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeRegistry::NameAt`（方法）

```cpp
static const char* NameAt(SizeType index) noexcept
```

提供 `NameAt` 相关的功能；具体语义见实现。

- 参数 `index`：从 0 开始的位置索引；越界行为见实现。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfoBuilder`（类型）

```cpp
class TypeInfoBuilder {
```

类型 `TypeInfoBuilder`：职责与用法见下列公开成员。

#### `TypeInfoBuilder::TypeInfoBuilder`（方法）

```cpp
explicit TypeInfoBuilder(TypeInfo& typeInfo) noexcept : target(typeInfo)
```

提供 `TypeInfoBuilder` 相关的功能；具体语义见实现。

- 参数 `typeInfo`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfoBuilder::Field`（方法）

```cpp
void Field(const char* name)
```

登记数据成员：builder.Field<&Person::Age>("Age") 成员指针必须作为模板参数传入：字段访问器是"无捕获 lambda"， 只有编译期常量才能转换成普通函数指针（这样也不需要 offsetof 式的未定义行为）。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `TypeInfoBuilder::Method`（方法）

```cpp
void Method(const char* name)
```

登记无参成员函数：builder.Method<&Person::Greet>("Greet")

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Registrar`（类型）

```cpp
struct Registrar {
```

静态注册哨兵：把"登记"这一步放到静态初始化阶段

#### `Registrar::Registrar`（方法）

```cpp
explicit Registrar(const char* name)
```

提供 `Registrar` 相关的功能；具体语义见实现。

- 参数 `name`：名称标识。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectInspector`（类型）

```cpp
class ObjectInspector {
```

类型 `ObjectInspector`：职责与用法见下列公开成员。

#### `ObjectInspector::Describe`（方法）

```cpp
static String Describe(const T& instance)
```

把对象按字段文本化，例如：Person { Name=Tom, Age=20 }

- 参数 `instance`：其类型与用途由方法签名决定。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectInspector::TryGetFieldText`（方法）

```cpp
static bool TryGetFieldText(const T& instance, const char* fieldName, String& text)
```

按名字取字段并写入文本；字段不存在返回 false

- 参数 `instance`：其类型与用途由方法签名决定。
- 参数 `fieldName`：其类型与用途由方法签名决定。
- 参数 `text`：输入文本（UTF-8 编码）。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ObjectInspector::TryInvoke`（方法）

```cpp
static bool TryInvoke(T& instance, const char* methodName, String& result)
```

按名字调用无参成员函数

- 参数 `instance`：其类型与用途由方法签名决定。
- 参数 `methodName`：其类型与用途由方法签名决定。
- 参数 `result`：接收结果的输出参数；失败时通常保持不变。
- 返回：返回操作结果或计算值；失败条件见方法说明。
## ASL/Reflection/Emit/AssemblyBuilder.h

#### `FieldBuilder`（类型）

```cpp
class FieldBuilder {
```

类型 `FieldBuilder`：职责与用法见下列公开成员。

#### `FieldBuilder::FieldBuilder`（方法）

```cpp
FieldBuilder(String name, String typeName, bool isStatic, bool isInitOnly) : fieldName(std::move(name)) , fieldType(std::move(typeName)) , staticField(isStatic) , initOnly(isInitOnly)
```

描述一个待生成的字段：字段名、字段类型的 ILAsm 文本、static / initonly 修饰。 只保存描述，不接触任何 IL 字节；真正输出发生在 `AssemblyBuilder::ToIlAsm` 遍历类型成员时。

- 参数 `name`：字段名，原样写入 `.field <类型> <名字>`，本类不校验其合法性。
- 参数 `typeName`：字段类型的 ILAsm 文本，如 `int32`、`string`、`class Demo.Person`；不做类型解析或补全。
- 参数 `isStatic`：true 生成静态字段（`static`），false 生成实例字段。
- 参数 `isInitOnly`：true 追加 `initonly` 修饰，语义近似 C# 的 readonly 字段。
#### `FieldBuilder::Name`（方法）

```cpp
const String& Name() const noexcept
```

字段名。

- 返回：构造时传入名字的常量引用，不复制、不做规范化。
#### `FieldBuilder::FieldType`（方法）

```cpp
const String& FieldType() const noexcept
```

字段类型的 ILAsm 文本。

- 返回：与构造参数 `typeName` 完全一致的字符串引用，可能是空串（本类不校验）。
#### `FieldBuilder::IsStatic`（方法）

```cpp
bool IsStatic() const noexcept
```

是否为静态字段。

- 返回：构造时 `isStatic` 的原值；未指定时为 false（实例字段）。
#### `FieldBuilder::IsInitOnly`（方法）

```cpp
bool IsInitOnly() const noexcept
```

是否为只读字段。

- 返回：构造时 `isInitOnly` 的原值；未指定时为 false（可写）。
#### `FieldBuilder::IsPublic`（方法）

```cpp
bool IsPublic() const noexcept
```

字段可见性。

- 返回：true 输出 `public`，false 输出 `private`；默认 true。
#### `FieldBuilder::SetPublic`（方法）

```cpp
void SetPublic(bool value) noexcept
```

设置字段可见性；只影响之后调用 `ToIlAsm()` 的结果，已生成的文本不会回改。

- 参数 `value`：true 为 public，false 为 private（IL 只有这两种字段可见性）。
#### `ParameterBuilder`（类型）

```cpp
class ParameterBuilder {
```

类型 `ParameterBuilder`：职责与用法见下列公开成员。

#### `ParameterBuilder::ParameterBuilder`（方法）

```cpp
ParameterBuilder(String name, String typeName) : parameterName(std::move(name)) , parameterType(std::move(typeName))
```

登记方法的一个参数：参数名与参数类型的 ILAsm 文本。 类型只用于拼方法签名，参数名只用于 `.param` 声明；两者都不做语义校验。

- 参数 `name`：参数名，写入方法签名对应的 `.param` 声明；空串表示匿名参数。
- 参数 `typeName`：参数类型的 ILAsm 文本（如 `int32`、`string[]`），原样拼进签名。
#### `ParameterBuilder::Name`（方法）

```cpp
const String& Name() const noexcept
```

参数名。

- 返回：构造时传入名字的常量引用，可能为空串。
#### `ParameterBuilder::ParameterType`（方法）

```cpp
const String& ParameterType() const noexcept
```

参数类型的 ILAsm 文本。

- 返回：构造时传入类型文本的常量引用，未做规范化。
#### `MethodBuilder`（类型）

```cpp
class MethodBuilder {
```

类型 `MethodBuilder`：职责与用法见下列公开成员。

#### `MethodBuilder::MethodBuilder`（方法）

```cpp
MethodBuilder(String name, String returnType, bool isStatic) : methodName(std::move(name)) , returnTypeName(std::move(returnType)) , staticMethod(isStatic)
```

创建一个方法描述：方法名、返回类型的 ILAsm 文本、是否 static。 构造时立即按默认策略生成修饰符串（public + hidebysig + instance/static）， 之后每次 SetXxx 都会整体重建该串，顺序由 RebuildAttributes 固定，调用方无需关心。

- 参数 `name`：方法名，作为 `.method` 后的标识符输出；构造器也通过此参数传 `.ctor` / `.cctor`。
- 参数 `returnType`：返回类型的 ILAsm 文本，无返回值写 `void`；不做类型校验。
- 参数 `isStatic`：true 生成 `static` 方法，false 生成 `instance` 方法。
#### `MethodBuilder::Name`（方法）

```cpp
const String& Name() const noexcept
```

方法名。

- 返回：构造时传入名字的常量引用，构造器名为 `.ctor` / `.cctor`。
#### `MethodBuilder::ReturnType`（方法）

```cpp
const String& ReturnType() const noexcept
```

返回类型的 ILAsm 文本。

- 返回：构造时传入的返回类型文本；无返回值时为 `void`。
#### `MethodBuilder::IsStatic`（方法）

```cpp
bool IsStatic() const noexcept
```

是否为静态方法。

- 返回：构造时 `isStatic` 的原值；false 表示实例方法（输出 `instance`）。
#### `MethodBuilder::SetPublic`（方法）

```cpp
void SetPublic(bool value) noexcept
```

设置可见性（public / private）并立即重建修饰符串。

- 参数 `value`：true 输出 `public`，false 输出 `private`；默认 true。
#### `MethodBuilder::SetVirtual`（方法）

```cpp
void SetVirtual(bool value) noexcept
```

设置 virtual 修饰，用于可被子类重写的方法。

- 参数 `value`：true 追加 `virtual`；false 时实例方法回到 `instance`。对静态方法无效——静态方法恒输出 `static`。
#### `MethodBuilder::SetHideBySig`（方法）

```cpp
void SetHideBySig(bool value) noexcept
```

设置 hidebysig：按签名（而非仅按名字）隐藏基类同名方法，C# 编译器默认开启。

- 参数 `value`：true（默认）输出 `hidebysig`；false 表示按名字隐藏，仅用于兼容旧编译器产物。
#### `MethodBuilder::SetSpecialName`（方法）

```cpp
void SetSpecialName(bool value) noexcept
```

设置 specialname：标记编译器生成、源码里不可直接书写的成员（构造器、属性访问器、运算符重载）。

- 参数 `value`：true 追加 `specialname`；默认 false。DefineConstructor 会自动置 true。
#### `MethodBuilder::Attributes`（方法）

```cpp
const String& Attributes() const noexcept
```

当前修饰符串，形如 `public hidebysig instance`（注意末尾保留一个空格）。

- 返回：内部缓存字符串的常量引用；每次 SetXxx 都会重写内容，引用本身仍有效。
- 说明：写出端会先裁掉尾部空格再拼 `.method` 与签名，因此这里不需要为格式额外处理。
#### `MethodBuilder::DefineParameter`（方法）

```cpp
ParameterBuilder& DefineParameter(const String& name, const String& typeName)
```

追加一个参数并返回其引用；调用顺序即 IL 的参数槽位顺序（0 号是实例方法的 this）。

- 参数 `name`：参数名，写入 `.param` 声明；可为空串表示匿名参数。
- 参数 `typeName`：参数类型的 ILAsm 文本，拼进方法签名；不做校验。
- 返回：容器内新元素的引用。容器扩容会重新分配，因此只能即取即用，不要长期保存。
- 说明：均摊 O(1)；不做重名检查，同名参数会被原样输出，交给 ilasm 报错。
#### `MethodBuilder::Parameters`（方法）

```cpp
const Collections::List<ParameterBuilder>& Parameters() const noexcept
```

已登记的参数列表（按声明顺序）。

- 返回：内部列表的常量引用；长度等于签名中的参数个数，空方法返回空列表。
#### `MethodBuilder::GetILGenerator`（方法）

```cpp
ILGenerator& GetILGenerator() noexcept
```

取本方法的 IL 生成器，用于继续 Emit 指令、声明局部变量。

- 返回：内部 ILGenerator 的可变引用，生命周期与 MethodBuilder 相同。
- 说明：每个方法各有一个独立生成器；重复调用返回同一个对象，不会重置已发出的指令。
#### `MethodBuilder::GetILGenerator`（方法）

```cpp
const ILGenerator& GetILGenerator() const noexcept
```

只读访问本方法的 IL 生成器，供反汇编与 `.maxstack` 估算使用。

- 返回：内部 ILGenerator 的常量引用。
#### `MethodBuilder::Signature`（方法）

```cpp
String Signature() const
```

方法签名文本：int32 Add(int32 a, int32 b)

- 返回：形如 `返回类型 方法名(参数类型, ...)` 的 ILAsm 签名；参数只写类型，不写参数名。
- 说明：每次调用都重新拼接字符串，复杂度 O(参数个数)。参数名通过 `.param` 单独声明，不体现在此处。
#### `TypeBuilder`（类型）

```cpp
class TypeBuilder {
```

类型 `TypeBuilder`：职责与用法见下列公开成员。

#### `TypeBuilder::TypeBuilder`（方法）

```cpp
TypeBuilder(String name, String baseType, bool isPublic) : typeName(std::move(name)) , baseTypeName(std::move(baseType)) , publicType(isPublic)
```

描述一个待生成的类型：全名、基类、可见性。字段与方法通过 DefineField / DefineMethod 追加。 只登记不分配元数据，类型真正成文在 `AssemblyBuilder::ToIlAsm` 阶段。

- 参数 `name`：类型全名，含命名空间（如 `Demo.Person`）；原样写入 `.class`，本类不拆分命名空间。
- 参数 `baseType`：基类的 ILAsm 文本；接口或无需基类时可传空串，输出端会省略 `extends`。
- 参数 `isPublic`：true 生成 `public` 类型，false 生成 `private`（仅模块内可见）。
#### `TypeBuilder::Name`（方法）

```cpp
const String& Name() const noexcept
```

类型全名（已含命名空间）。

- 返回：构造时传入名字的常量引用。
#### `TypeBuilder::BaseType`（方法）

```cpp
const String& BaseType() const noexcept
```

基类的 ILAsm 文本。

- 返回：构造时传入的基类文本；可能为空串（接口或显式声明无基类）。
#### `TypeBuilder::IsPublic`（方法）

```cpp
bool IsPublic() const noexcept
```

类型可见性。

- 返回：true 为 public，false 为 private；默认 true。
#### `TypeBuilder::IsInterface`（方法）

```cpp
bool IsInterface() const noexcept
```

是否为接口。

- 返回：true 时输出 `interface`，并省略 `extends` 与 `beforefieldinit`；默认 false。
#### `TypeBuilder::IsAbstract`（方法）

```cpp
bool IsAbstract() const noexcept
```

是否为抽象类型。

- 返回：true 时在类型头输出 `abstract`；默认 false。
#### `TypeBuilder::IsSealed`（方法）

```cpp
bool IsSealed() const noexcept
```

是否为密封类型。

- 返回：true 时在类型头输出 `sealed`；默认 false。
#### `TypeBuilder::SetInterface`（方法）

```cpp
void SetInterface(bool value) noexcept
```

标记为接口类型；影响 `.class` 头修饰符（输出 interface）以及是否输出基类。

- 参数 `value`：true 表示接口；默认 false。与 SetAbstract 无关，接口的 abstract 需另行设置。
#### `TypeBuilder::SetSealed`（方法）

```cpp
void SetSealed(bool value) noexcept
```

标记为密封类型（不可被继承）。

- 参数 `value`：true 追加 `sealed`；默认 false。
#### `TypeBuilder::SetAbstract`（方法）

```cpp
void SetAbstract(bool value) noexcept
```

标记为抽象类型（不可实例化）。

- 参数 `value`：true 追加 `abstract`；默认 false。
#### `TypeBuilder::DefineField`（方法）

```cpp
FieldBuilder& DefineField(const String& name, const String& fieldTypeName, bool isStatic = false, bool isInitOnly = false)
```

追加一个字段并返回其引用；字段顺序即 `.class` 块中的输出顺序。

- 参数 `name`：字段名，原样输出，不校验合法性。
- 参数 `fieldTypeName`：字段类型的 ILAsm 文本，如 `int32`；不做解析。
- 参数 `isStatic`：true 生成静态字段；默认 false。
- 参数 `isInitOnly`：true 追加 `initonly`；默认 false。
- 返回：容器内新字段的引用；容器扩容会使它失效，应即取即用。
#### `TypeBuilder::DefineMethod`（方法）

```cpp
MethodBuilder& DefineMethod(const String& name, const String& returnType, bool isStatic = false)
```

追加一个方法并返回其引用，随后可链式设置修饰符、参数并写入 IL。

- 参数 `name`：方法名，原样写入 `.method` 行；不检查同类中是否重名。
- 参数 `returnType`：返回类型的 ILAsm 文本，无返回值写 `void`。
- 参数 `isStatic`：true 生成静态方法；默认 false（实例方法）。
- 返回：容器内新方法的引用；容器扩容后失效，应即取即用。
#### `TypeBuilder::DefineConstructor`（方法）

```cpp
MethodBuilder& DefineConstructor(const String& declaringTypeName, bool isStatic = false)
```

追加一个构造器并返回其引用：isStatic 为 true 生成类型初始化器 `.cctor`， 否则生成实例构造器 `.ctor`；两者都自动置 `specialname`，返回类型固定 `void`。

- 参数 `declaringTypeName`：声明类型名。当前实现只做保留（不写入输出），为贴近 .NET 的 DefineConstructor 形状。
- 参数 `isStatic`：true 生成静态构造器（`.cctor`）；false 生成实例构造器（`.ctor`）。
- 返回：容器内新构造器的引用；容器扩容后失效，应即取即用。
- 说明：不检查是否重复定义构造器；参数需自行 DefineParameter 追加（this 不计入参数表）。
#### `TypeBuilder::Fields`（方法）

```cpp
Collections::List<FieldBuilder>& Fields() noexcept
```

字段表（声明顺序）。

- 返回：内部列表的可变引用；可直接增删（例如清空后重新定义字段）。
#### `TypeBuilder::Methods`（方法）

```cpp
Collections::List<MethodBuilder>& Methods() noexcept
```

方法表（声明顺序，构造器与类型初始化器也在其中）。

- 返回：内部列表的可变引用。
#### `TypeBuilder::Fields`（方法）

```cpp
const Collections::List<FieldBuilder>& Fields() const noexcept
```

字段表的只读视图，供 `ToIlAsm()` 等 const 路径遍历。

- 返回：内部列表的常量引用。
#### `TypeBuilder::Methods`（方法）

```cpp
const Collections::List<MethodBuilder>& Methods() const noexcept
```

方法表的只读视图。

- 返回：内部列表的常量引用。
#### `TypeBuilder::FullName`（方法）

```cpp
String FullName() const
```

类型全名：命名空间已包含在 typeName 里（如 "Demo.Person"）

- 返回：与 `Name()` 内容相同的字符串，但按值返回（每次调用都会复制一份）。
#### `ModuleBuilder`（类型）

```cpp
class ModuleBuilder {
```

类型 `ModuleBuilder`：职责与用法见下列公开成员。

#### `ModuleBuilder::ModuleBuilder`（方法）

```cpp
explicit ModuleBuilder(String name) : moduleName(std::move(name))
```

创建模块描述；模块名通常带扩展名（如 `Demo.dll`），会原样写入 `.module` 行。

- 参数 `name`：模块名；不做路径、扩展名或合法性校验。
#### `ModuleBuilder::Name`（方法）

```cpp
const String& Name() const noexcept
```

模块名。

- 返回：构造时传入名字的常量引用。
#### `ModuleBuilder::DefineType`（方法）

```cpp
TypeBuilder& DefineType(const String& fullName, const String& baseType = String("System.Object"), bool isPublic = true)
```

在模块内追加一个类型并返回其引用；不做同名去重，重复定义会输出两个 `.class`。

- 参数 `fullName`：类型全名，含命名空间（如 `Demo.Person`），原样输出。
- 参数 `baseType`：基类的 ILAsm 文本；默认 `System.Object`，接口可传空串。
- 参数 `isPublic`：true 生成 public 类型；默认 true。
- 返回：容器内新类型的引用；容器扩容后失效，应即取即用。
#### `ModuleBuilder::Types`（方法）

```cpp
Collections::List<TypeBuilder>& Types() noexcept
```

类型表（定义顺序）。

- 返回：内部列表的可变引用。
#### `ModuleBuilder::Types`（方法）

```cpp
const Collections::List<TypeBuilder>& Types() const noexcept
```

类型表的只读视图。

- 返回：内部列表的常量引用。
#### `ModuleBuilder::FindType`（方法）

```cpp
TypeBuilder* FindType(const String& fullName)
```

按全名线性查找已定义的类型。

- 参数 `fullName`：要查找的类型全名，需与 DefineType 传入的字符串逐字符一致（区分大小写）。
- 返回：找到时返回指向内部元素的指针（容器扩容后失效）；未找到返回 nullptr。
- 说明：复杂度 O(n)，且只做精确匹配——不支持命名空间缩写、别名或忽略大小写。
#### `AssemblyBuilder`（类型）

```cpp
class AssemblyBuilder {
```

类型 `AssemblyBuilder`：职责与用法见下列公开成员。

#### `AssemblyBuilder::AssemblyBuilder`（方法）

```cpp
AssemblyBuilder(String name, Int32 major = 1, Int32 minor = 0, Int32 build = 0, Int32 revision = 0) : assemblyName(std::move(name)) , versionMajor(major) , versionMinor(minor) , versionBuild(build) , versionRevision(revision)
```

创建程序集描述，并立即把版本号格式化为 `主:次:构建:修订` 文本（供 `.ver` 指令使用）。 只登记名称与版本；模块通过 DefineDynamicModule 追加，类型与方法在模块/类型上继续定义。

- 参数 `name`：程序集名，原样写入 `.assembly` 行；不校验标识符合法性。
- 参数 `major`：主版本号，默认 1；负数会原样输出（ilasm 会拒绝）。
- 参数 `minor`：次版本号，默认 0。
- 参数 `build`：内部版本号，默认 0。
- 参数 `revision`：修订号，默认 0。
- 说明：与 .NET 不同，这里没有强名称、公钥令牌、Culture 信息，因此输出的是最简 `.assembly` 头。
#### `AssemblyBuilder::Name`（方法）

```cpp
const String& Name() const noexcept
```

程序集名。

- 返回：构造时传入名字的常量引用。
#### `AssemblyBuilder::Version`（方法）

```cpp
const String& Version() const noexcept
```

版本号文本。

- 返回：形如 `1:0:0:0` 的字符串引用；构造时生成一次，之后不再变化。
#### `AssemblyBuilder::DefineDynamicModule`（方法）

```cpp
ModuleBuilder& DefineDynamicModule(const String& moduleName)
```

追加一个动态模块并返回其引用；一个程序集可含多个模块，输出时按追加顺序排列。

- 参数 `moduleName`：模块名，原样写入 `.module` 行，通常为文件名（如 `Demo.dll`）。
- 返回：容器内新模块的引用；容器扩容后失效，应即取即用。
#### `AssemblyBuilder::Modules`（方法）

```cpp
Collections::List<ModuleBuilder>& Modules() noexcept
```

模块表（追加顺序）。

- 返回：内部列表的可变引用。
#### `AssemblyBuilder::Modules`（方法）

```cpp
const Collections::List<ModuleBuilder>& Modules() const noexcept
```

模块表的只读视图。

- 返回：内部列表的常量引用。
#### `AssemblyBuilder::ToIlAsm`（方法）

```cpp
String ToIlAsm() const
```

把整个对象模型序列化成 ILAsm 源文本：先输出 `.assembly` 与 `.ver`， 再逐模块输出 `.module`，逐类型输出 `.class` 块（字段、方法、`.locals init`、`.maxstack`、指令体）。

- 返回：完整的 ILAsm 文本，行尾用 `\n`，可直接保存为 .il 交给 ilasm 汇编成 PE。
- 说明：纯字符串拼接：不加锁、不抛异常，也不校验模型自洽性（重复类型名、悬空的成员引用都会原样输出，由 ilasm 报错）。 复杂度与"类型数 × 成员数 + 指令字节数"成正比；每次调用都重新生成全文。
#### `AssemblyBuilder::SaveIlAsm`（方法）

```cpp
bool SaveIlAsm(const String& path) const
```

把 ToIlAsm() 的结果写入文本文件（覆盖写，不追加）。

- 参数 `path`：目标文件路径；父目录必须已存在，本函数不会创建目录。
- 返回：true 表示写入成功；目录缺失、无权限或磁盘错误时返回 false（不抛异常）。
- 说明：等价于 `IO::File::WriteAllText(path, ToIlAsm())`，因此每次调用都会重新生成全文。
## ASL/Reflection/Emit/ILGenerator.h

#### `OperandType`（类型）

```cpp
enum class OperandType : UInt8 {
```

类型 `OperandType`：职责与用法见下列公开成员。

#### `None`（枚举值）

```cpp
None = 0
```

枚举值 `None`。

#### `Int8`（枚举值）

```cpp
Int8
```

枚举值 `Int8`。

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

#### `Float32`（枚举值）

```cpp
Float32
```

枚举值 `Float32`。

#### `Float64`（枚举值）

```cpp
Float64
```

枚举值 `Float64`。

#### `String`（枚举值）

```cpp
String
```

枚举值 `String`。

#### `Type`（枚举值）

```cpp
Type
```

枚举值 `Type`。

#### `Field`（枚举值）

```cpp
Field
```

枚举值 `Field`。

#### `Method`（枚举值）

```cpp
Method
```

枚举值 `Method`。

#### `Signature`（枚举值）

```cpp
Signature
```

枚举值 `Signature`。

#### `Label`（枚举值）

```cpp
Label
```

枚举值 `Label`。

#### `Switch`（枚举值）

```cpp
Switch
```

枚举值 `Switch`。

#### `OpCode`（类型）

```cpp
struct OpCode {
```

类型 `OpCode`：职责与用法见下列公开成员。

#### `OpCode::name`（字段）

```cpp
const char* name = ""
```

指令助记符，如 `ldarg.0`、`callvirt`；用于反汇编和诊断，本身不参与字节编码。

#### `OpCode::value`（字段）

```cpp
UInt16 value = 0; // 单字节时高字节为 0；0xFE 前缀时高字节为 0xFE
```

字段 `value`：保存所属类型的状态。

#### `OpCode::operand`（字段）

```cpp
OperandType operand = OperandType::None
```

操作数种类，决定发射时必须选用哪个 `Emit` 重载；`None` 表示指令码后不跟任何字节。

#### `OpCode::stackBehaviourPop`（字段）

```cpp
Int8 stackBehaviourPop = 0; // 负数表示可变（-1 不精确统计）
```

字段 `stackBehaviourPop`：保存所属类型的状态。

#### `OpCode::stackBehaviourPush`（字段）

```cpp
Int8 stackBehaviourPush
```

该指令向求值栈压入的槽数；负数表示随方法签名而变，栈深统计时不精确处理。

#### `OpCode::IsTwoByte`（方法）

```cpp
bool IsTwoByte() const noexcept
```

判断是否为 0xFE 前缀的双字节指令，决定编码时是否先写一个前缀字节。

- 返回：高 8 位等于 0xFE 时返回 `true`；单字节指令返回 `false`。
#### `OpCode::Raw`（方法）

```cpp
UInt16 Raw() const noexcept
```

取未经拆分的原始指令码，用于直接编码和查表比较。

- 返回：返回 16 位原值：单字节指令仅低 8 位有效，双字节指令形如 `0xFE00 | opcode`。
#### `MakeOpCode`（方法）

```cpp
constexpr OpCode MakeOpCode(const char* name, UInt16 value, OperandType operand, Int8 pop = 0, Int8 push = 0) noexcept
```

命名空间级的构造辅助（类内静态成员初始化时不能用同类成员函数的默认参数）

#### `OpCodes`（类型）

```cpp
class OpCodes {
```

类型 `OpCodes`：职责与用法见下列公开成员。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Nop = MakeOpCode("nop", 0x00, OperandType::None)
```

空操作：不改变求值栈、无操作数；常用作分支目标占位或调试锚点。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Break = MakeOpCode("break", 0x01, OperandType::None)
```

断点指令：提示调试器在此中断，无操作数且对栈无影响；正常执行时等同空操作。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ret = MakeOpCode("ret", 0x2A, OperandType::None, -1, 0)
```

从当前方法返回：弹出数量由返回类型决定的返回值（void 时为零），方法体末尾应发射它。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Throw = MakeOpCode("throw", 0x7A, OperandType::None, 1, 0)
```

弹出栈顶异常对象并抛出；只负责发射指令，异常表需由写出端另行构建。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Rethrow = MakeOpCode("rethrow", 0xFE1A, OperandType::None)
```

重新抛出当前正在处理的异常：双字节指令，语义上要求处于 catch 块内，本库不建模异常块结构。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarg_0 = MakeOpCode("ldarg.0", 0x02, OperandType::None, 0, 1)
```

把第 0 个参数压入求值栈的紧凑形式，索引编码在指令码里，无后续操作数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarg_1 = MakeOpCode("ldarg.1", 0x03, OperandType::None, 0, 1)
```

把第 1 个参数压入求值栈的紧凑形式，适用于实例方法时对应第一个显式形参。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarg_2 = MakeOpCode("ldarg.2", 0x04, OperandType::None, 0, 1)
```

把第 2 个参数压入求值栈的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarg_3 = MakeOpCode("ldarg.3", 0x05, OperandType::None, 0, 1)
```

把第 3 个参数压入求值栈的紧凑形式；索引更大的参数需改用 `Ldarg_S` 或 `Ldarg`。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarg_S = MakeOpCode("ldarg.s", 0x0E, OperandType::Int8, 0, 1)
```

以 1 字节无符号索引加载参数，索引作为 Int32 操作数传给 `Emit`，可寻址 0 至 255。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarg = MakeOpCode("ldarg", 0xFE09, OperandType::Int16, 0, 1)
```

以 2 字节无符号索引加载参数的双字节指令，用于参数序号超过短形式范围的情形。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarga_S = MakeOpCode("ldarga.s", 0x0F, OperandType::Int8, 0, 1)
```

取参数的地址并压栈（1 字节索引），供按引用传递或改写参数使用。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldarga = MakeOpCode("ldarga", 0xFE0A, OperandType::Int16, 0, 1)
```

取参数的地址并压栈（2 字节索引），双字节指令版本。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Starg_S = MakeOpCode("starg.s", 0x10, OperandType::Int8, 1, 0)
```

弹出栈顶值写入 1 字节索引指定的参数；索引超出 0 至 255 时应换用 `Starg`。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Starg = MakeOpCode("starg", 0xFE0B, OperandType::Int16, 1, 0)
```

弹出栈顶值写入 2 字节索引指定的参数，双字节指令版本。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloc_0 = MakeOpCode("ldloc.0", 0x06, OperandType::None, 0, 1)
```

加载第 0 个局部变量的紧凑形式；槽位由 `DeclareLocal` 返回的 index 指定，无操作数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloc_1 = MakeOpCode("ldloc.1", 0x07, OperandType::None, 0, 1)
```

加载第 1 个局部变量的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloc_2 = MakeOpCode("ldloc.2", 0x08, OperandType::None, 0, 1)
```

加载第 2 个局部变量的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloc_3 = MakeOpCode("ldloc.3", 0x09, OperandType::None, 0, 1)
```

加载第 3 个局部变量的紧凑形式；更大的槽位需用带索引的操作数版本。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloc_S = MakeOpCode("ldloc.s", 0x11, OperandType::Int8, 0, 1)
```

以 1 字节索引加载局部变量，索引由 Int32 操作数传入，范围是 0 至 255。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloc = MakeOpCode("ldloc", 0xFE0C, OperandType::Int16, 0, 1)
```

以 2 字节索引加载局部变量的双字节指令，配合槽位大于 255 的局部变量。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloca_S = MakeOpCode("ldloca.s", 0x12, OperandType::Int8, 0, 1)
```

取局部变量的地址（1 字节索引）并压栈，常用于 `Initobj` 或按引用调用。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldloca = MakeOpCode("ldloca", 0xFE0D, OperandType::Int16, 0, 1)
```

取局部变量的地址（2 字节索引）并压栈，双字节指令版本。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stloc_0 = MakeOpCode("stloc.0", 0x0A, OperandType::None, 1, 0)
```

弹出栈顶值存入第 0 个局部变量的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stloc_1 = MakeOpCode("stloc.1", 0x0B, OperandType::None, 1, 0)
```

弹出栈顶值存入第 1 个局部变量的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stloc_2 = MakeOpCode("stloc.2", 0x0C, OperandType::None, 1, 0)
```

弹出栈顶值存入第 2 个局部变量的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stloc_3 = MakeOpCode("stloc.3", 0x0D, OperandType::None, 1, 0)
```

弹出栈顶值存入第 3 个局部变量的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stloc_S = MakeOpCode("stloc.s", 0x13, OperandType::Int8, 1, 0)
```

弹出栈顶值存入 1 字节索引指定的局部变量；索引应落在 0 至 255。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stloc = MakeOpCode("stloc", 0xFE0E, OperandType::Int16, 1, 0)
```

弹出栈顶值存入 2 字节索引指定的局部变量，双字节指令版本。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldnull = MakeOpCode("ldnull", 0x14, OperandType::None, 0, 1)
```

把空对象引用压入求值栈，无操作数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_M1 = MakeOpCode("ldc.i4.m1", 0x15, OperandType::None, 0, 1)
```

把 int32 常量 -1 压栈的紧凑形式，值直接编码在指令码中。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_0 = MakeOpCode("ldc.i4.0", 0x16, OperandType::None, 0, 1)
```

把 int32 常量 0 压栈的紧凑形式；常用作布尔 false 或默认整数值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_1 = MakeOpCode("ldc.i4.1", 0x17, OperandType::None, 0, 1)
```

把 int32 常量 1 压栈的紧凑形式；常用作布尔 true 或自增步长。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_2 = MakeOpCode("ldc.i4.2", 0x18, OperandType::None, 0, 1)
```

把 int32 常量 2 压栈的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_3 = MakeOpCode("ldc.i4.3", 0x19, OperandType::None, 0, 1)
```

把 int32 常量 3 压栈的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_4 = MakeOpCode("ldc.i4.4", 0x1A, OperandType::None, 0, 1)
```

把 int32 常量 4 压栈的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_5 = MakeOpCode("ldc.i4.5", 0x1B, OperandType::None, 0, 1)
```

把 int32 常量 5 压栈的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_6 = MakeOpCode("ldc.i4.6", 0x1C, OperandType::None, 0, 1)
```

把 int32 常量 6 压栈的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_7 = MakeOpCode("ldc.i4.7", 0x1D, OperandType::None, 0, 1)
```

把 int32 常量 7 压栈的紧凑形式。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_8 = MakeOpCode("ldc.i4.8", 0x1E, OperandType::None, 0, 1)
```

把 int32 常量 8 压栈的紧凑形式；超出 0 至 8 的值应改用短形式或完整立即数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4_S = MakeOpCode("ldc.i4.s", 0x1F, OperandType::Int8, 0, 1)
```

以 1 字节有符号立即数把 int32 压栈，运算前符号扩展到 32 位，取值范围 -128 至 127。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I4 = MakeOpCode("ldc.i4", 0x20, OperandType::Int32, 0, 1)
```

以 4 字节立即数把 int32 压栈，通过 `Emit` 的 Int32 重载传入。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_I8 = MakeOpCode("ldc.i8", 0x21, OperandType::Int64, 0, 1)
```

以 8 字节立即数把 int64 压栈，必须选用 `Emit` 的 Int64 重载以避免截断。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_R4 = MakeOpCode("ldc.r4", 0x22, OperandType::Float32, 0, 1)
```

把 IEEE 754 单精度常量压栈，双精度实参按位截断为 4 字节后写出。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldc_R8 = MakeOpCode("ldc.r8", 0x23, OperandType::Float64, 0, 1)
```

把 IEEE 754 双精度常量压栈，按 8 字节小端原样写出。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldstr = MakeOpCode("ldstr", 0x72, OperandType::String, 0, 1)
```

把字符串常量压栈；4 字节操作数是 #US 堆 token 的占位值，由程序集写出端回填。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Dup = MakeOpCode("dup", 0x25, OperandType::None, 1, 2)
```

复制栈顶元素并再次压栈，栈深净增 1；无操作数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Pop = MakeOpCode("pop", 0x26, OperandType::None, 1, 0)
```

丢弃栈顶元素，栈深净减 1；用于清理不再需要的中间值或返回值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Add = MakeOpCode("add", 0x58, OperandType::None, 2, 1)
```

弹出两个操作数求和并压回结果，栈顶先弹出者为右操作数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Sub = MakeOpCode("sub", 0x59, OperandType::None, 2, 1)
```

弹出两个操作数求差并压回结果，栈顶为右操作数（被减数在后）。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Mul = MakeOpCode("mul", 0x5A, OperandType::None, 2, 1)
```

弹出两个操作数求积并压回结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Div = MakeOpCode("div", 0x5B, OperandType::None, 2, 1)
```

有符号除法，栈顶为除数；除数为零时由运行时抛出异常。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Div_Un = MakeOpCode("div.un", 0x5C, OperandType::None, 2, 1)
```

无符号除法，两个操作数按无符号整数解释，栈顶为除数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Rem = MakeOpCode("rem", 0x5D, OperandType::None, 2, 1)
```

有符号取余，栈顶为除数；结果的符号跟随被除数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Rem_Un = MakeOpCode("rem.un", 0x5E, OperandType::None, 2, 1)
```

无符号取余，操作数按无符号整数解释。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode And = MakeOpCode("and", 0x5F, OperandType::None, 2, 1)
```

按位与：弹出两个整数，压回逐位相与的结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Or = MakeOpCode("or", 0x60, OperandType::None, 2, 1)
```

按位或：弹出两个整数，压回逐位相或的结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Xor = MakeOpCode("xor", 0x61, OperandType::None, 2, 1)
```

按位异或：弹出两个整数，压回逐位异或的结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Shl = MakeOpCode("shl", 0x62, OperandType::None, 2, 1)
```

左移：弹出被移位数与移位位数（栈顶），按无符号语义补零。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Shr = MakeOpCode("shr", 0x63, OperandType::None, 2, 1)
```

算术右移：弹出被移位数与位数（栈顶），高位复制符号位。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Shr_Un = MakeOpCode("shr.un", 0x64, OperandType::None, 2, 1)
```

逻辑右移：高位补零，适用于把有符号值当作无符号位模式处理。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Neg = MakeOpCode("neg", 0x65, OperandType::None, 1, 1)
```

一元取负：弹出一个数值，压回其相反数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Not = MakeOpCode("not", 0x66, OperandType::None, 1, 1)
```

一元按位取反：弹出一个整数，压回逐位翻转后的值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_I1 = MakeOpCode("conv.i1", 0x67, OperandType::None, 1, 1)
```

把栈顶数值截断为 1 字节有符号整数，再符号扩展为 int32 压栈。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_I2 = MakeOpCode("conv.i2", 0x68, OperandType::None, 1, 1)
```

把栈顶数值截断为 2 字节有符号整数，再符号扩展为 int32 压栈。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_I4 = MakeOpCode("conv.i4", 0x69, OperandType::None, 1, 1)
```

把栈顶数值转换为 4 字节 int32。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_I8 = MakeOpCode("conv.i8", 0x6A, OperandType::None, 1, 1)
```

把栈顶数值转换为 8 字节 int64。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_R4 = MakeOpCode("conv.r4", 0x6B, OperandType::None, 1, 1)
```

把栈顶数值转换为 4 字节 IEEE 单精度浮点数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_R8 = MakeOpCode("conv.r8", 0x6C, OperandType::None, 1, 1)
```

把栈顶数值转换为 8 字节 IEEE 双精度浮点数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_U4 = MakeOpCode("conv.u4", 0x6D, OperandType::None, 1, 1)
```

把栈顶数值转换为 4 字节无符号整数，结果仍按 int32 形式压栈。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_U8 = MakeOpCode("conv.u8", 0x6E, OperandType::None, 1, 1)
```

把栈顶数值转换为 8 字节无符号整数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Conv_R_Un = MakeOpCode("conv.r.un", 0x76, OperandType::None, 1, 1)
```

先把栈顶整数按无符号解释，再转换为浮点数。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ceq = MakeOpCode("ceq", 0xFE01, OperandType::None, 2, 1)
```

弹出两个值比较是否相等，压入 1 或 0；常紧接分支指令使用。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Cgt = MakeOpCode("cgt", 0xFE02, OperandType::None, 2, 1)
```

有符号大于比较，栈顶为右操作数，压入布尔结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Cgt_Un = MakeOpCode("cgt.un", 0xFE03, OperandType::None, 2, 1)
```

无符号或浮点无序情形下的大于比较，压入布尔结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Clt = MakeOpCode("clt", 0xFE04, OperandType::None, 2, 1)
```

有符号小于比较，栈顶为右操作数，压入布尔结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Clt_Un = MakeOpCode("clt.un", 0xFE05, OperandType::None, 2, 1)
```

无符号或浮点无序情形下的小于比较，压入布尔结果。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Br_S = MakeOpCode("br.s", 0x2B, OperandType::Label)
```

无条件短跳转；标签操作数先写占位位移，`ToBytes` 时按 `MarkLabel` 的位置回填。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Brfalse_S = MakeOpCode("brfalse.s", 0x2C, OperandType::Label, 1, 0)
```

弹出栈顶值，为 false、空引用或零时短跳转到标签；常用于条件取反的分支。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Brtrue_S = MakeOpCode("brtrue.s", 0x2D, OperandType::Label, 1, 0)
```

弹出栈顶值，为 true、非空或非零时短跳转到标签。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Beq_S = MakeOpCode("beq.s", 0x2E, OperandType::Label, 2, 0)
```

弹出两个值，相等时短跳转到标签。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bge_S = MakeOpCode("bge.s", 0x2F, OperandType::Label, 2, 0)
```

弹出两个值，有符号比较为左数大于等于右数时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bgt_S = MakeOpCode("bgt.s", 0x30, OperandType::Label, 2, 0)
```

弹出两个值，有符号大于时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ble_S = MakeOpCode("ble.s", 0x31, OperandType::Label, 2, 0)
```

弹出两个值，有符号小于等于时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Blt_S = MakeOpCode("blt.s", 0x32, OperandType::Label, 2, 0)
```

弹出两个值，有符号小于时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bne_Un_S = MakeOpCode("bne.un.s", 0x33, OperandType::Label, 2, 0)
```

弹出两个值，无符号或浮点无序比较为不等时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bge_Un_S = MakeOpCode("bge.un.s", 0x34, OperandType::Label, 2, 0)
```

弹出两个值，无符号大于等于时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bgt_Un_S = MakeOpCode("bgt.un.s", 0x35, OperandType::Label, 2, 0)
```

弹出两个值，无符号大于时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ble_Un_S = MakeOpCode("ble.un.s", 0x36, OperandType::Label, 2, 0)
```

弹出两个值，无符号小于等于时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Blt_Un_S = MakeOpCode("blt.un.s", 0x37, OperandType::Label, 2, 0)
```

弹出两个值，无符号小于时短跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Br = MakeOpCode("br", 0x38, OperandType::Label)
```

无条件长跳转，目标位移占 4 字节，适合跨越较大代码距离。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Brfalse = MakeOpCode("brfalse", 0x39, OperandType::Label, 1, 0)
```

弹出栈顶值，为 false、空引用或零时长跳转到标签。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Brtrue = MakeOpCode("brtrue", 0x3A, OperandType::Label, 1, 0)
```

弹出栈顶值，为 true、非空或非零时长跳转到标签。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Beq = MakeOpCode("beq", 0x3B, OperandType::Label, 2, 0)
```

弹出两个值，相等时长跳转到标签。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bge = MakeOpCode("bge", 0x3C, OperandType::Label, 2, 0)
```

弹出两个值，有符号大于等于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bgt = MakeOpCode("bgt", 0x3D, OperandType::Label, 2, 0)
```

弹出两个值，有符号大于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ble = MakeOpCode("ble", 0x3E, OperandType::Label, 2, 0)
```

弹出两个值，有符号小于等于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Blt = MakeOpCode("blt", 0x3F, OperandType::Label, 2, 0)
```

弹出两个值，有符号小于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bne_Un = MakeOpCode("bne.un", 0x40, OperandType::Label, 2, 0)
```

弹出两个值，无符号或浮点无序比较为不等时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bge_Un = MakeOpCode("bge.un", 0x41, OperandType::Label, 2, 0)
```

弹出两个值，无符号大于等于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Bgt_Un = MakeOpCode("bgt.un", 0x42, OperandType::Label, 2, 0)
```

弹出两个值，无符号大于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ble_Un = MakeOpCode("ble.un", 0x43, OperandType::Label, 2, 0)
```

弹出两个值，无符号小于等于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Blt_Un = MakeOpCode("blt.un", 0x44, OperandType::Label, 2, 0)
```

弹出两个值，无符号小于时长跳转。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Switch = MakeOpCode("switch", 0x45, OperandType::Switch, 1, 0)
```

从栈顶取出无符号索引，按跳转表选择目标标签；目标列表由 `EmitSwitch` 提供并逐个回填。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Call = MakeOpCode("call", 0x28, OperandType::Method, -1, -1)
```

调用 token 指定的方法：可调用静态或实例方法，不对接收者做空检查；成员 token 用 `EmitToken` 写入。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Callvirt = MakeOpCode("callvirt", 0x6F, OperandType::Method, -1, -1)
```

按对象实际类型分派虚方法调用，会先检查接收者是否为 null；参数和返回值个数由签名决定。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Calli = MakeOpCode("calli", 0x29, OperandType::Signature, -1, -1)
```

通过栈顶函数指针间接调用，签名 token 作为操作数，参数与返回个数依签名而变。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Newobj = MakeOpCode("newobj", 0x73, OperandType::Method, -1, 1)
```

调用构造函数分配并初始化对象，压入新对象引用；消耗的参数数量随构造函数签名变化。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldftn = MakeOpCode("ldftn", 0xFE06, OperandType::Method, 0, 1)
```

把方法的入口地址作为函数指针压栈，供 `Calli` 或委托构造使用。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldvirtftn = MakeOpCode("ldvirtftn", 0xFE07, OperandType::Method, 1, 1)
```

按栈顶对象的实际类型取出虚方法入口地址，弹出对象、压入函数指针。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldfld = MakeOpCode("ldfld", 0x7B, OperandType::Field, 1, 1)
```

弹出对象引用，压入 token 指定实例字段的值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldflda = MakeOpCode("ldflda", 0x7C, OperandType::Field, 1, 1)
```

弹出对象引用，压入实例字段的地址而非值，便于原地改写。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stfld = MakeOpCode("stfld", 0x7D, OperandType::Field, 2, 0)
```

依次弹出待写入的值和对象引用，把值存入 token 指定的实例字段。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldsfld = MakeOpCode("ldsfld", 0x7E, OperandType::Field, 0, 1)
```

压入 token 指定静态字段的值，不需要对象实例。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldsflda = MakeOpCode("ldsflda", 0x7F, OperandType::Field, 0, 1)
```

压入静态字段的地址，供按引用传递或直接改写。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stsfld = MakeOpCode("stsfld", 0x80, OperandType::Field, 1, 0)
```

弹出栈顶值写入 token 指定的静态字段。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Castclass = MakeOpCode("castclass", 0x74, OperandType::Type, 1, 1)
```

把栈顶对象引用强制转换为类型 token 指定的类型，失败抛异常，成功则压回引用。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Isinst = MakeOpCode("isinst", 0x75, OperandType::Type, 1, 1)
```

测试栈顶对象能否转换为指定类型：成功压回引用，失败压入空引用，不抛异常。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Box = MakeOpCode("box", 0x8C, OperandType::Type, 1, 1)
```

把 token 指定类型的值类型装箱为对象引用，压栈结果可供引用类型指令使用。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Unbox = MakeOpCode("unbox", 0x79, OperandType::Type, 1, 1)
```

把装箱对象拆箱为指向内部值的托管指针，不拷贝；常与 `Ldobj` 类指令配合。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Unbox_Any = MakeOpCode("unbox.any", 0xA5, OperandType::Type, 1, 1)
```

拆箱并把实际值拷贝到栈上，结果直接是目标类型的值而非地址。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Initobj = MakeOpCode("initobj", 0xFE15, OperandType::Type, 1, 0)
```

弹出栈顶地址，把该地址处的内存初始化为 token 指定类型的默认值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Newarr = MakeOpCode("newarr", 0x8D, OperandType::Type, 1, 1)
```

弹出元素个数，分配 token 指定元素类型的新数组并把数组引用压栈。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldlen = MakeOpCode("ldlen", 0x8E, OperandType::None, 1, 1)
```

弹出数组引用，压入元素个数（原生无符号整数），可配合 `Conv_I4` 使用。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldelema = MakeOpCode("ldelema", 0x8F, OperandType::Type, 2, 1)
```

依次弹出索引与数组引用，压入指定类型元素的地址，用于原地修改元素。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldelem_I4 = MakeOpCode("ldelem.i4", 0x94, OperandType::None, 2, 1)
```

依次弹出索引与数组引用，压入对应的 int32 元素值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldelem_I8 = MakeOpCode("ldelem.i8", 0x95, OperandType::None, 2, 1)
```

依次弹出索引与数组引用，压入对应的 int64 元素值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldelem_R8 = MakeOpCode("ldelem.r8", 0x99, OperandType::None, 2, 1)
```

依次弹出索引与数组引用，压入对应的双精度浮点元素值。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Ldelem_Ref = MakeOpCode("ldelem.ref", 0x9A, OperandType::None, 2, 1)
```

依次弹出索引与数组引用，压入对应的对象引用元素。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stelem_I4 = MakeOpCode("stelem.i4", 0x9E, OperandType::None, 3, 0)
```

依次弹出 int32 值、索引和数组引用，把值写入对应元素。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stelem_I8 = MakeOpCode("stelem.i8", 0x9F, OperandType::None, 3, 0)
```

依次弹出 int64 值、索引和数组引用，把值写入对应元素。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stelem_R8 = MakeOpCode("stelem.r8", 0xA1, OperandType::None, 3, 0)
```

依次弹出双精度浮点值、索引和数组引用，把值写入对应元素。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Stelem_Ref = MakeOpCode("stelem.ref", 0xA2, OperandType::None, 3, 0)
```

依次弹出对象引用、索引和数组引用，把引用写入对应元素。

#### `OpCodes::MakeOpCode`（方法）

```cpp
static constexpr OpCode Sizeof = MakeOpCode("sizeof", 0xFE1C, OperandType::Type, 0, 1)
```

压入 token 指定类型所占的字节数，结果按原生整数压栈。

#### `OpCodes::Find`（方法）

```cpp
static const OpCode* Find(const String& name)
```

按名字查表（供反汇编与测试使用）

- 参数 `name`：助记符字符串，如 `ldarg.0`；区分大小写且须与表中的写法完全一致。
- 返回：命中时返回表内静态条目的指针，其生命周期与程序相同；未找到返回 `nullptr`。
- 说明：对 `All()` 做线性扫描，时间复杂度 O(n)；仅用于反汇编和测试，不在发射热路径上。
#### `OpCodes::FindByValue`（方法）

```cpp
static const OpCode* FindByValue(UInt16 value)
```

按原始值查表

- 参数 `value`：原始 16 位指令码；双字节指令的高 8 位为 0xFE，例如 `0xFE1A`。
- 返回：命中时返回表中条目的指针，未找到返回 `nullptr`。
- 说明：同样为 O(n) 线性查找，适合校验解码结果而非逐字节解析。
#### `OpCodes::All`（方法）

```cpp
static const Collections::List<OpCode>& All()
```

全部指令（用于遍历）

- 返回：返回函数内静态指令表的常量引用，包含所有常用操作码且顺序与定义一致；调用方不得修改。
- 说明：静态局部只初始化一次，首次调用的线程安全由 C++ 静态局部变量规则保证。
#### `Label`（类型）

```cpp
struct Label {
```

类型 `Label`：职责与用法见下列公开成员。

#### `Label::id`（字段）

```cpp
SizeType id = InvalidIndex
```

标签编号，由 `DefineLabel` 分配；既是 `labelPositions` 的下标，也是分支补丁引用的键，`InvalidIndex` 表示未定义。

#### `Label::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断标签是否由 `DefineLabel` 分配过；默认构造的标签不可直接交给 `MarkLabel`。

- 返回：`id` 不等于 `InvalidIndex` 时返回 `true`。
#### `Label::operator`（方法）

```cpp
bool operator==(const Label& other) const noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `other`：输入参数 `other`。
- 返回：操作结果。
#### `LocalVariable`（类型）

```cpp
struct LocalVariable {
```

类型 `LocalVariable`：职责与用法见下列公开成员。

#### `LocalVariable::name`（字段）

```cpp
String name
```

可选的局部变量名，供调试与反汇编显示；允许为空串，不参与字节编码。

#### `LocalVariable::typeName`（字段）

```cpp
String typeName
```

局部变量的类型名，写出端据此生成局部变量签名；当前实现只记录、不校验。

#### `LocalVariable::index`（字段）

```cpp
Int32 index
```

局部变量槽位索引，从 0 开始分配，作为 `ldloc`/`stloc` 系列指令的操作数。

#### `ILGenerator`（类型）

```cpp
class ILGenerator {
```

类型 `ILGenerator`：职责与用法见下列公开成员。

#### `ILGenerator::ILGenerator`（方法）

```cpp
ILGenerator()
```

构造一个空的方法体生成器：指令缓冲、局部变量表和标签表均为空。

- 说明：分支与标签采用两阶段流程：发射时留占位，`ToBytes` 时统一回填；本类不构建 ECMA-335 异常表。
#### `ILGenerator::DeclareLocal`（方法）

```cpp
LocalVariable DeclareLocal(const String& typeName, const String& name = String())
```

在局部变量签名中追加一个槽位；槽位索引按调用顺序从 0 递增，且不与参数槽位混淆。

- 参数 `typeName`：局部变量的类型名，供写出端生成签名；本实现只记录、不校验合法性。
- 参数 `name`：可选的调试用变量名，可为空串；不参与字节编码。
- 返回：返回新分配的 `LocalVariable`，其 `index` 可直接作为 `ldloc`/`stloc` 的操作数。
#### `ILGenerator::Locals`（方法）

```cpp
const Collections::List<LocalVariable>& Locals() const noexcept
```

读取当前已声明的局部变量，列表顺序与槽位索引一致。

- 返回：返回内部列表的常量引用，生命周期与生成器相同；调用方不得修改。
#### `ILGenerator::DefineLabel`（方法）

```cpp
Label DefineLabel()
```

分配一个尚未标记位置的标签，同时登记占位偏移与未引用标志，供 `MarkLabel` 定位。

- 返回：返回有效的 `Label`；使用前须调用 `MarkLabel`，否则 `ToBytes` 会抛异常。
#### `ILGenerator::MarkLabel`（方法）

```cpp
void MarkLabel(Label label)
```

把标签绑定到当前字节偏移，即下一条将发射指令的起点；重复标记以最后一次为准。

- 参数 `label`：由 `DefineLabel` 返回的有效标签；无效或越界时抛 `ArgumentException`。
- 说明：只记录位置，不修改已发射的分支位移；回填统一延迟到 `ToBytes`。
#### `ILGenerator::Emit`（方法）

```cpp
void Emit(const OpCode& opcode)
```

发射无显式操作数的指令：标签操作数会自动分配占位标签，switch 则写入空跳转表。

- 参数 `opcode`：要发射的操作码；仅 `None`、`Label`、`Switch` 三类可用本重载。
- 说明：需整数、浮点、字符串或成员 token 时必须改用带参重载，否则抛 `ArgumentException`。
#### `ILGenerator::Emit`（方法）

```cpp
void Emit(const OpCode& opcode, Int32 operand)
```

发射操作码后紧跟整数操作数，按操作码宽度截断为 1、2 或 4 字节小端序。

- 参数 `opcode`：操作码，其 `operand` 应为 `Int8`、`Int16` 或 `Int32`。
- 参数 `operand`：整数值；超出目标宽度时高位被静默截断，调用方需自行保证范围。
- 说明：例如 `Ldc_I4_S` 只写低 8 位，`Ldc_I4` 写满 4 字节。
#### `ILGenerator::Emit`（方法）

```cpp
void Emit(const OpCode& opcode, Int64 operand)
```

发射操作码后紧跟 8 字节小端整数，用于 `Ldc_I8` 等 64 位立即数指令。

- 参数 `opcode`：期望 `Int64` 操作数的操作码。
- 参数 `operand`：按位写入的 64 位值，负数以补码形式编码。
#### `ILGenerator::Emit`（方法）

```cpp
void Emit(const OpCode& opcode, double operand)
```

发射浮点立即数：`Float32` 写 4 字节单精度，其余按 8 字节双精度小端位模式写出。

- 参数 `opcode`：操作码，决定立即数宽度；非 `Float32` 一律按双精度处理。
- 参数 `operand`：浮点值；单精度路径会先转换为 float，可能损失精度。
#### `ILGenerator::Emit`（方法）

```cpp
void Emit(const OpCode& opcode, const String& operand)
```

字符串操作数：#US 堆的偏移（这里先记占位值，由程序集写出端回填）

- 参数 `opcode`：字符串操作码，通常为 `Ldstr`。
- 参数 `operand`：字符串内容；相同内容复用同一堆索引，允许空串。
- 说明：写入的 token 为 `0x70000000` 与索引加一的按位或，写出端再替换为真实堆偏移。
#### `ILGenerator::EmitToken`（方法）

```cpp
void EmitToken(const OpCode& opcode, const String& memberReference)
```

成员引用（方法/字段/类型）：写入 4 字节 token，并记录引用

- 参数 `opcode`：成员引用类操作码，如 `Call`、`Ldfld`。
- 参数 `memberReference`：成员的文本标识；重复引用复用同一索引，不应为空。
- 说明：token 形如 `0x0A000000` 与索引加一的按位或，实际 MemberRef 行号由写出端回填。
#### `ILGenerator::Emit`（方法）

```cpp
void Emit(const OpCode& opcode, Label label)
```

发射带标签操作数的分支指令：写操作码后紧跟 4 字节占位位移，供 `ToBytes` 回填。

- 参数 `opcode`：分支类操作码，其 `operand` 应为 `Label`。
- 参数 `label`：目标标签；若无效，内部会分配一个占位标签供后续标记。
#### `ILGenerator::EmitSwitch`（方法）

```cpp
void EmitSwitch(const Collections::List<Label>& targets)
```

switch：分支数与目标标签

- 参数 `targets`：按 case 索引排列的目标标签列表；可为空（等价空 switch），每个标签都须在 `ToBytes` 前被标记。
- 说明：先写目标个数，再为每个目标登记补丁并写 4 字节占位，回填规则与普通分支一致。
#### `ILGenerator::ToBytes`（方法）

```cpp
Collections::List<Byte> ToBytes() const
```

编码成 IL 字节流；分支位移在这里回填

- 返回：返回回填后的字节列表副本，修改它不会改变生成器内部状态。
- 说明：位移按目标偏移减去补丁末尾计算，为相对值；标签已引用却从未标记时抛 `InvalidOperationException`。
#### `ILGenerator::Length`（方法）

```cpp
SizeType Length() const noexcept
```

已发射指令流的字节数，包含占位但尚未回填的分支位移。

- 返回：返回内部缓冲的长度；多次调用 `ToBytes` 不会改变该值。
#### `ILGenerator::Code`（方法）

```cpp
const Collections::List<Byte>& Code() const noexcept
```

读取尚未回填的指令缓冲，主要供调试和反汇编使用。

- 返回：返回内部字节列表的常量引用；需要可执行的最终字节流应调用 `ToBytes`。
#### `ILGenerator::Strings`（方法）

```cpp
const Collections::List<String>& Strings() const noexcept
```

读取已去重的字符串常量表，表中的位置减一即 token 中的索引。

- 返回：返回内部列表的常量引用，生命周期与生成器一致；调用方不得修改。
#### `ILGenerator::MemberReferences`（方法）

```cpp
const Collections::List<String>& MemberReferences() const noexcept
```

读取已去重的成员引用表，表中的位置减一即 token 中的索引。

- 返回：返回内部列表的常量引用，生命周期与生成器一致；调用方不得修改。
#### `ILGenerator::EstimateMaxStack`（方法）

```cpp
Int32 EstimateMaxStack() const noexcept
```

粗略的栈深度变化（用于自检：负值代表消耗）

- 返回：返回估算的峰值栈深，保底为 8；仅用于自检，不可替代方法头中的 maxstack 字段。
- 说明：逐指令按 pop/push 计数，可变操作数记为 0，故分支汇合处会低估；耗尽后从 0 重新累计。
#### `All`（方法）

```cpp
inline const Collections::List<OpCode>& OpCodes::All()
```

函数 `All`：按参数完成对应操作。

- 返回：操作结果。
#### `Find`（方法）

```cpp
inline const OpCode* OpCodes::Find(const String& name)
```

函数 `Find`：按参数完成对应操作。

- 参数 `name`：输入参数 `name`。
- 返回：操作结果。
#### `FindByValue`（方法）

```cpp
inline const OpCode* OpCodes::FindByValue(UInt16 value)
```

函数 `FindByValue`：按参数完成对应操作。

- 参数 `value`：输入参数 `value`。
- 返回：操作结果。
## ASL/Reflection/Metadata/MetadataAssembly.h

#### `MaxTypeCount`（字段）

```cpp
inline constexpr UInt32 MaxTypeCount = 65535
```

接受的 TypeDef 行数上限。真实程序集远小于此（CoreLib 约 3000 个类型）， 设上限是为了让畸形元数据在被展开成 TypeLayout 之前就被挡下。

#### `MaxNestingDepth`（字段）

```cpp
inline constexpr SizeType MaxNestingDepth = 32
```

嵌套/TypeRef 引用的最大回溯深度（防止畸形数据里的循环引用）。

#### `TypeLayout`（类型）

```cpp
struct TypeLayout {
```

一个类型定义（TypeDef 行）的解析结果。

#### `TypeLayout::Row`（字段）

```cpp
UInt32 Row = 0; ///< TypeDef 行号（1 基）
```

字段 `Row`：保存所属类型的状态。

#### `TypeLayout::Flags`（字段）

```cpp
UInt32 Flags = 0; ///< TypeAttributes 原始值
```

字段 `Flags`：保存所属类型的状态。

#### `TypeLayout::FirstMethod`（字段）

```cpp
UInt32 FirstMethod = 0; ///< 本类型第一个方法 RID
```

字段 `FirstMethod`：保存所属类型的状态。

#### `TypeLayout::LastMethod`（字段）

```cpp
UInt32 LastMethod = 0; ///< 本类型最后一个方法 RID（含）
```

字段 `LastMethod`：保存所属类型的状态。

#### `TypeLayout::FirstField`（字段）

```cpp
UInt32 FirstField = 0; ///< 本类型第一个字段 RID
```

字段 `FirstField`：保存所属类型的状态。

#### `TypeLayout::LastField`（字段）

```cpp
UInt32 LastField = 0; ///< 本类型最后一个字段 RID（含）
```

字段 `LastField`：保存所属类型的状态。

#### `TypeLayout::IsNested`（字段）

```cpp
bool IsNested = false; ///< 是否为嵌套类型
```

字段 `IsNested`：保存所属类型的状态。

#### `TypeLayout::EnclosingRow`（字段）

```cpp
UInt32 EnclosingRow = 0; ///< 外层类型行号（非嵌套为 0）
```

字段 `EnclosingRow`：保存所属类型的状态。

#### `MetadataAssembly`（类型）

```cpp
class MetadataAssembly {
```

程序集视图：把元数据表之间的关系展开成"类型 → 成员"。

- 说明：不拥有字节缓冲，寿命受传入的 `PeImage` 约束。
#### `MetadataAssembly::MetadataAssembly`（方法）

```cpp
MetadataAssembly()
```

提供 `MetadataAssembly` 相关的功能；具体语义见实现。

#### `MetadataAssembly::TryOpen`（方法）

```cpp
static bool TryOpen(const PeImage& pe, MetadataAssembly& out, String& error) noexcept
```

打开程序集。

- 参数 `pe`：已解析的 PE 映像。
- 参数 `out`：输出：程序集视图（失败时不修改）。
- 参数 `error`：输出：失败原因。
- 返回：成功时为 true。
#### `MetadataAssembly::Reader`（方法）

```cpp
const MetadataReader& Reader() const noexcept
```

底层读取器（需要签名 blob 等原始数据时用）。

- 返回：元数据读取器。
#### `MetadataAssembly::Name`（方法）

```cpp
const String& Name() const noexcept
```

程序集名（无 Assembly 表时为空）。

- 返回：名字。
#### `MetadataAssembly::Version`（方法）

```cpp
const String& Version() const noexcept
```

程序集版本（形如 "1.0.0.0"）。

- 返回：版本串。
#### `MetadataAssembly::TypeCount`（方法）

```cpp
SizeType TypeCount() const noexcept
```

类型个数。

- 返回：不含 <Module> 的类型数。
#### `MetadataAssembly::TypeAt`（方法）

```cpp
const TypeLayout& TypeAt(SizeType index) const noexcept
```

按下标取类型。

- 参数 `index`：下标。
- 返回：类型布局。
#### `MetadataAssembly::TryFindType`（方法）

```cpp
bool TryFindType(StringView fullName, SizeType& index) const
```

按全名查找类型。

- 参数 `fullName`："命名空间.类型" 或 "外层+内层"。
- 参数 `index`：输出：类型下标。
- 返回：找到时为 true。
- 说明：也接受只给简单名（例如 `"Circle"`）：此时返回第一个匹配的类型， 仅在确定没有重名时使用。
#### `MetadataAssembly::MethodNames`（方法）

```cpp
Collections::List<String> MethodNames(SizeType typeIndex) const
```

类型的方法名（含 .ctor / .cctor）。

- 参数 `typeIndex`：类型下标。
- 返回：方法名列表（按元数据顺序）。
#### `MetadataAssembly::FieldNames`（方法）

```cpp
Collections::List<String> FieldNames(SizeType typeIndex) const
```

类型的字段名。

- 参数 `typeIndex`：类型下标。
- 返回：字段名列表。
#### `MetadataAssembly::PropertyNames`（方法）

```cpp
Collections::List<String> PropertyNames(SizeType typeIndex) const
```

类型的属性名。

- 参数 `typeIndex`：类型下标。
- 返回：属性名列表。
#### `MetadataAssembly::EventNames`（方法）

```cpp
Collections::List<String> EventNames(SizeType typeIndex) const
```

类型的事件名。

- 参数 `typeIndex`：类型下标。
- 返回：事件名列表。
#### `MetadataAssembly::InterfaceNames`（方法）

```cpp
Collections::List<String> InterfaceNames(SizeType typeIndex) const
```

类型**直接声明**的接口全名。

- 参数 `typeIndex`：类型下标。
- 返回：接口全名列表。
- 说明：只取 InterfaceImpl 里 Class 指向本类型的行——不含基类已实现的接口， 与 `Type.GetInterfaces()` 的"含继承"语义不同（那边要做差集）。
#### `MetadataAssembly::NestedTypeNames`（方法）

```cpp
Collections::List<String> NestedTypeNames(SizeType typeIndex) const
```

嵌套类型名（简单名，不含外层）。

- 参数 `typeIndex`：类型下标。
- 返回：嵌套类型名列表。
#### `MetadataAssembly::TryGetPInvoke`（方法）

```cpp
bool TryGetPInvoke(UInt32 methodRow, String& target) const
```

方法是否为 P/Invoke，并给出 "dll!entry" 形式的目标。

- 参数 `methodRow`：MethodDef 行号。
- 参数 `target`：输出：目标串。
- 返回：是 P/Invoke 时为 true。
#### `MetadataAssembly::BuildTypeName`（方法）

```cpp
String BuildTypeName(TableKind kind, UInt32 row) const
```

把 TypeDefOrRef 编码索引指向的类型渲染成全名。

- 参数 `kind`：解码得到的表。
- 参数 `row`：行号。
- 返回：全名；TypeSpec 或无效引用返回空串。
## ASL/Reflection/Metadata/MetadataReader.h

#### `TableKind`（类型）

```cpp
enum class TableKind : UInt8 {
```

ECMA-335 II.22 定义的元数据表（编号即表索引）。

#### `Module`（枚举值）

```cpp
Module = 0,                 ///< 0x00 模块信息
```

枚举值 `Module`。

#### `TypeRef`（枚举值）

```cpp
TypeRef = 1,                ///< 0x01 外部类型引用
```

枚举值 `TypeRef`。

#### `TypeDef`（枚举值）

```cpp
TypeDef = 2,                ///< 0x02 类型定义
```

枚举值 `TypeDef`。

#### `FieldPtr`（枚举值）

```cpp
FieldPtr = 3,               ///< 0x03 字段指针（仅编辑时流）
```

枚举值 `FieldPtr`。

#### `Field`（枚举值）

```cpp
Field = 4,                  ///< 0x04 字段定义
```

枚举值 `Field`。

#### `MethodPtr`（枚举值）

```cpp
MethodPtr = 5,              ///< 0x05 方法指针（仅编辑时流）
```

枚举值 `MethodPtr`。

#### `MethodDef`（枚举值）

```cpp
MethodDef = 6,              ///< 0x06 方法定义
```

枚举值 `MethodDef`。

#### `ParamPtr`（枚举值）

```cpp
ParamPtr = 7,               ///< 0x07 参数指针（仅编辑时流）
```

枚举值 `ParamPtr`。

#### `Param`（枚举值）

```cpp
Param = 8,                  ///< 0x08 参数
```

枚举值 `Param`。

#### `InterfaceImpl`（枚举值）

```cpp
InterfaceImpl = 9,          ///< 0x09 接口实现
```

枚举值 `InterfaceImpl`。

#### `MemberRef`（枚举值）

```cpp
MemberRef = 10,             ///< 0x0A 成员引用
```

枚举值 `MemberRef`。

#### `Constant`（枚举值）

```cpp
Constant = 11,              ///< 0x0B 常量
```

枚举值 `Constant`。

#### `CustomAttribute`（枚举值）

```cpp
CustomAttribute = 12,       ///< 0x0C 自定义特性
```

枚举值 `CustomAttribute`。

#### `FieldMarshal`（枚举值）

```cpp
FieldMarshal = 13,          ///< 0x0D 字段封送
```

枚举值 `FieldMarshal`。

#### `DeclSecurity`（枚举值）

```cpp
DeclSecurity = 14,          ///< 0x0E 声明式安全
```

枚举值 `DeclSecurity`。

#### `ClassLayout`（枚举值）

```cpp
ClassLayout = 15,           ///< 0x0F 类型布局
```

枚举值 `ClassLayout`。

#### `FieldLayout`（枚举值）

```cpp
FieldLayout = 16,           ///< 0x10 字段布局
```

枚举值 `FieldLayout`。

#### `StandAloneSig`（枚举值）

```cpp
StandAloneSig = 17,         ///< 0x11 独立签名
```

枚举值 `StandAloneSig`。

#### `EventMap`（枚举值）

```cpp
EventMap = 18,              ///< 0x12 事件映射
```

枚举值 `EventMap`。

#### `EventPtr`（枚举值）

```cpp
EventPtr = 19,              ///< 0x13 事件指针
```

枚举值 `EventPtr`。

#### `Event`（枚举值）

```cpp
Event = 20,                 ///< 0x14 事件定义
```

枚举值 `Event`。

#### `PropertyMap`（枚举值）

```cpp
PropertyMap = 21,           ///< 0x15 属性映射
```

枚举值 `PropertyMap`。

#### `PropertyPtr`（枚举值）

```cpp
PropertyPtr = 22,           ///< 0x16 属性指针
```

枚举值 `PropertyPtr`。

#### `Property`（枚举值）

```cpp
Property = 23,              ///< 0x17 属性定义
```

枚举值 `Property`。

#### `MethodSemantics`（枚举值）

```cpp
MethodSemantics = 24,       ///< 0x18 方法语义
```

枚举值 `MethodSemantics`。

#### `MethodImpl`（枚举值）

```cpp
MethodImpl = 25,            ///< 0x19 方法实现
```

枚举值 `MethodImpl`。

#### `ModuleRef`（枚举值）

```cpp
ModuleRef = 26,             ///< 0x1A 模块引用
```

枚举值 `ModuleRef`。

#### `TypeSpec`（枚举值）

```cpp
TypeSpec = 27,              ///< 0x1B 类型规格
```

枚举值 `TypeSpec`。

#### `ImplMap`（枚举值）

```cpp
ImplMap = 28,               ///< 0x1C P/Invoke 映射
```

枚举值 `ImplMap`。

#### `FieldRVA`（枚举值）

```cpp
FieldRVA = 29,              ///< 0x1D 字段 RVA
```

枚举值 `FieldRVA`。

#### `EncLog`（枚举值）

```cpp
EncLog = 30,                ///< 0x1E 编辑并继续日志
```

枚举值 `EncLog`。

#### `EncMap`（枚举值）

```cpp
EncMap = 31,                ///< 0x1F 编辑并继续映射
```

枚举值 `EncMap`。

#### `Assembly`（枚举值）

```cpp
Assembly = 32,              ///< 0x20 程序集
```

枚举值 `Assembly`。

#### `AssemblyProcessor`（枚举值）

```cpp
AssemblyProcessor = 33,     ///< 0x21 程序集处理器
```

枚举值 `AssemblyProcessor`。

#### `AssemblyOS`（枚举值）

```cpp
AssemblyOS = 34,            ///< 0x22 程序集 OS
```

枚举值 `AssemblyOS`。

#### `AssemblyRef`（枚举值）

```cpp
AssemblyRef = 35,           ///< 0x23 程序集引用
```

枚举值 `AssemblyRef`。

#### `AssemblyRefProcessor`（枚举值）

```cpp
AssemblyRefProcessor = 36,  ///< 0x24 程序集引用处理器
```

枚举值 `AssemblyRefProcessor`。

#### `AssemblyRefOS`（枚举值）

```cpp
AssemblyRefOS = 37,         ///< 0x25 程序集引用 OS
```

枚举值 `AssemblyRefOS`。

#### `File`（枚举值）

```cpp
File = 38,                  ///< 0x26 文件
```

枚举值 `File`。

#### `ExportedType`（枚举值）

```cpp
ExportedType = 39,          ///< 0x27 导出类型
```

枚举值 `ExportedType`。

#### `ManifestResource`（枚举值）

```cpp
ManifestResource = 40,      ///< 0x28 清单资源
```

枚举值 `ManifestResource`。

#### `NestedClass`（枚举值）

```cpp
NestedClass = 41,           ///< 0x29 嵌套类
```

枚举值 `NestedClass`。

#### `GenericParam`（枚举值）

```cpp
GenericParam = 42,          ///< 0x2A 泛型参数
```

枚举值 `GenericParam`。

#### `MethodSpec`（枚举值）

```cpp
MethodSpec = 43,            ///< 0x2B 方法实例化
```

枚举值 `MethodSpec`。

#### `GenericParamConstraint`（枚举值）

```cpp
GenericParamConstraint = 44,///< 0x2C 泛型参数约束
```

枚举值 `GenericParamConstraint`。

#### `Count`（枚举值）

```cpp
Count = 45                  ///< 表的种数
```

枚举值 `Count`。

#### `ColumnKind`（类型）

```cpp
enum class ColumnKind : UInt8 {
```

列的类型（决定该列在行内占几个字节）。

#### `UInt16`（枚举值）

```cpp
UInt16 = 0,  ///< 固定 2 字节
```

枚举值 `UInt16`。

#### `UInt32`（枚举值）

```cpp
UInt32 = 1,  ///< 固定 4 字节
```

枚举值 `UInt32`。

#### `String`（枚举值）

```cpp
String = 2,  ///< #Strings 索引
```

枚举值 `String`。

#### `Guid`（枚举值）

```cpp
Guid = 3,    ///< #GUID 索引
```

枚举值 `Guid`。

#### `Blob`（枚举值）

```cpp
Blob = 4,    ///< #Blob 索引
```

枚举值 `Blob`。

#### `Table`（枚举值）

```cpp
Table = 5,   ///< 简单表索引
```

枚举值 `Table`。

#### `Coded`（枚举值）

```cpp
Coded = 6    ///< 编码索引（带 tag 位）
```

枚举值 `Coded`。

#### `ColumnDef`（类型）

```cpp
struct ColumnDef {
```

列定义。`Index` 在 `Table` / `Coded` 时才有效。

#### `TableDef`（类型）

```cpp
struct TableDef {
```

表定义（列数组 + 列数）。

#### `CodedIndexDef`（类型）

```cpp
struct CodedIndexDef {
```

编码索引定义（tag 位宽 + 候选表）。

#### `CodedIndexDef::Tables`（字段）

```cpp
UInt8 Tables[22]
```

每个 tag 对应的表索引。长度按候选最多的编码索引 （HasCustomAttribute，22 张表）取值，其余用 0xFF 填满。

#### `CodedIndex`（类型）

```cpp
enum class CodedIndex : UInt8 {
```

编码索引的种类（ECMA-335 II.24.2.6）。

#### `TypeDefOrRef`（枚举值）

```cpp
TypeDefOrRef = 0,           ///< TypeDef / TypeRef / TypeSpec
```

枚举值 `TypeDefOrRef`。

#### `HasConstant`（枚举值）

```cpp
HasConstant = 1,            ///< Field / Param / Property
```

枚举值 `HasConstant`。

#### `HasCustomAttribute`（枚举值）

```cpp
HasCustomAttribute = 2,     ///< 22 张表
```

枚举值 `HasCustomAttribute`。

#### `HasFieldMarshal`（枚举值）

```cpp
HasFieldMarshal = 3,        ///< Field / Param
```

枚举值 `HasFieldMarshal`。

#### `HasDeclSecurity`（枚举值）

```cpp
HasDeclSecurity = 4,        ///< TypeDef / MethodDef / Assembly
```

枚举值 `HasDeclSecurity`。

#### `MemberRefParent`（枚举值）

```cpp
MemberRefParent = 5,        ///< TypeDef / TypeRef / ModuleRef / MethodDef / TypeSpec
```

枚举值 `MemberRefParent`。

#### `HasSemantics`（枚举值）

```cpp
HasSemantics = 6,           ///< Event / Property
```

枚举值 `HasSemantics`。

#### `MethodDefOrRef`（枚举值）

```cpp
MethodDefOrRef = 7,         ///< MethodDef / MemberRef
```

枚举值 `MethodDefOrRef`。

#### `MemberForwarded`（枚举值）

```cpp
MemberForwarded = 8,        ///< Field / MethodDef
```

枚举值 `MemberForwarded`。

#### `Implementation`（枚举值）

```cpp
Implementation = 9,         ///< File / AssemblyRef / ExportedType
```

枚举值 `Implementation`。

#### `CustomAttributeType`（枚举值）

```cpp
CustomAttributeType = 10,   ///< 未用 / 未用 / MethodDef / MemberRef / 未用
```

枚举值 `CustomAttributeType`。

#### `ResolutionScope`（枚举值）

```cpp
ResolutionScope = 11,       ///< Module / ModuleRef / AssemblyRef / TypeRef
```

枚举值 `ResolutionScope`。

#### `TypeOrMethodDef`（枚举值）

```cpp
TypeOrMethodDef = 12,       ///< TypeDef / MethodDef
```

枚举值 `TypeOrMethodDef`。

#### `Count`（枚举值）

```cpp
Count = 13                  ///< 编码索引的种数
```

枚举值 `Count`。

#### `ModuleColumns`（字段）

```cpp
inline constexpr ColumnDef ModuleColumns[] = { { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Guid, 0 }, { ColumnKind::Guid, 0 }, { ColumnKind::Guid, 0 } }
```

Module 表列定义。

#### `FieldColumns`（字段）

```cpp
inline constexpr ColumnDef FieldColumns[] = { { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 } }
```

Field 表列定义。

#### `ParamColumns`（字段）

```cpp
inline constexpr ColumnDef ParamColumns[] = { { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 } }
```

Param 表列定义。

#### `StandAloneSigColumns`（字段）

```cpp
inline constexpr ColumnDef StandAloneSigColumns[] = { { ColumnKind::Blob, 0 } }
```

StandAloneSig 表列定义。

#### `PropertyColumns`（字段）

```cpp
inline constexpr ColumnDef PropertyColumns[] = { { ColumnKind::UInt16, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 } }
```

Property 表列定义。

#### `ModuleRefColumns`（字段）

```cpp
inline constexpr ColumnDef ModuleRefColumns[] = { { ColumnKind::String, 0 } }
```

ModuleRef 表列定义。

#### `TypeSpecColumns`（字段）

```cpp
inline constexpr ColumnDef TypeSpecColumns[] = { { ColumnKind::Blob, 0 } }
```

TypeSpec 表列定义。

#### `EncLogColumns`（字段）

```cpp
inline constexpr ColumnDef EncLogColumns[] = { { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 } }
```

EncLog 表列定义。

#### `EncMapColumns`（字段）

```cpp
inline constexpr ColumnDef EncMapColumns[] = { { ColumnKind::UInt32, 0 } }
```

EncMap 表列定义。

#### `AssemblyColumns`（字段）

```cpp
inline constexpr ColumnDef AssemblyColumns[] = { { ColumnKind::UInt32, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::Blob, 0 }, { ColumnKind::String, 0 }, { ColumnKind::String, 0 } }
```

Assembly 表列定义。

#### `AssemblyProcessorColumns`（字段）

```cpp
inline constexpr ColumnDef AssemblyProcessorColumns[] = { { ColumnKind::UInt32, 0 } }
```

AssemblyProcessor 表列定义。

#### `AssemblyOSColumns`（字段）

```cpp
inline constexpr ColumnDef AssemblyOSColumns[] = { { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::UInt32, 0 } }
```

AssemblyOS 表列定义。

#### `AssemblyRefColumns`（字段）

```cpp
inline constexpr ColumnDef AssemblyRefColumns[] = { { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt16, 0 }, { ColumnKind::UInt32, 0 }, { ColumnKind::Blob, 0 }, { ColumnKind::String, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 } }
```

AssemblyRef 表列定义。

#### `FileColumns`（字段）

```cpp
inline constexpr ColumnDef FileColumns[] = { { ColumnKind::UInt32, 0 }, { ColumnKind::String, 0 }, { ColumnKind::Blob, 0 } }
```

File 表列定义。

#### `MetadataSignature`（字段）

```cpp
inline constexpr UInt32 MetadataSignature = 0x424A5342
```

元数据根的签名 "BSJB"。

#### `MetadataReader`（类型）

```cpp
class MetadataReader {
```

ECMA-335 元数据的只读视图。

- 说明：不拥有字节缓冲——`PeImage` 或调用方传入的元数据块必须在存活期内有效。
#### `MetadataReader::MetadataReader`（方法）

```cpp
MetadataReader()
```

提供 `MetadataReader` 相关的功能；具体语义见实现。

#### `MetadataReader::TryCreate`（方法）

```cpp
static bool TryCreate(const PeImage& pe, MetadataReader& out, String& error) noexcept
```

从 PE 映像打开元数据（CLI 头 → 元数据根）。

- 参数 `pe`：已解析的 PE 映像。
- 参数 `out`：输出：读取器（失败时不修改）。
- 参数 `error`：输出：失败原因。
- 返回：成功时为 true。
#### `MetadataReader::TryCreate`（方法）

```cpp
static bool TryCreate(Collections::Span<const Byte> root, MetadataReader& out, String& error) noexcept
```

从元数据根（从 BSJB 签名开始）打开。

- 参数 `root`：元数据块。
- 参数 `out`：输出：读取器（失败时不修改）。
- 参数 `error`：输出：失败原因。
- 返回：成功时为 true。
#### `MetadataReader::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

解析是否成功。

- 返回：有效时为 true。
#### `MetadataReader::Version`（方法）

```cpp
const String& Version() const noexcept
```

元数据版本串（例如 "v4.0.30319"）。

- 返回：版本串。
#### `MetadataReader::StreamCount`（方法）

```cpp
SizeType StreamCount() const noexcept
```

流（堆）的个数。

- 返回：流的数量。
#### `MetadataReader::StreamName`（方法）

```cpp
const String& StreamName(SizeType index) const noexcept
```

流名。

- 参数 `index`：下标。
- 返回：流的名字。
#### `MetadataReader::StreamSize`（方法）

```cpp
UInt32 StreamSize(SizeType index) const noexcept
```

流大小。

- 参数 `index`：下标。
- 返回：字节数。
#### `MetadataReader::RowCount`（方法）

```cpp
UInt32 RowCount(TableKind kind) const noexcept
```

表流行数。

- 参数 `kind`：表。
- 返回：行数（无效表为 0）。
#### `MetadataReader::TotalRowCount`（方法）

```cpp
UInt64 TotalRowCount() const noexcept
```

表的总行数（全部表求和）。

- 返回：行数合计。
#### `MetadataReader::Cell`（方法）

```cpp
UInt32 Cell(TableKind kind, UInt32 row, UInt8 column) const noexcept
```

读一行的某一列（原始整数）。

- 参数 `kind`：表。
- 参数 `row`：行号，从 1 开始。
- 参数 `column`：列号，从 0 开始。
- 返回：列值；越界时返回 0。
#### `MetadataReader::GetString`（方法）

```cpp
String GetString(UInt32 index) const
```

#Strings 堆里的字符串。

- 参数 `index`：索引（0 表示空串）。
- 返回：字符串；越界时返回空串。
#### `MetadataReader::GetBlob`（方法）

```cpp
Collections::Span<const Byte> GetBlob(UInt32 index) const noexcept
```

#Blob 堆里的一段字节（已跳过压缩长度前缀）。

- 参数 `index`：索引（0 表示空 blob）。
- 返回：只读字节视图；越界时为空。
#### `MetadataReader::TryGetGuid`（方法）

```cpp
bool TryGetGuid(UInt32 index, Byte out[16]) const noexcept
```

#GUID 堆里的一项（16 字节）。

- 参数 `index`：索引（从 1 开始，0 表示全零）。
- 参数 `out`：输出：16 字节。
- 返回：读取成功时为 true。
#### `MetadataReader::DecodeCodedIndex`（方法）

```cpp
UInt32 DecodeCodedIndex(CodedIndex kind, UInt32 raw, TableKind& table) const noexcept
```

拆开编码索引：低位是 tag，其余是行号。

- 参数 `kind`：编码索引种类。
- 参数 `raw`：原始值。
- 参数 `table`：输出：目标表；非法 tag 时为 `TableKind::Count`。
- 返回：行号（从 1 开始；0 表示空引用）。
#### `MetadataReader::ColumnWidth`（方法）

```cpp
bool ColumnWidth(const ColumnDef& column, UInt32& width) const noexcept
```

列在行内的字节宽度。

- 参数 `column`：列定义。
- 参数 `width`：输出：2 或 4。
- 返回：列类型合法时为 true。
#### `MetadataReader::TableIndexSize`（方法）

```cpp
UInt32 TableIndexSize(TableKind kind) const noexcept
```

简单表索引的宽度。

- 参数 `kind`：目标表。
- 返回：2 或 4。
#### `MetadataReader::CodedIndexSize`（方法）

```cpp
UInt32 CodedIndexSize(CodedIndex kind) const noexcept
```

编码索引的宽度（按候选表的最大行数决定）。

- 参数 `kind`：编码索引种类。
- 返回：2 或 4。
#### `MetadataReader::RowSize`（方法）

```cpp
UInt32 RowSize(TableKind kind) const noexcept
```

一行占多少字节。

- 参数 `kind`：表。
- 返回：行宽。
#### `MetadataReader::TableOffset`（方法）

```cpp
UInt32 TableOffset(TableKind kind) const noexcept
```

某表第一行的字节偏移（相对元数据根）。

- 参数 `kind`：表。
- 返回：偏移；该表没有行时为 0。
## ASL/Reflection/Metadata/PeImage.h

#### `SectionHeader`（类型）

```cpp
struct SectionHeader {
```

PE 节表项（对应 IMAGE_SECTION_HEADER）。

#### `SectionHeader::Name`（字段）

```cpp
char Name[9] = {}; ///< 8 字节名 + 结尾 0（不保证可打印）
```

字段 `Name`：保存所属类型的状态。

#### `SectionHeader::VirtualSize`（字段）

```cpp
UInt32 VirtualSize = 0; ///< 加载后的实际大小
```

字段 `VirtualSize`：保存所属类型的状态。

#### `SectionHeader::VirtualAddress`（字段）

```cpp
UInt32 VirtualAddress = 0; ///< 加载后的 RVA
```

字段 `VirtualAddress`：保存所属类型的状态。

#### `SectionHeader::SizeOfRawData`（字段）

```cpp
UInt32 SizeOfRawData = 0; ///< 文件中的原始大小（按 FileAlignment 对齐）
```

字段 `SizeOfRawData`：保存所属类型的状态。

#### `SectionHeader::PointerToRawData`（字段）

```cpp
UInt32 PointerToRawData = 0; ///< 文件偏移
```

字段 `PointerToRawData`：保存所属类型的状态。

#### `SectionHeader::Characteristics`（字段）

```cpp
UInt32 Characteristics = 0; ///< 节属性
```

字段 `Characteristics`：保存所属类型的状态。

#### `PeImage`（类型）

```cpp
class PeImage {
```

PE 映像的只读视图。

- 说明：不拥有字节缓冲：`image` 必须在 `PeImage` 存活期间保持有效。 这与 .NET 的 `PEReader` 一致（它同样只是包装一个 `Stream` 或数组）。
#### `PeImage::CliHeaderDirectoryIndex`（字段）

```cpp
static constexpr UInt32 CliHeaderDirectoryIndex = 14
```

PE 数据目录里 CLI 头的索引。

#### `PeImage::PeImage`（方法）

```cpp
PeImage()
```

提供 `PeImage` 相关的功能；具体语义见实现。

#### `PeImage::TryOpen`（方法）

```cpp
static bool TryOpen(Collections::Span<const Byte> image, PeImage& out, String& error) noexcept
```

校验并解析 PE 映像。

- 参数 `image`：完整的文件字节。
- 参数 `out`：输出：解析结果（失败时不修改）。
- 参数 `error`：输出：失败原因。
- 返回：成功时为 true。
#### `PeImage::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

解析是否成功。

- 返回：有效时为 true。
#### `PeImage::Machine`（方法）

```cpp
UInt16 Machine() const noexcept
```

COFF Machine 字段（0x8664 = x64，0x14C = x86，0xAA64 = ARM64）。

- 返回：机器类型。
#### `PeImage::SectionCount`（方法）

```cpp
UInt16 SectionCount() const noexcept
```

节数量。

- 返回：节的个数。
#### `PeImage::IsPe32Plus`（方法）

```cpp
bool IsPe32Plus() const noexcept
```

是否为 PE32+（64 位可选头）。

- 返回：PE32+ 时为 true。
#### `PeImage::Characteristics`（方法）

```cpp
UInt16 Characteristics() const noexcept
```

COFF Characteristics 标志（0x0002 = 可执行，0x2000 = DLL）。

- 返回：标志位。
#### `PeImage::Section`（方法）

```cpp
const SectionHeader& Section(SizeType index) const noexcept
```

节表项。

- 参数 `index`：下标，必须小于 `SectionCount()`。
- 返回：节头。
#### `PeImage::HasCliHeader`（方法）

```cpp
bool HasCliHeader() const noexcept
```

是否带 CLI 头（即是否托管程序集）。

- 返回：有 CLI 头时为 true。
#### `PeImage::CliHeaderOffset`（方法）

```cpp
Int32 CliHeaderOffset() const noexcept
```

CLI 头在文件中的偏移；没有时为 -1。

- 返回：文件偏移。
#### `PeImage::Image`（方法）

```cpp
Collections::Span<const Byte> Image() const noexcept
```

原始映像。

- 返回：只读字节视图。
#### `PeImage::TryRvaToOffset`（方法）

```cpp
bool TryRvaToOffset(UInt32 rva, UInt32& offset) const noexcept
```

RVA → 文件偏移。

- 参数 `rva`：相对虚拟地址。
- 参数 `offset`：输出：文件偏移。
- 返回：映射成功时为 true。
- 说明：只按 `SizeOfRawData` 判定，且要求 RVA 落在节的原始数据范围内—— 未初始化数据的尾部（`VirtualSize > SizeOfRawData` 的部分）在文件里 没有对应字节，会返回 false 而不是给出一个看似合理的偏移。
#### `PeImage::ReadUInt16At`（方法）

```cpp
UInt16 ReadUInt16At(UInt32 offset) const noexcept
```

读 UInt16（小端）。

- 参数 `offset`：文件偏移。
- 返回：读到的值；越界时返回 0。
#### `PeImage::ReadUInt32At`（方法）

```cpp
UInt32 ReadUInt32At(UInt32 offset) const noexcept
```

读 UInt32（小端）。

- 参数 `offset`：文件偏移。
- 返回：读到的值；越界时返回 0。
#### `PeImage::ReadUInt64At`（方法）

```cpp
UInt64 ReadUInt64At(UInt32 offset) const noexcept
```

读 UInt64（小端）。

- 参数 `offset`：文件偏移。
- 返回：读到的值；越界时返回 0。
#### `PeImage::CheckRange`（方法）

```cpp
bool CheckRange(UInt32 offset, UInt32 length) const noexcept
```

检查 [offset, offset+length) 是否落在映像内。

- 参数 `offset`：偏移。
- 参数 `length`：长度。
- 返回：完全落在映像内时为 true。