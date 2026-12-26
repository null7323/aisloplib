# ASL API 参考 · Internal

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 2 |
| 类型 / 别名 | 1 |
| 方法 / 函数 | 4 |
| 字段 | 0 |
| 枚举值 | 0 |
| 符号总数 | 5 |
| 已文档化 | 5 |

## 头文件

- `ASL/Internal/InternalBitsPerfKernels.h`
- `ASL/Internal/WindowsAnsiMapping.h`

## ASL/Internal/InternalBitsPerfKernels.h

#### `InternalBitsPerfKernels`（类型）

```cpp
class InternalBitsPerfKernels final {
```

内部位与哈希基础设施。

#### `InternalBitsPerfKernels::InternalBitsPerfKernels`（方法）

```cpp
InternalBitsPerfKernels()
```

静态类，禁止实例化。

#### `InternalBitsPerfKernels::InternalBitsPerfKernelsPopCountWords`（方法）

```cpp
static SizeType InternalBitsPerfKernelsPopCountWords(const UInt64* words, SizeType count) noexcept
```

批量 64 位字置位统计（AVX2 半字节查表 + SWAR 兜底，对比逐位循环）。

- 参数 `words`：64 位字数组。
- 参数 `count`：字个数。
- 返回：置位总数。
#### `InternalBitsPerfKernels::InternalBitsPerfKernelsHash64`（方法）

```cpp
static UInt64 InternalBitsPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `InternalBitsPerfKernels::InternalBitsPerfKernelsTrailingZeros64`（方法）

```cpp
static int InternalBitsPerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。