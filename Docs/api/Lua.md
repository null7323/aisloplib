# ASL API 参考 · Lua

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 4 |
| 方法 / 函数 | 46 |
| 字段 | 0 |
| 枚举值 | 9 |
| 符号总数 | 59 |
| 已文档化 | 59 |

## 头文件

- `Bridge/Lua/LuaBridge.h`

## Bridge/Lua/LuaBridge.h

#### `LuaCFunction`（别名）

```cpp
using LuaCFunction = int (*)(LuaState)
```

Lua C 闭包签名。

#### `LuaTypeCode`（类型）

```cpp
enum LuaTypeCode : Int32 {
```

Lua 5.4 基础类型常量（与 lua.h 一致）。

#### `LuaTypeNil`（枚举值）

```cpp
LuaTypeNil = 0
```

nil 类型。

#### `LuaTypeBoolean`（枚举值）

```cpp
LuaTypeBoolean = 1
```

布尔类型。

#### `LuaTypeLightUserdata`（枚举值）

```cpp
LuaTypeLightUserdata = 2
```

轻量用户数据。

#### `LuaTypeNumber`（枚举值）

```cpp
LuaTypeNumber = 3
```

数值类型（Lua 5.4 统一为 number）。

#### `LuaTypeString`（枚举值）

```cpp
LuaTypeString = 4
```

字符串类型。

#### `LuaTypeTable`（枚举值）

```cpp
LuaTypeTable = 5
```

表类型。

#### `LuaTypeFunction`（枚举值）

```cpp
LuaTypeFunction = 6
```

函数类型。

#### `LuaTypeUserdata`（枚举值）

```cpp
LuaTypeUserdata = 7
```

完整用户数据。

#### `LuaTypeThread`（枚举值）

```cpp
LuaTypeThread = 8
```

线程类型。

#### `LuaApi`（类型）

```cpp
struct LuaApi final {
```

动态解析的 Lua 5.4 C API 函数表。

#### `LuaApi::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部函数指针。

#### `LuaApi::Resolve`（方法）

```cpp
bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
```

从动态库解析所需符号。

- 参数 `library`：已加载的 Lua 动态库。
- 参数 `error`：输出错误。
- 返回：全部符号解析成功返回 true。
#### `LuaApi::Pop`（方法）

```cpp
void Pop(LuaState state, int count) const noexcept
```

弹出 n 个栈值（等价于 lua_pop 宏）。

- 参数 `state`：Lua 状态机。
- 参数 `count`：要弹出的元素个数。
#### `LuaApi::Ready`（方法）

```cpp
bool Ready() const noexcept
```

API 是否就绪。

- 返回：newState 非空返回 true。
#### `LuaApi::LuaState`（方法）

```cpp
LuaState (*newState)() = nullptr
```

创建状态机。

#### `LuaApi::void`（方法）

```cpp
void (*close)(LuaState) = nullptr
```

关闭状态机。

#### `LuaApi::void`（方法）

```cpp
void (*openLibs)(LuaState) = nullptr
```

加载标准库。

#### `LuaApi::int`（方法）

```cpp
int (*loadString)(LuaState, const char*) = nullptr
```

加载源码字符串为函数。

#### `LuaApi::int`（方法）

```cpp
int (*pcallk)(LuaState, int, int, int, void*, void*) = nullptr
```

保护调用（Lua 5.4 导出 lua_pcallk，第 4/5 参数为 continuation 与上下文）。

#### `LuaApi::void`（方法）

```cpp
void (*getGlobal)(LuaState, const char*) = nullptr
```

读取全局变量。

#### `LuaApi::void`（方法）

```cpp
void (*setGlobal)(LuaState, const char*) = nullptr
```

设置全局变量。

#### `LuaApi::void`（方法）

```cpp
void (*pushNil)(LuaState) = nullptr
```

压入 nil。

#### `LuaApi::void`（方法）

```cpp
void (*pushBoolean)(LuaState, int) = nullptr
```

压入布尔。

#### `LuaApi::void`（方法）

```cpp
void (*pushInteger)(LuaState, long long) = nullptr
```

压入整数。

#### `LuaApi::void`（方法）

```cpp
void (*pushNumber)(LuaState, double) = nullptr
```

压入浮点。

#### `LuaApi::void`（方法）

```cpp
void (*createTable)(LuaState, int, int) = nullptr
```

创建表。

#### `LuaApi::void`（方法）

```cpp
void (*rawSetI)(LuaState, int, long long) = nullptr
```

按整数键写表。

#### `LuaApi::void`（方法）

```cpp
void (*rawSet)(LuaState, int) = nullptr
```

按键写表（弹出键和值）。

#### `LuaApi::void`（方法）

```cpp
void (*rawGetI)(LuaState, int, long long) = nullptr
```

按整数键读表。

#### `LuaApi::void`（方法）

```cpp
void (*rawGet)(LuaState, int) = nullptr
```

按键读表（弹出键、压入值）。

#### `LuaApi::void`（方法）

```cpp
void (*pushValue)(LuaState, int) = nullptr
```

复制栈顶值。

#### `LuaApi::void`（方法）

```cpp
void (*setTop)(LuaState, int) = nullptr
```

设置栈高度。

#### `LuaApi::int`（方法）

```cpp
int (*getTop)(LuaState) = nullptr
```

取栈高度。

#### `LuaApi::int`（方法）

```cpp
int (*type)(LuaState, int) = nullptr
```

取栈值类型。

#### `LuaApi::int`（方法）

```cpp
int (*toBoolean)(LuaState, int) = nullptr
```

转为布尔。

#### `LuaApi::long`（方法）

```cpp
long long (*toIntegerX)(LuaState, int, int*) = nullptr
```

转为整数（带成功标记）。

#### `LuaApi::double`（方法）

```cpp
double (*toNumberX)(LuaState, int, int*) = nullptr
```

转为浮点（带成功标记）。

#### `LuaApi::size_t`（方法）

```cpp
std::size_t (*rawLen)(LuaState, int) = nullptr
```

取表/字符串长度。

#### `LuaApi::int`（方法）

```cpp
int (*next)(LuaState, int) = nullptr
```

遍历表。

#### `LuaApi::void`（方法）

```cpp
void (*pushCClosure)(LuaState, LuaCFunction, int) = nullptr
```

压入 C 闭包。

#### `LuaRuntime`（类型）

```cpp
class LuaRuntime final {
```

Lua 运行时：动态加载、双向编组与宿主函数导出。

#### `LuaRuntime::LuaRuntime`（方法）

```cpp
LuaRuntime()
```

构造未初始化的运行时。

#### `LuaRuntime::~LuaRuntime`（方法）

```cpp
~LuaRuntime()
```

析构时关闭 Lua 状态机并卸载库。

#### `LuaRuntime::LuaRuntime`（方法）

```cpp
LuaRuntime(const LuaRuntime&)
```

禁止拷贝。

#### `LuaRuntime::operator`（方法）

```cpp
LuaRuntime& operator=(const LuaRuntime&)
```

禁止拷贝赋值。

#### `LuaRuntime::Initialize`（方法）

```cpp
bool Initialize(BridgeError& error)
```

加载 Lua 动态库并创建状态机。

- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `LuaRuntime::Shutdown`（方法）

```cpp
void Shutdown()
```

关闭状态机并卸载动态库。

#### `LuaRuntime::IsInitialized`（方法）

```cpp
bool IsInitialized() const noexcept
```

判断是否已初始化。

- 返回：状态机非空返回 true。
#### `LuaRuntime::State`（方法）

```cpp
LuaState State() const noexcept
```

取得 Lua 状态机指针。

- 返回：LuaState 指针。
#### `LuaRuntime::Limits`（方法）

```cpp
const BridgeLimits& Limits() const noexcept
```

取得资源上限。

- 返回：上限配置。
#### `LuaRuntime::SetLimits`（方法）

```cpp
void SetLimits(const BridgeLimits& limits) noexcept
```

设置资源上限。

- 参数 `limits`：新上限。
#### `LuaRuntime::Exec`（方法）

```cpp
bool Exec(const String& source, BridgeError& error)
```

执行 Lua 源码语句。

- 参数 `source`：UTF-8 Lua 源码。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `LuaRuntime::Eval`（方法）

```cpp
bool Eval(const String& expression, BridgeValue& output, BridgeError& error)
```

求值 Lua 表达式（包装为 return 表达式）。

- 参数 `expression`：Lua 表达式。
- 参数 `output`：输出值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `LuaRuntime::Call`（方法）

```cpp
bool Call(const String& functionName, const BridgeValue* args, SizeType count, BridgeValue& output, BridgeError& error)
```

调用 Lua 全局函数。

- 参数 `functionName`：全局函数名。
- 参数 `args`：BridgeValue 参数数组。
- 参数 `count`：参数个数。
- 参数 `output`：输出返回值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `LuaRuntime::FromStack`（方法）

```cpp
bool FromStack(int index, BridgeValue& output, BridgeError& error) const
```

把 Lua 栈顶值编组为 BridgeValue。

- 参数 `index`：栈下标（支持负数）。
- 参数 `output`：输出值。
- 参数 `error`：输出错误。
- 返回：转换成功返回 true。
#### `LuaRuntime::PushValue`（方法）

```cpp
bool PushValue(const BridgeValue& value, BridgeError& error) const
```

把 BridgeValue 压入 Lua 栈。

- 参数 `value`：源中立值。
- 参数 `error`：输出错误。
- 返回：压栈成功返回 true。
#### `LuaRuntime::InstallHostFunctions`（方法）

```cpp
bool InstallHostFunctions(const BridgeRegistry& registry)
```

向 Lua 全局表安装 bridge_call / bridge_list（Lua 可直接调用 ASL 函数）。

- 参数 `registry`：要导出的函数注册表（须比运行时活得久）。
- 返回：安装成功返回 true。