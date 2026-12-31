# ASL API 参考 · Java

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 1 |
| 类型 / 别名 | 11 |
| 方法 / 函数 | 32 |
| 字段 | 2 |
| 枚举值 | 0 |
| 符号总数 | 45 |
| 已文档化 | 45 |

## 头文件

- `Bridge/Java/JavaBridge.h`

## Bridge/Java/JavaBridge.h

#### `JniEnvHandle`（别名）

```cpp
using JniEnvHandle = void*
```

JNIEnv 指针。

#### `JObject`（别名）

```cpp
using JObject = void*
```

JNI 对象引用（局部或全局）。

#### `JClass`（别名）

```cpp
using JClass = JObject
```

JNI 类引用。

#### `JString`（别名）

```cpp
using JString = JObject
```

JNI 字符串引用。

#### `JMethodId`（别名）

```cpp
using JMethodId = void*
```

JNI 方法 ID。

#### `JBoolean`（别名）

```cpp
using JBoolean = unsigned char
```

JNI 布尔类型。

#### `JniFunctions`（类型）

```cpp
struct JniFunctions final {
```

JNI 调用接口函数表布局（与 JNINativeInterface_ 前部兼容）。

#### `JniFunctions::reserved0`（字段）

```cpp
void* reserved0[4]
```

保留槽。

#### `JniFunctions::JClass`（方法）

```cpp
JClass (*findClass)(JniEnvHandle, const char*)
```

查找类。

#### `JniFunctions::JString`（方法）

```cpp
JString (*newStringUTF)(JniEnvHandle, const char*)
```

从 UTF-8 创建字符串。

#### `JniFunctions::UInt32`（方法）

```cpp
UInt32 (*getStringUTFLength)(JniEnvHandle, JString)
```

取字符串 UTF-8 长度。

#### `JniFunctions::void`（方法）

```cpp
void (*releaseStringUTFChars)(JniEnvHandle, JString, const char*)
```

释放 UTF-8 字符。

#### `JniFunctions::void`（方法）

```cpp
void (*callStaticVoidMethodV)(JniEnvHandle, JClass, JMethodId, void*)
```

调用静态 void 方法。

#### `JniFunctions::JObject`（方法）

```cpp
JObject (*callStaticObjectMethod)(JniEnvHandle, JClass, JMethodId, ...)
```

调用静态对象方法（varargs 版）。

#### `JniFunctions::JMethodId`（方法）

```cpp
JMethodId (*getStaticMethodID)(JniEnvHandle, JClass, const char*, const char*)
```

查找静态方法。

#### `JniFunctions::JMethodId`（方法）

```cpp
JMethodId (*getMethodID)(JniEnvHandle, JClass, const char*, const char*)
```

查找实例方法。

#### `JniFunctions::JObject`（方法）

```cpp
JObject (*newObjectV)(JniEnvHandle, JClass, JMethodId, void*)
```

创建字符串对象。

#### `JniFunctions::void`（方法）

```cpp
void (*deleteLocalRef)(JniEnvHandle, JObject)
```

删除局部引用。

#### `JniFunctions::JBoolean`（方法）

```cpp
JBoolean (*exceptionCheck)(JniEnvHandle)
```

检查是否抛出异常。

#### `JniFunctions::void`（方法）

```cpp
void (*exceptionClear)(JniEnvHandle)
```

清空异常。

#### `JniFunctions::void`（方法）

```cpp
void (*exceptionDescribe)(JniEnvHandle)
```

描述异常。

#### `JvmFunctions`（类型）

```cpp
struct JvmFunctions final {
```

JVM 接口函数表布局（与 JNIInvokeInterface_ 一致）。

#### `JvmFunctions::reserved0`（字段）

```cpp
void* reserved0[3]
```

保留槽。

#### `JvmFunctions::Int32`（方法）

```cpp
Int32 (*destroyJavaVM)(JvmHandle)
```

销毁 JVM。

#### `JvmFunctions::Int32`（方法）

```cpp
Int32 (*attachCurrentThread)(JvmHandle, void**, void*)
```

附着当前线程。

#### `JvmFunctions::Int32`（方法）

```cpp
Int32 (*detachCurrentThread)(JvmHandle)
```

分离当前线程。

#### `JvmFunctions::Int32`（方法）

```cpp
Int32 (*getEnv)(JvmHandle, void**, Int32)
```

取得 JNIEnv。

#### `JvmFunctions::Int32`（方法）

```cpp
Int32 (*attachCurrentThreadAsDaemon)(JvmHandle, void**, void*)
```

附着为守护线程。

#### `JniApi`（类型）

```cpp
struct JniApi final {
```

动态解析的 JNI 入口。

#### `JniApi::Clear`（方法）

```cpp
void Clear() noexcept
```

清空函数指针。

#### `JniApi::Resolve`（方法）

```cpp
bool Resolve(const BridgeDynamicLibrary& library, BridgeError& error)
```

从 jvm 动态库解析创建入口。

- 参数 `library`：已加载库。
- 参数 `error`：错误输出。
- 返回：成功返回 true。
#### `JniApi::Ready`（方法）

```cpp
bool Ready() const noexcept
```

入口是否就绪。

- 返回：createJavaVm 非空返回 true。
#### `JniApi::Int32`（方法）

```cpp
Int32 (*createJavaVm)(JvmHandle*, void**, void*) = nullptr
```

创建 JVM 的函数指针。

#### `JniBridge`（类型）

```cpp
class JniBridge final {
```

JVM 宿主与 JNI 调用桥。

#### `JniBridge::~JniBridge`（方法）

```cpp
~JniBridge()
```

析构时销毁 JVM 并卸载库。

#### `JniBridge::JniBridge`（方法）

```cpp
JniBridge(const JniBridge&)
```

禁止拷贝。

#### `JniBridge::operator`（方法）

```cpp
JniBridge& operator=(const JniBridge&)
```

禁止拷贝赋值。

#### `JniBridge::Initialize`（方法）

```cpp
bool Initialize(const String& classPath, BridgeError& error)
```

动态加载 JVM 并创建虚拟机。

- 参数 `classPath`：classpath 选项文本（如 "-Djava.class.path=."）。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `JniBridge::Shutdown`（方法）

```cpp
void Shutdown()
```

销毁 JVM 并卸载库。

#### `JniBridge::IsInitialized`（方法）

```cpp
bool IsInitialized() const noexcept
```

判断是否已初始化。

- 返回：JVM 句柄非空返回 true。
#### `JniBridge::CallStaticString`（方法）

```cpp
bool CallStaticString(const String& className, const String& methodName, const String& signature, const String& argument, String& output, BridgeError& error)
```

调用 Java 静态方法（参数为字符串，返回字符串）。

- 参数 `className`：完整类名（斜杠分隔，如 "java/lang/String"）。
- 参数 `methodName`：方法名。
- 参数 `signature`：JNI 方法签名。
- 参数 `argument`：UTF-8 字符串参数。
- 参数 `output`：输出字符串。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `JniBridge::ToJString`（方法）

```cpp
JString ToJString(const BridgeValue& value, BridgeError& error) const
```

把 BridgeValue 编组为 Java 字符串（JSON 文本）。

- 参数 `value`：源中立值。
- 参数 `error`：输出错误。
- 返回：新建 JNI 局部字符串引用。
#### `JniBridge::FromJString`（方法）

```cpp
bool FromJString(JString text, BridgeValue& output, BridgeError& error) const
```

把 Java 字符串（JSON 文本）编组为 BridgeValue。

- 参数 `text`：JNI 字符串引用。
- 参数 `output`：输出中立值。
- 参数 `error`：输出错误。
- 返回：成功返回 true。
#### `JavaBindingEmitter`（类型）

```cpp
class JavaBindingEmitter final {
```

从 BridgeRegistry 生成 Java JNA 接口源码。

#### `JavaBindingEmitter::Emit`（方法）

```cpp
static String Emit(const BridgeRegistry& registry, const String& packageName = String("asl.bridge"))
```

生成 Java 接口源码。

- 参数 `registry`：函数注册表。
- 参数 `packageName`：包名。
- 返回：UTF-8 Java 源码。