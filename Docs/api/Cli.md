# ASL API 参考 · Cli

> 本页由 `tools/ApiDocGen.py` 从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 1 |
| 方法 / 函数 | 15 |
| 字段 | 0 |
| 枚举值 | 0 |
| 符号总数 | 16 |
| 已文档化 | 16 |

## 头文件

- `Extension/Cli/ArgumentParser.h`

## Extension/Cli/ArgumentParser.h

#### `ArgumentParser`（类型）

```cpp
class ArgumentParser final {
```

命令行解析器。

#### `ArgumentParser::ArgumentParser`（方法）

```cpp
ArgumentParser()
```

构造空解析器。

#### `ArgumentParser::SetProgramName`（方法）

```cpp
ArgumentParser& SetProgramName(const String& name)
```

设置帮助文本里显示的程序名。

- 参数 `name`：程序名。
- 返回：自身引用，便于链式调用。
#### `ArgumentParser::AddOption`（方法）

```cpp
ArgumentParser& AddOption(const String& longName, char shortName, const String& description, const String& defaultValue = String(), bool required = false)
```

注册一个需要取值的选项。

- 参数 `longName`：长名字（不含 --）。
- 参数 `shortName`：短名字字符；传 '\0' 表示没有短名字。
- 参数 `description`：帮助文本里的一行说明。
- 参数 `defaultValue`：未出现时 Get() 返回的默认值。
- 参数 `required`：是否必须出现。
- 返回：自身引用，便于链式调用。
#### `ArgumentParser::AddFlag`（方法）

```cpp
ArgumentParser& AddFlag(const String& longName, char shortName, const String& description)
```

注册一个布尔开关。

- 参数 `longName`：长名字（不含 --）。
- 参数 `shortName`：短名字字符；传 '\0' 表示没有短名字。
- 参数 `description`：帮助文本里的一行说明。
- 返回：自身引用，便于链式调用。
#### `ArgumentParser::AddPositional`（方法）

```cpp
ArgumentParser& AddPositional(const String& name, const String& description, bool required = false)
```

注册一个位置参数。

- 参数 `name`：位置参数名（供 Positional() 查询）。
- 参数 `description`：帮助文本里的一行说明。
- 参数 `required`：是否必须出现。
- 返回：自身引用，便于链式调用。
#### `ArgumentParser::Parse`（方法）

```cpp
bool Parse(const Collections::List<String>& arguments, String& error)
```

解析参数列表（不含程序名）。

- 参数 `arguments`：参数 token 列表。
- 参数 `error`：输出参数；失败时写入原因。
- 返回：解析成功时返回 true。
#### `ArgumentParser::Parse`（方法）

```cpp
bool Parse(int argc, const char* const* argv, String& error)
```

解析 main 的 argc/argv；argv[0] 作为程序名并跳过。

- 参数 `argc`：参数个数。
- 参数 `argv`：参数数组。
- 参数 `error`：输出参数；失败时写入原因。
- 返回：解析成功时返回 true。
#### `ArgumentParser::Has`（方法）

```cpp
bool Has(const String& name) const
```

判断选项是否出现过。

- 参数 `name`：长名字。
- 返回：出现过返回 true。
#### `ArgumentParser::Get`（方法）

```cpp
String Get(const String& name, const String& defaultValue = String()) const
```

取选项的第一个值；未出现时回退到注册的默认值或传入默认值。

- 参数 `name`：长名字。
- 参数 `defaultValue`：都没有时返回的兜底值。
- 返回：选项值字符串。
#### `ArgumentParser::GetMany`（方法）

```cpp
Collections::List<String> GetMany(const String& name) const
```

取选项出现过的所有值（按命令行顺序）。

- 参数 `name`：长名字。
- 返回：值列表；未出现时为空。
#### `ArgumentParser::TryGetInt`（方法）

```cpp
bool TryGetInt(const String& name, Int64& result) const
```

把选项值解析成 64 位整数（要求整串都是合法数字）。

- 参数 `name`：长名字。
- 参数 `result`：输出参数。
- 返回：值存在且完整解析成功时返回 true。
#### `ArgumentParser::TryGetDouble`（方法）

```cpp
bool TryGetDouble(const String& name, double& result) const
```

把选项值解析成 double（要求整串都是合法数字）。

- 参数 `name`：长名字。
- 参数 `result`：输出参数。
- 返回：值存在且完整解析成功时返回 true。
#### `ArgumentParser::Positionals`（方法）

```cpp
Collections::List<String> Positionals() const
```

取所有位置参数。

- 返回：位置参数列表。
#### `ArgumentParser::Positional`（方法）

```cpp
String Positional(const String& name, const String& defaultValue = String()) const
```

按注册名取位置参数。

- 参数 `name`：AddPositional 时使用的名字。
- 参数 `defaultValue`：不存在时返回的兜底值。
- 返回：位置参数值。
#### `ArgumentParser::HelpText`（方法）

```cpp
String HelpText() const
```

生成帮助文本（Usage + 选项 + 位置参数）。

- 返回：多行帮助文本。