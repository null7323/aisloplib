# ASL API 参考 · Node

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 6 |
| 方法 / 函数 | 35 |
| 字段 | 4 |
| 枚举值 | 4 |
| 符号总数 | 49 |
| 已文档化 | 49 |

## 头文件

- `Bridge/Node/NodeBridge.h`

## Bridge/Node/NodeBridge.h

#### `NapiValue`（别名）

```cpp
using NapiValue = void*
```

N-API 值句柄（不透明指针）。

#### `NapiStatus`（类型）

```cpp
enum NapiStatus : Int32 {
```

N-API 状态码（与 node_api.h 一致）。

#### `NapiOk`（枚举值）

```cpp
NapiOk = 0
```

成功。

#### `NapiInvalidType`（枚举值）

```cpp
NapiInvalidType = 6
```

类型不匹配。

#### `NapiPendingException`（枚举值）

```cpp
NapiPendingException = 10
```

JavaScript 抛出异常。

#### `NapiInvalidEnv`（枚举值）

```cpp
NapiInvalidEnv = 9
```

端点已销毁。

#### `NapiModule`（类型）

```cpp
struct NapiModule final {
```

N-API 模块注册结构（与 napi_module 布局一致）。

#### `NapiModule::version`（字段）

```cpp
int version = 1
```

ABI 版本，固定 1。

#### `NapiModule::flags`（字段）

```cpp
int flags
```

保留字段。

#### `NapiModule::NapiValue`（方法）

```cpp
NapiValue (*init)(NapiEnv, NapiValue) = nullptr
```

模块初始化函数。

#### `NapiModule::filename`（字段）

```cpp
const char* filename = nullptr
```

模块文件名。

#### `NapiModule::moduleHandle`（字段）

```cpp
void* moduleHandle = nullptr
```

模块导出对象句柄地址。

#### `NodeNapiApi`（类型）

```cpp
struct NodeNapiApi final {
```

按名称动态解析的 N-API 函数表。

#### `NodeNapiApi::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部函数指针。

#### `NodeNapiApi::Resolve`（方法）

```cpp
bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
```

从已加载的 Node 动态库解析 N-API 符号。

- 参数 `library`：已加载库。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `NodeNapiApi::Ready`（方法）

```cpp
bool Ready() const noexcept
```

API 是否就绪。

- 返回：getVersion 非空返回 true。
#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getVersion)(NapiEnv, Int32*) = nullptr
```

查询 N-API 版本。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getNull)(NapiEnv, NapiValue*) = nullptr
```

取 null。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getBoolean)(NapiEnv, bool, NapiValue*) = nullptr
```

取布尔。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*createInt64)(NapiEnv, Int64, NapiValue*) = nullptr
```

创建整数。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*createDouble)(NapiEnv, double, NapiValue*) = nullptr
```

创建浮点。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*createStringUtf8)(NapiEnv, const char*, std::size_t, NapiValue*) = nullptr
```

创建 UTF-8 字符串。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getValueInt64)(NapiEnv, NapiValue, Int64*) = nullptr
```

读取整数。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getValueDouble)(NapiEnv, NapiValue, double*) = nullptr
```

读取浮点。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getValueBool)(NapiEnv, NapiValue, bool*) = nullptr
```

读取布尔。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getValueStringUtf8)(NapiEnv, NapiValue, char*, std::size_t, std::size_t*) = nullptr
```

读取 UTF-8 字符串。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*createArray)(NapiEnv, NapiValue*) = nullptr
```

创建数组。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getArrayLength)(NapiEnv, NapiValue, UInt32*) = nullptr
```

取数组长度。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getElement)(NapiEnv, NapiValue, UInt32, NapiValue*) = nullptr
```

读取数组元素。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*setElement)(NapiEnv, NapiValue, UInt32, NapiValue) = nullptr
```

写入数组元素。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*createObject)(NapiEnv, NapiValue*) = nullptr
```

创建对象。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*setNamedProperty)(NapiEnv, NapiValue, const char*, NapiValue) = nullptr
```

设置对象属性。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getNamedProperty)(NapiEnv, NapiValue, const char*, NapiValue*) = nullptr
```

读取对象属性。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getPropertyNames)(NapiEnv, NapiValue, NapiValue*) = nullptr
```

取得属性名数组。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*isExceptionPending)(NapiEnv, bool*) = nullptr
```

查询是否存在待处理异常。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getAndClearLastException)(NapiEnv, NapiValue*) = nullptr
```

取出并清空异常。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*throwError)(NapiEnv, const char*, const char*) = nullptr
```

抛出 Error。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*getCbInfo)(NapiEnv, NapiValue, std::size_t*, NapiValue*, void**, std::size_t*) = nullptr
```

读取回调参数。

#### `NodeNapiApi::Int32`（方法）

```cpp
Int32 (*createFunction)(NapiEnv, const char*, std::size_t, NapiValue (*)(NapiEnv, NapiValue), void*, NapiValue*) = nullptr
```

创建 JS 函数。

#### `NodeNapiApi::void`（方法）

```cpp
void (*moduleRegister)(NapiModule*) = nullptr
```

注册插件模块。

#### `NodeValueMarshaller`（类型）

```cpp
class NodeValueMarshaller final {
```

N-API 值 ↔ BridgeValue 编组器。

#### `NodeValueMarshaller::NodeValueMarshaller`（方法）

```cpp
NodeValueMarshaller(const NodeNapiApi& api, NapiEnv env) noexcept : api_(&api), env_(env)
```

构造编组器。

- 参数 `api`：N-API 函数表。
- 参数 `env`：N-API 环境。
#### `NodeValueMarshaller::ToBridge`（方法）

```cpp
bool ToBridge(NapiValue value, BridgeValue& output, BridgeError& error) const
```

把 N-API 值转为 BridgeValue。

- 参数 `value`：JS 值。
- 参数 `output`：输出中立值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `NodeValueMarshaller::FromBridge`（方法）

```cpp
bool FromBridge(const BridgeValue& value, NapiValue& output, BridgeError& error) const
```

把 BridgeValue 转为 N-API 值。

- 参数 `value`：源中立值。
- 参数 `output`：输出 JS 值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `NodeValueMarshaller::SameValue`（方法）

```cpp
bool SameValue(NapiValue left, NapiValue right) const noexcept
```

判定两个 N-API 值是否严格相等（用于键类型判断）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：相等返回 true。
#### `NodeAddonBridge`（类型）

```cpp
class NodeAddonBridge final {
```

N-API 插件桥：把 BridgeRegistry 导出为 JS 函数 bridge_call/bridge_list。

#### `NodeAddonBridge::Bind`（方法）

```cpp
void Bind(BridgeRegistry& registry) noexcept
```

设置要导出的注册表。

- 参数 `registry`：注册表引用（须比插件活得久）。
#### `NodeAddonBridge::Registry`（方法）

```cpp
BridgeRegistry* Registry() const noexcept
```

取得绑定的注册表。

- 返回：注册表指针。
#### `NodeAddonBridge::CreateExports`（方法）

```cpp
bool CreateExports(const NodeNapiApi& api, NapiEnv env, NapiValue& exports, BridgeError& error)
```

生成 N-API 插件初始化函数，供 napi_module_register 使用。

- 参数 `api`：已解析的 N-API 函数表。
- 参数 `exports`：输出模块导出对象。
- 参数 `error`：错误输出。
- 返回：成功返回 true。