# ASL API 参考 · Go

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 2 |
| 方法 / 函数 | 2 |
| 字段 | 0 |
| 枚举值 | 0 |
| 符号总数 | 4 |
| 已文档化 | 4 |

## 头文件

- `Bridge/Go/GoBridge.h`

## Bridge/Go/GoBridge.h

#### `GoAbiMapper`（类型）

```cpp
class GoAbiMapper final {
```

中立值到 Go 类型的静态映射。

#### `GoAbiMapper::GoType`（方法）

```cpp
static const char* GoType(BridgeValueKind kind) noexcept
```

取得类型对应的 Go 表示名。

- 参数 `kind`：BridgeValueKind。
- 返回：Go 类型文本。
#### `GoBindingEmitter`（类型）

```cpp
class GoBindingEmitter final {
```

从 BridgeRegistry 生成 Go cgo 绑定源码。

#### `GoBindingEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry)
```

生成 Go 源文件文本。

- 参数 `registry`：函数注册表。
- 返回：UTF-8 Go 源码。