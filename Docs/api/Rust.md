# ASL API 参考 · Rust

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 5 |
| 方法 / 函数 | 6 |
| 字段 | 0 |
| 枚举值 | 0 |
| 符号总数 | 11 |
| 已文档化 | 11 |

## 头文件

- `Bridge/Rust/RustBridge.h`

## Bridge/Rust/RustBridge.h

#### `RustJsonExport`（别名）

```cpp
using RustJsonExport = std::int32_t (*)(const char* argsJson, char** outJson)
```

Rust cdylib 导出的 JSON 调用签名。

#### `RustFreeExport`（别名）

```cpp
using RustFreeExport = void (*)(char*)
```

Rust cdylib 导出的字符串释放签名。

#### `RustAbiMapper`（类型）

```cpp
class RustAbiMapper final {
```

中立值类型到 Rust FFI 类型的静态映射。

#### `RustAbiMapper::RustType`（方法）

```cpp
static const char* RustType(BridgeValueKind kind) noexcept
```

取得类型对应的 Rust 表示名。

- 参数 `kind`：BridgeValueKind。
- 返回：Rust 类型文本。
#### `RustAbiMapper::CAbiType`（方法）

```cpp
static const char* CAbiType(BridgeValueKind kind) noexcept
```

取得类型对应的 C ABI 表示名。

- 参数 `kind`：BridgeValueKind。
- 返回：C 类型文本。
#### `RustFunction`（类型）

```cpp
class RustFunction final {
```

调用 Rust cdylib 导出函数的安全封装。

#### `RustFunction::RustFunction`（方法）

```cpp
RustFunction(RustJsonExport invoke, RustFreeExport freeText = nullptr) noexcept : invoke_(invoke), free_(freeText)
```

包装导出函数指针。

- 参数 `invoke`：JSON 调用入口。
- 参数 `freeText`：Rust 侧释放入口。
#### `RustFunction::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断是否可调用。

- 返回：入口非空返回 true。
#### `RustFunction::Call`（方法）

```cpp
bool Call(const BridgeValue* args, SizeType count, BridgeValue& output, BridgeError& error) const
```

以 BridgeValue 参数调用 Rust 函数。

- 参数 `args`：参数数组。
- 参数 `count`：参数个数。
- 参数 `output`：输出值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `RustBindingEmitter`（类型）

```cpp
class RustBindingEmitter final {
```

从 BridgeRegistry 生成 Rust extern "C" 绑定源码。

#### `RustBindingEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry)
```

生成 Rust 源文件文本。

- 参数 `registry`：函数注册表。
- 返回：UTF-8 Rust 源码。