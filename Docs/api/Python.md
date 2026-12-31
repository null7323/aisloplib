# ASL API 参考 · Python

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 8 |
| 方法 / 函数 | 79 |
| 字段 | 7 |
| 枚举值 | 0 |
| 符号总数 | 94 |
| 已文档化 | 94 |

## 头文件

- `Bridge/Python/PythonBridge.h`

## Bridge/Python/PythonBridge.h

#### `PyThreadStateRef`（别名）

```cpp
using PyThreadStateRef = void*
```

CPython 线程状态指针类型。

#### `PyGILState`（别名）

```cpp
using PyGILState = int
```

CPython GIL 状态类型。

#### `PyMethodDef`（类型）

```cpp
struct PyMethodDef {
```

CPython PyMethodDef 结构（布局与 CPython 一致）。

#### `PyMethodDef::name`（字段）

```cpp
const char* name
```

方法名。

#### `PyMethodDef::PyObjectRef`（方法）

```cpp
PyObjectRef (*method)(PyObjectRef self, PyObjectRef args)
```

方法实现函数指针。

#### `PyMethodDef::flags`（字段）

```cpp
int flags
```

标志位（METH_VARARGS = 1）。

#### `PyMethodDef::doc`（字段）

```cpp
const char* doc
```

文档字符串。

#### `PythonApi`（类型）

```cpp
struct PythonApi final {
```

按名称动态解析的 CPython C API 函数表。

#### `PythonApi::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部函数指针。

#### `PythonApi::Resolve`（方法）

```cpp
bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
```

从已加载动态库解析所需符号；缺失任一必要符号返回 false。

- 参数 `library`：已加载的 CPython 动态库。
- 参数 `error`：输出错误信息。
- 返回：解析成功返回 true。
#### `PythonApi::Ready`（方法）

```cpp
bool Ready() const noexcept
```

解释器是否可用。

- 返回：必要符号全部解析返回 true。
#### `PythonApi::int`（方法）

```cpp
int (*initializeEx)(int) = nullptr
```

初始化解释器。

- 参数 `initsigs`：是否安装信号处理器。
#### `PythonApi::int`（方法）

```cpp
int (*finalizeEx)() = nullptr
```

终止解释器。

#### `PythonApi::int`（方法）

```cpp
int (*isInitialized)() = nullptr
```

查询解释器是否已初始化。

#### `PythonApi::PyThreadStateRef`（方法）

```cpp
PyThreadStateRef (*saveThread)() = nullptr
```

保存当前线程状态并释放 GIL。

#### `PythonApi::void`（方法）

```cpp
void (*restoreThread)(PyThreadStateRef) = nullptr
```

恢复线程状态并持有 GIL。

#### `PythonApi::PyGILState`（方法）

```cpp
PyGILState (*gilEnsure)() = nullptr
```

获取 GIL。

#### `PythonApi::void`（方法）

```cpp
void (*gilRelease)(PyGILState) = nullptr
```

释放 GIL。

#### `PythonApi::int`（方法）

```cpp
int (*runSimpleString)(const char*) = nullptr
```

执行 Python 源码文本。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*runString)(const char*, int, PyObjectRef, PyObjectRef) = nullptr
```

以 eval/file 模式运行源码并返回对象。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*importAddModule)(const char*) = nullptr
```

获取内建模块（返回借用引用）。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*moduleGetDict)(PyObjectRef) = nullptr
```

获取模块字典（返回借用引用）。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*moduleNew)(const char*) = nullptr
```

创建模块对象。

#### `PythonApi::int`（方法）

```cpp
int (*moduleAddObject)(PyObjectRef, const char*, PyObjectRef) = nullptr
```

向模块添加对象（转移引用）。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*cFunctionNewEx)(PyMethodDef*, PyObjectRef, PyObjectRef) = nullptr
```

创建 C 函数对象。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*dictNew)() = nullptr
```

创建字典。

#### `PythonApi::int`（方法）

```cpp
int (*dictSetItemString)(PyObjectRef, const char*, PyObjectRef) = nullptr
```

设置字典字符串键。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*dictGetItemString)(PyObjectRef, const char*) = nullptr
```

读取字典字符串键（借用引用）。

#### `PythonApi::int`（方法）

```cpp
int (*dictNext)(PyObjectRef, std::ptrdiff_t*, PyObjectRef*, PyObjectRef*) = nullptr
```

遍历字典。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*listNew)(std::ptrdiff_t) = nullptr
```

创建列表。

#### `PythonApi::int`（方法）

```cpp
int (*listSetItem)(PyObjectRef, std::ptrdiff_t, PyObjectRef) = nullptr
```

设置列表元素（转移引用）。

#### `PythonApi::ptrdiff_t`（方法）

```cpp
std::ptrdiff_t (*listGetSize)(PyObjectRef) = nullptr
```

列表长度函数。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*listGetItem)(PyObjectRef, std::ptrdiff_t) = nullptr
```

列表元素函数（借用引用）。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*tupleNew)(std::ptrdiff_t) = nullptr
```

创建元组。

#### `PythonApi::int`（方法）

```cpp
int (*tupleSetItem)(PyObjectRef, std::ptrdiff_t, PyObjectRef) = nullptr
```

设置元组元素（转移引用）。

#### `PythonApi::ptrdiff_t`（方法）

```cpp
std::ptrdiff_t (*tupleGetSize)(PyObjectRef) = nullptr
```

元组长度函数。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*tupleGetItem)(PyObjectRef, std::ptrdiff_t) = nullptr
```

元组元素函数（借用引用）。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*longFromLongLong)(long long) = nullptr
```

从 Int64 创建整数对象。

#### `PythonApi::long`（方法）

```cpp
long long (*longAsLongLong)(PyObjectRef) = nullptr
```

把整数对象转为 Int64。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*floatFromDouble)(double) = nullptr
```

从浮点创建 Float 对象。

#### `PythonApi::double`（方法）

```cpp
double (*floatAsDouble)(PyObjectRef) = nullptr
```

把数值对象转为 double。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*boolFromLong)(long) = nullptr
```

从 long 创建布尔对象。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*unicodeFromStringAndSize)(const char*, std::ptrdiff_t) = nullptr
```

从 UTF-8 字节创建字符串对象。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*bytesFromStringAndSize)(const char*, std::ptrdiff_t) = nullptr
```

从字节序列创建 bytes 对象。

#### `PythonApi::int`（方法）

```cpp
int (*bytesAsStringAndSize)(PyObjectRef, char**, std::ptrdiff_t*) = nullptr
```

取 bytes 数据指针与长度。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*objectGetAttrString)(PyObjectRef, const char*) = nullptr
```

读取属性。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*objectCallObject)(PyObjectRef, PyObjectRef) = nullptr
```

调用可调用对象。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*objectStr)(PyObjectRef) = nullptr
```

取对象的 str 表示。

#### `PythonApi::PyObjectRef`（方法）

```cpp
PyObjectRef (*errOccurred)() = nullptr
```

查询当前异常。

#### `PythonApi::void`（方法）

```cpp
void (*errFetch)(PyObjectRef*, PyObjectRef*, PyObjectRef*) = nullptr
```

取出并清空当前异常。

#### `PythonApi::void`（方法）

```cpp
void (*errClear)() = nullptr
```

清空当前异常。

#### `PythonApi::void`（方法）

```cpp
void (*errSetString)(PyObjectRef, const char*) = nullptr
```

设置 Python 异常。

#### `PythonApi::excRuntimeError`（字段）

```cpp
PyObjectRef excRuntimeError = nullptr
```

PyExc_RuntimeError 对象地址。

#### `PythonApi::void`（方法）

```cpp
void (*incRef)(PyObjectRef) = nullptr
```

增加引用计数。

#### `PythonApi::void`（方法）

```cpp
void (*decRef)(PyObjectRef) = nullptr
```

减少引用计数。

#### `PythonApi::noneStruct`（字段）

```cpp
PyObjectRef noneStruct = nullptr
```

Py_None 全局对象地址。

#### `PythonApi::trueStruct`（字段）

```cpp
PyObjectRef trueStruct = nullptr
```

Py_True 全局对象地址。

#### `PythonApi::falseStruct`（字段）

```cpp
PyObjectRef falseStruct = nullptr
```

Py_False 全局对象地址。

#### `PythonErrorMapper`（类型）

```cpp
class PythonErrorMapper final {
```

把 Python 异常转换为 BridgeError（调用时须持有 GIL）。

#### `PythonErrorMapper::PythonErrorMapper`（方法）

```cpp
explicit PythonErrorMapper(const PythonApi& api) noexcept : api_(&api)
```

构造错误映射器。

- 参数 `api`：CPython API 表。
#### `PythonErrorMapper::Consume`（方法）

```cpp
bool Consume(BridgeError& error, const char* context) const
```

读取并清空 Python 异常，写入 BridgeError。

- 参数 `error`：输出错误。
- 参数 `context`：发生错误的操作名。
- 返回：存在异常返回 true。
#### `PythonRef`（类型）

```cpp
class PythonRef final {
```

PyObject* 引用计数守卫（须在 GIL 保护下使用）。

#### `PythonRef::PythonRef`（方法）

```cpp
PythonRef() noexcept
```

构造空引用。

#### `PythonRef::PythonRef`（方法）

```cpp
PythonRef(const PythonApi& api, PyObjectRef object) noexcept : api_(&api), object_(object)
```

构造持有引用的守卫（取得一个新引用所有权）。

- 参数 `api`：API 表。
- 参数 `object`：新引用对象，可为 nullptr。
#### `PythonRef::~PythonRef`（方法）

```cpp
~PythonRef()
```

析构时释放引用。

#### `PythonRef::PythonRef`（方法）

```cpp
PythonRef(const PythonRef&)
```

禁止拷贝。

#### `PythonRef::operator`（方法）

```cpp
PythonRef& operator=(const PythonRef&)
```

禁止拷贝赋值。

#### `PythonRef::PythonRef`（方法）

```cpp
PythonRef(PythonRef&& other) noexcept : api_(other.api_), object_(other.object_)
```

移动构造并转移所有权。

- 参数 `other`：被移动的守卫。
#### `PythonRef::operator`（方法）

```cpp
PythonRef& operator=(PythonRef&& other) noexcept
```

移动赋值。

- 参数 `other`：被移动的守卫。
- 返回：当前守卫引用。
#### `PythonRef::Get`（方法）

```cpp
PyObjectRef Get() const noexcept
```

取得原始对象指针。

- 返回：PyObject* 指针。
#### `PythonRef::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

判断是否非空。

- 返回：对象指针非 nullptr 返回 true。
#### `PythonRef::Reset`（方法）

```cpp
void Reset() noexcept
```

释放当前持有引用。

#### `PythonGilGuard`（类型）

```cpp
class PythonGilGuard final {
```

CPython GIL 作用域守卫。

#### `PythonGilGuard::PythonGilGuard`（方法）

```cpp
explicit PythonGilGuard(const PythonApi& api) noexcept : api_(&api), state_(api.gilEnsure != nullptr ? api.gilEnsure() : 0)
```

构造并获取 GIL。

- 参数 `api`：已解析的 API 表。
#### `PythonGilGuard::~PythonGilGuard`（方法）

```cpp
~PythonGilGuard()
```

析构时释放 GIL。

#### `PythonGilGuard::PythonGilGuard`（方法）

```cpp
PythonGilGuard(const PythonGilGuard&)
```

禁止拷贝。

#### `PythonGilGuard::operator`（方法）

```cpp
PythonGilGuard& operator=(const PythonGilGuard&)
```

禁止拷贝赋值。

#### `PythonRuntime`（类型）

```cpp
class PythonRuntime final {
```

CPython 运行时：动态加载、双向编组与注册表导出。

#### `PythonRuntime::PythonRuntime`（方法）

```cpp
PythonRuntime()
```

构造未初始化的运行时。

#### `PythonRuntime::~PythonRuntime`（方法）

```cpp
~PythonRuntime()
```

析构时终止解释器并卸载动态库。

#### `PythonRuntime::PythonRuntime`（方法）

```cpp
PythonRuntime(const PythonRuntime&)
```

禁止拷贝。

#### `PythonRuntime::operator`（方法）

```cpp
PythonRuntime& operator=(const PythonRuntime&)
```

禁止拷贝赋值。

#### `PythonRuntime::Initialize`（方法）

```cpp
bool Initialize(BridgeError& error)
```

加载 CPython 动态库并初始化解释器（释放主线程 GIL）。

- 参数 `error`：输出错误信息。
- 返回：成功返回 true。
#### `PythonRuntime::Shutdown`（方法）

```cpp
void Shutdown()
```

终止解释器并卸载库。

#### `PythonRuntime::IsInitialized`（方法）

```cpp
bool IsInitialized() const noexcept
```

判断是否已初始化。

- 返回：已就绪返回 true。
#### `PythonRuntime::Api`（方法）

```cpp
const PythonApi& Api() const noexcept
```

取得动态解析的 API 表。

- 返回：API 表常量引用。
#### `PythonRuntime::Limits`（方法）

```cpp
const BridgeLimits& Limits() const noexcept
```

取得资源上限配置。

- 返回：当前上限。
#### `PythonRuntime::SetLimits`（方法）

```cpp
void SetLimits(const BridgeLimits& limits) noexcept
```

设置资源上限。

- 参数 `limits`：新上限。
#### `PythonRuntime::Exec`（方法）

```cpp
bool Exec(const String& source, BridgeError& error)
```

执行 Python 源码语句。

- 参数 `source`：UTF-8 Python 源码。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `PythonRuntime::Eval`（方法）

```cpp
bool Eval(const String& expression, BridgeValue& output, BridgeError& error)
```

求值 Python 表达式并转换为 BridgeValue。

- 参数 `expression`：UTF-8 表达式。
- 参数 `output`：输出值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `PythonRuntime::Call`（方法）

```cpp
bool Call(const String& moduleName, const String& functionName, const BridgeValue* args, SizeType count, BridgeValue& output, BridgeError& error)
```

调用 Python 可调用对象（按模块与属性名解析）。

- 参数 `moduleName`：模块名；"__main__" 表示当前主模块。
- 参数 `functionName`：函数名。
- 参数 `args`：BridgeValue 参数数组。
- 参数 `count`：参数个数。
- 参数 `output`：输出返回值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `PythonRuntime::FromPyObject`（方法）

```cpp
bool FromPyObject(PyObjectRef object, BridgeValue& output, BridgeError& error) const
```

把 PyObject 编组为 BridgeValue（须持有 GIL）。

- 参数 `object`：源 PyObject。
- 参数 `output`：输出中立值。
- 参数 `error`：输出错误。
- 返回：转换成功返回 true。
#### `PythonRuntime::ToPyObject`（方法）

```cpp
PythonRef ToPyObject(const BridgeValue& value, BridgeError& error) const
```

把 BridgeValue 编组为新建引用的 PyObject（须持有 GIL）。

- 参数 `value`：源中立值。
- 参数 `error`：输出错误。
- 返回：新引用 PyObject；失败时返回空 PythonRef。
#### `PythonRuntime::InstallHostModule`（方法）

```cpp
bool InstallHostModule(const BridgeRegistry& registry, BridgeError& error)
```

在 __main__ 中安装桥接模块，使 Python 可调用 BridgeRegistry 函数。

- 参数 `registry`：要导出的 C++ 函数注册表（须比解释器活得久）。
- 参数 `error`：输出错误。
- 返回：安装成功返回 true。