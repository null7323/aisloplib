# ASL API 参考 · DotNet

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 10 |
| 方法 / 函数 | 12 |
| 字段 | 3 |
| 枚举值 | 0 |
| 符号总数 | 25 |
| 已文档化 | 25 |

## 头文件

- `Bridge/DotNet/DotNetBridge.h`

## Bridge/DotNet/DotNetBridge.h

#### `ManagedJsonExport`（别名）

```cpp
using ManagedJsonExport = std::int32_t (*)(const char* argsJson, char** outJson)
```

NativeAOT 导出的 JSON 调用签名（返回 0 表示成功）。

#### `ManagedFreeExport`（别名）

```cpp
using ManagedFreeExport = void (*)(char*)
```

把 managed 导出函数释放的 JSON 文本释放掉的签名。

#### `HostFxrInitialize`（别名）

```cpp
using HostFxrInitialize = std::int32_t (*)(const char*, void*, void*, void**)
```

hostfxr 初始化函数签名。

#### `HostFxrGetDelegate`（别名）

```cpp
using HostFxrGetDelegate = std::int32_t (*)(void*, std::int32_t, void**)
```

hostfxr 获取运行时委托签名。

#### `HostFxrClose`（别名）

```cpp
using HostFxrClose = void (*)(void*)
```

hostfxr 关闭签名。

#### `LoadAssemblyAndGetFunctionPointer`（别名）

```cpp
using LoadAssemblyAndGetFunctionPointer = std::int32_t (*)( const char*, const char*, const char*, const char*, void*, void**)
```

load_assembly_and_get_function_pointer 委托签名。

#### `DotNetHostApi`（类型）

```cpp
struct DotNetHostApi final {
```

动态解析的 hostfxr API 表。

#### `DotNetHostApi::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部函数指针。

#### `DotNetHostApi::Resolve`（方法）

```cpp
bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
```

从 hostfxr 动态库解析符号。

- 参数 `library`：已加载库。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `DotNetHostApi::initializeForRuntimeConfig`（字段）

```cpp
HostFxrInitialize initializeForRuntimeConfig = nullptr
```

初始化上下文。

#### `DotNetHostApi::getRuntimeDelegate`（字段）

```cpp
HostFxrGetDelegate getRuntimeDelegate = nullptr
```

获取运行时委托。

#### `DotNetHostApi::close`（字段）

```cpp
HostFxrClose close = nullptr
```

关闭上下文。

#### `DotNetFunction`（类型）

```cpp
class DotNetFunction final {
```

调用 NativeAOT 导出函数的安全封装。

#### `DotNetFunction::DotNetFunction`（方法）

```cpp
DotNetFunction(ManagedJsonExport invoke, ManagedFreeExport freeText = nullptr) noexcept : invoke_(invoke), free_(freeText)
```

包装托管导出函数与配套释放函数。

- 参数 `invoke`：JSON 调用入口。
- 参数 `freeText`：返回文本释放函数（可为 nullptr，此时使用 std::free）。
#### `DotNetFunction::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断是否可调用。

- 返回：入口非空返回 true。
#### `DotNetFunction::Call`（方法）

```cpp
bool Call(const BridgeValue* args, SizeType count, BridgeValue& output, BridgeError& error) const
```

以 BridgeValue 参数调用托管函数。

- 参数 `args`：参数数组。
- 参数 `count`：参数个数。
- 参数 `output`：输出返回值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `DotNetHost`（类型）

```cpp
class DotNetHost final {
```

.NET hostfxr 宿主加载器（用于嵌入 CoreCLR 取委托）。

#### `DotNetHost::~DotNetHost`（方法）

```cpp
~DotNetHost()
```

析构时关闭 hostfxr 上下文。

#### `DotNetHost::DotNetHost`（方法）

```cpp
DotNetHost(const DotNetHost&)
```

禁止拷贝。

#### `DotNetHost::operator`（方法）

```cpp
DotNetHost& operator=(const DotNetHost&)
```

禁止拷贝赋值。

#### `DotNetHost::Initialize`（方法）

```cpp
bool Initialize(const String& runtimeConfigPath, BridgeError& error)
```

加载 hostfxr 并按 runtimeconfig.json 初始化运行时。

- 参数 `runtimeConfigPath`：runtimeconfig.json 路径。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `DotNetHost::Shutdown`（方法）

```cpp
void Shutdown()
```

关闭运行时上下文。

#### `DotNetHost::GetAssemblyLoader`（方法）

```cpp
LoadAssemblyAndGetFunctionPointer GetAssemblyLoader(BridgeError& error)
```

取得 load_assembly_and_get_function_pointer 委托。

- 参数 `error`：输出错误。
- 返回：委托函数指针；失败返回 nullptr。
#### `CSharpBindingEmitter`（类型）

```cpp
class CSharpBindingEmitter final {
```

从函数注册表生成 C# P/Invoke 与调用封装源码。

#### `CSharpBindingEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry, const String& className = String("AslBridge"))
```

生成完整 C# 源文件文本。

- 参数 `registry`：函数注册表。
- 参数 `className`：生成的静态类名。
- 返回：UTF-8 C# 源码。