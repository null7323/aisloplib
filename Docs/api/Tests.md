# ASL API 参考 · Tests

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 1 |
| 方法 / 函数 | 3 |
| 字段 | 2 |
| 枚举值 | 0 |
| 符号总数 | 6 |
| 已文档化 | 6 |

## 头文件

- `Extension/Tests/ExTestsCommon.h`

## Extension/Tests/ExTestsCommon.h

#### `Checks`（字段）

```cpp
extern int Checks
```

累计检查次数。

#### `Failures`（字段）

```cpp
extern int Failures
```

累计失败次数。

#### `TestFn`（别名）

```cpp
using TestFn = void (*)()
```

单个独立测试函数签名。

#### `Registry`（方法）

```cpp
std::vector<TestFn>& Registry()
```

取得全部已注册测试函数。

- 返回：测试函数向量引用。
#### `Register`（方法）

```cpp
void Register(TestFn fn)
```

注册一个测试函数。

- 参数 `fn`：测试函数指针。
#### `Check`（方法）

```cpp
void Check(bool condition, const char* expression, const char* file, int line)
```

记录一次断言结果。

- 参数 `condition`：断言条件。
- 参数 `expression`：断言表达式文本。
- 参数 `file`：源文件路径。
- 参数 `line`：行号。