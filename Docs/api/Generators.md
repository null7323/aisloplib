# ASL API 参考 · Generators

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 4 |
| 方法 / 函数 | 4 |
| 字段 | 0 |
| 枚举值 | 0 |
| 符号总数 | 8 |
| 已文档化 | 8 |

## 头文件

- `Bridge/Generators/BindingGenerators.h`

## Bridge/Generators/BindingGenerators.h

#### `PythonBindingEmitter`（类型）

```cpp
class PythonBindingEmitter final {
```

生成 Python ctypes 绑定源码。

#### `PythonBindingEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry, const String& libraryName = String("asl_bridge"))
```

生成 Python 模块源码。

- 参数 `registry`：函数注册表。
- 参数 `libraryName`：共享库文件名。
- 返回：UTF-8 Python 源码。
#### `NodeBindingEmitter`（类型）

```cpp
class NodeBindingEmitter final {
```

生成 Node.js ffi-napi 绑定源码。

#### `NodeBindingEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry)
```

生成 JavaScript 模块源码。

- 参数 `registry`：函数注册表。
- 返回：UTF-8 JavaScript 源码。
#### `LuaBindingEmitter`（类型）

```cpp
class LuaBindingEmitter final {
```

生成 Lua FFI 绑定源码（LuaJIT FFI）。

#### `LuaBindingEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry)
```

生成 Lua 模块源码。

- 参数 `registry`：函数注册表。
- 返回：UTF-8 Lua 源码。
#### `SchemaEmitter`（类型）

```cpp
class SchemaEmitter final {
```

把注册表导出为 JSON 接口清单（供外部工具生成绑定）。

#### `SchemaEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry)
```

生成注册表清单 JSON。

- 参数 `registry`：函数注册表。
- 返回：UTF-8 JSON 文本。