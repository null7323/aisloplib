# ASL API 参考 · OSLibrary

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 31 |
| 类型 / 别名 | 103 |
| 方法 / 函数 | 495 |
| 字段 | 217 |
| 枚举值 | 236 |
| 符号总数 | 1051 |
| 已文档化 | 1051 |

## 头文件

- `ASL/OSLibrary/ExecutableMemory.h`
- `ASL/OSLibrary/OSLibrary.h`
- `ASL/OSLibrary/SysInfoPerfKernels.h`
- `ASL/OSLibrary/Windows/Certificates.h`
- `ASL/OSLibrary/Windows/Clipboard.h`
- `ASL/OSLibrary/Windows/ConsoleScreen.h`
- `ASL/OSLibrary/Windows/Debugger.h`
- `ASL/OSLibrary/Windows/Dialogs.h`
- `ASL/OSLibrary/Windows/Environment.h`
- `ASL/OSLibrary/Windows/Error.h`
- `ASL/OSLibrary/Windows/FileVersion.h`
- `ASL/OSLibrary/Windows/Handles.h`
- `ASL/OSLibrary/Windows/InputDevices.h`
- `ASL/OSLibrary/Windows/KernelObjects.h`
- `ASL/OSLibrary/Windows/Memory.h`
- `ASL/OSLibrary/Windows/Modules.h`
- `ASL/OSLibrary/Windows/NamedPipe.h`
- `ASL/OSLibrary/Windows/NetworkInterfaces.h`
- `ASL/OSLibrary/Windows/ProcessMemory.h`
- `ASL/OSLibrary/Windows/Processes.h`
- `ASL/OSLibrary/Windows/Registry.h`
- `ASL/OSLibrary/Windows/Services.h`
- `ASL/OSLibrary/Windows/SharedMemory.h`
- `ASL/OSLibrary/Windows/Shell.h`
- `ASL/OSLibrary/Windows/SyncWait.h`
- `ASL/OSLibrary/Windows/SystemInformation.h`
- `ASL/OSLibrary/Windows/Volumes.h`
- `ASL/OSLibrary/Windows/Windowing.h`
- `ASL/OSLibrary/Windows/WindowsApi.h`
- `ASL/OSLibrary/Windows/Internal/Api.h`
- `ASL/OSLibrary/Windows/Internal/StripWindowsMacros.h`

## ASL/OSLibrary/ExecutableMemory.h

#### `VirtualAlloc`（方法）

```cpp
void* __stdcall VirtualAlloc(void* address, decltype(sizeof(0)) size, unsigned long allocationType, unsigned long protect)
```

Win32 VirtualAlloc 声明（参数类型与 SDK 一致）。

#### `VirtualFree`（方法）

```cpp
int __stdcall VirtualFree(void* address, decltype(sizeof(0)) size, unsigned long freeType)
```

Win32 VirtualFree 声明。

#### `VirtualProtect`（方法）

```cpp
int __stdcall VirtualProtect(void* address, decltype(sizeof(0)) size, unsigned long newProtect, unsigned long* oldProtect)
```

Win32 VirtualProtect 声明。

#### `FlushInstructionCache`（方法）

```cpp
int __stdcall FlushInstructionCache(void* process, const void* address, decltype(sizeof(0)) size)
```

Win32 FlushInstructionCache 声明。

#### `GetCurrentProcess`（方法）

```cpp
void* __stdcall GetCurrentProcess()
```

Win32 GetCurrentProcess 声明。

#### `ExecutableMemory`（类型）

```cpp
class ExecutableMemory final {
```

可执行内存的底层操作系统门面：分配、释放、W^X 保护切换与指令缓存刷新。

- 说明：分配返回的内存按页对齐、初始为可读写且不可执行；MakeExecutable 之后 变为可执行只读，MakeWritable 再切回可读写。Windows 使用 VirtualAlloc/VirtualProtect/FlushInstructionCache，POSIX 使用 mmap/mprotect 与编译器指令缓存栅栏。
#### `ExecutableMemory::ExecutableMemory`（方法）

```cpp
ExecutableMemory()
```

静态门面，禁止实例化。

#### `ExecutableMemory::PageSize`（方法）

```cpp
static UInt32 PageSize() noexcept
```

系统页大小（字节）。

- 返回：页大小；无法查询时返回 4096。
#### `ExecutableMemory::RoundToPage`（方法）

```cpp
static SizeType RoundToPage(SizeType bytes) noexcept
```

按系统页大小向上取整（带溢出保护）。

- 参数 `bytes`：字节数。
- 返回：取整后的字节数；溢出或页大小无效时返回 0。
#### `ExecutableMemory::Allocate`（方法）

```cpp
static void* Allocate(SizeType bytes) noexcept
```

分配一块可读写、尚不可执行的内存。

- 参数 `bytes`：请求字节数（按页向上取整）。
- 返回：内存起始地址；失败或平台不支持时返回 nullptr。
#### `ExecutableMemory::Free`（方法）

```cpp
static bool Free(void* address, SizeType bytes) noexcept
```

释放由 Allocate 返回的内存。

- 参数 `address`：起始地址。
- 参数 `bytes`：申请时的页对齐字节数（POSIX 的 munmap 需要）。
- 返回：成功时为 true。
#### `ExecutableMemory::MakeExecutable`（方法）

```cpp
static bool MakeExecutable(void* address, SizeType bytes) noexcept
```

把一段内存切到可执行只读（W^X 的 X 侧），并刷新指令缓存。

- 参数 `address`：起始地址。
- 参数 `bytes`：字节数（按页处理）。
- 返回：保护切换与指令缓存刷新均成功时为 true。
#### `ExecutableMemory::MakeWritable`（方法）

```cpp
static bool MakeWritable(void* address, SizeType bytes) noexcept
```

把一段内存切回可读写（W^X 的 W 侧）。

- 参数 `address`：起始地址。
- 参数 `bytes`：字节数（按页处理）。
- 返回：成功时为 true。
#### `ExecutableMemory::FlushInstructionCache`（方法）

```cpp
static bool FlushInstructionCache(const void* address, SizeType bytes) noexcept
```

刷新指定地址范围的指令缓存。

- 参数 `address`：代码起始地址。
- 参数 `bytes`：字节数。
- 返回：成功时为 true。
#### `ExecutableBuffer`（类型）

```cpp
class ExecutableBuffer final {
```

一块可执行内存的 RAII 持有者：写入代码、切换 W^X、刷新指令缓存。

- 说明：构造后处于可读写状态，用 Write() 写入机器码，MakeExecutable() 切到 可执行只读；需要改写时 MakeWritable()，改完再 MakeExecutable()。 不可拷贝、可移动，析构自动释放。
#### `ExecutableBuffer::ExecutableBuffer`（方法）

```cpp
ExecutableBuffer() noexcept
```

构造空对象。

#### `ExecutableBuffer::ExecutableBuffer`（方法）

```cpp
explicit ExecutableBuffer(SizeType bytes) noexcept
```

按字节数分配一块可读写内存（失败时对象无效）。

- 参数 `bytes`：请求字节数。
#### `ExecutableBuffer::ExecutableBuffer`（方法）

```cpp
ExecutableBuffer(const ExecutableBuffer&)
```

禁止拷贝构造。

#### `ExecutableBuffer::operator`（方法）

```cpp
ExecutableBuffer& operator=(const ExecutableBuffer&)
```

禁止拷贝赋值。

#### `ExecutableBuffer::ExecutableBuffer`（方法）

```cpp
ExecutableBuffer(ExecutableBuffer&& other) noexcept : data_(other.data_), capacity_(other.capacity_), executable_(other.executable_)
```

移动构造：接管内存，源对象变为空。

- 参数 `other`：源对象。
#### `ExecutableBuffer::operator`（方法）

```cpp
ExecutableBuffer& operator=(ExecutableBuffer&& other) noexcept
```

移动赋值：释放自身后接管内存。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `ExecutableBuffer::~ExecutableBuffer`（方法）

```cpp
~ExecutableBuffer()
```

析构：释放内存。

#### `ExecutableBuffer::Allocate`（方法）

```cpp
bool Allocate(SizeType bytes) noexcept
```

重新分配一块可读写内存，原有内容被释放。

- 参数 `bytes`：请求字节数（按页向上取整）。
- 返回：成功时为 true。
#### `ExecutableBuffer::Free`（方法）

```cpp
void Free() noexcept
```

释放内存并回到空对象状态。

#### `ExecutableBuffer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有内存。

- 返回：持有内存时为 true。
#### `ExecutableBuffer::IsExecutable`（方法）

```cpp
bool IsExecutable() const noexcept
```

当前是否处于可执行只读状态。

- 返回：可执行时为 true。
#### `ExecutableBuffer::Data`（方法）

```cpp
Byte* Data() noexcept
```

可写数据指针（仅可读写状态下有效）；只读用途应改用只读重载。

- 返回：内存起始地址；无效时返回 nullptr。
#### `ExecutableBuffer::Data`（方法）

```cpp
const Byte* Data() const noexcept
```

只读数据指针（可执行状态下也可读取）。

- 返回：内存起始地址；无效时返回 nullptr。
#### `ExecutableBuffer::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

已映射的字节数（页对齐容量）。

- 返回：字节数；无效时返回 0。
#### `ExecutableBuffer::Contains`（方法）

```cpp
bool Contains(const void* address) const noexcept
```

判断某个地址是否落在本缓冲区内。

- 参数 `address`：待判断地址。
- 返回：落在内部时为 true。
#### `ExecutableBuffer::Write`（方法）

```cpp
bool Write(SizeType offset, const void* source, SizeType bytes) noexcept
```

在可读写状态下向指定偏移写入字节。

- 参数 `offset`：相对起始地址的偏移。
- 参数 `source`：源数据。
- 参数 `bytes`：字节数。
- 返回：写入成功时为 true；越界、可执行状态或空指针返回 false。
#### `ExecutableBuffer::MakeExecutable`（方法）

```cpp
bool MakeExecutable() noexcept
```

切换到可执行只读状态并刷新指令缓存。

- 返回：成功时为 true（已经可执行时直接返回 true）。
#### `ExecutableBuffer::MakeWritable`（方法）

```cpp
bool MakeWritable() noexcept
```

切回可读写状态，以便改写代码。

- 返回：成功时为 true（已经可写时直接返回 true）。
#### `ExecutableBuffer::FlushInstructionCache`（方法）

```cpp
bool FlushInstructionCache() const noexcept
```

刷新本缓冲区覆盖地址的指令缓存。

- 返回：成功时为 true；空对象返回 false。
## ASL/OSLibrary/SysInfoPerfKernels.h

#### `SysInfoPerfKernels`（类型）

```cpp
class SysInfoPerfKernels final {
```

系统信息文本分类内核。

#### `SysInfoPerfKernels::SysInfoPerfKernels`（方法）

```cpp
SysInfoPerfKernels()
```

静态类，禁止实例化。

#### `SysInfoPerfKernels::SysInfoPerfKernelsCountAsciiClasses`（方法）

```cpp
static void SysInfoPerfKernelsCountAsciiClasses(const UInt8* data, SizeType length, SizeType* classes) noexcept
```

单遍统计 ASCII 数字/大写/小写/空白数量（AVX2 32 字节比较，对比多趟分支遍历）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `classes`：4 项输出计数。
- 返回：无。
#### `SysInfoPerfKernels::SysInfoPerfKernelsParseUInt32`（方法）

```cpp
static bool SysInfoPerfKernelsParseUInt32(const char* text, SizeType length, UInt32& out) noexcept
```

零分配无符号整数解析（指针扫描与溢出前置检查，对比 substr + stoul）。

- 参数 `text`：十进制数字视图。
- 参数 `length`：字符个数。
- 参数 `out`：解析结果输出。
- 返回：解析成功返回 true。
#### `SysInfoPerfKernels::SysInfoPerfKernelsHash64`（方法）

```cpp
static UInt64 SysInfoPerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
## ASL/OSLibrary/Windows/Certificates.h

#### `CertificateInfo`（类型）

```cpp
struct CertificateInfo final {
```

一张证书的只读快照。

#### `CertificateInfo::Subject`（字段）

```cpp
String Subject
```

主题（RDN 全名，形如 "CN=..., O=..."）。

#### `CertificateInfo::Issuer`（字段）

```cpp
String Issuer
```

颁发者（RDN 全名）。

#### `CertificateInfo::Thumbprint`（字段）

```cpp
String Thumbprint
```

SHA-1 指纹（40 位大写十六进制）。

#### `CertificateInfo::SerialNumber`（字段）

```cpp
String SerialNumber
```

序列号（大写十六进制，已转为大端显示顺序）。

#### `CertificateInfo::NotBeforeUnix`（字段）

```cpp
Int64 NotBeforeUnix
```

生效时间（Unix 秒）。

#### `CertificateInfo::NotAfterUnix`（字段）

```cpp
Int64 NotAfterUnix
```

过期时间（Unix 秒）。

#### `CertificateInfo::HasPrivateKey`（字段）

```cpp
bool HasPrivateKey = false
```

是否带有关联私钥。

#### `CertificateInfo::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

快照是否有效（主题非空）。

- 返回：有效返回 true。
#### `Certificates`（类型）

```cpp
class Certificates final {
```

系统证书存储静态门面。

#### `Certificates::Certificates`（方法）

```cpp
Certificates()
```

构造 `Certificates`：按参数初始化实例。

#### `Certificates::Enumerate`（方法）

```cpp
static Collections::List<CertificateInfo> Enumerate( const String& storeName = String("ROOT"), bool machineStore = true)
```

枚举一个证书存储。

- 参数 `storeName`：存储名（如 "ROOT"/"CA"/"MY"）。
- 参数 `machineStore`：true = 本机存储，false = 当前用户存储。
- 返回：证书快照列表；存储无法打开时为空。
#### `Certificates::Count`（方法）

```cpp
static SizeType Count(const String& storeName = String("ROOT"), bool machineStore = true)
```

统计存储中的证书数量。

- 参数 `storeName`：存储名。
- 参数 `machineStore`：true = 本机存储。
- 返回：数量；存储无法打开时为 0。
#### `Certificates::TryFindByThumbprint`（方法）

```cpp
static bool TryFindByThumbprint(const String& thumbprint, CertificateInfo& result, const String& storeName = String("ROOT"), bool machineStore = true)
```

按 SHA-1 指纹查找证书（忽略大小写）。

- 参数 `thumbprint`：40 位十六进制指纹。
- 参数 `result`：命中的快照。
- 参数 `storeName`：存储名。
- 参数 `machineStore`：true = 本机存储。
- 返回：找到返回 true。
## ASL/OSLibrary/Windows/Clipboard.h

#### `ClipboardScope`（类型）

```cpp
class ClipboardScope final {
```

剪贴板作用域：构造时打开、析构时关闭。

- 说明：只应由 `Clipboard` 内部使用；用户直接用它可以把多次操作 合并成一次"打开—多次读写—关闭"，避免中间被别的进程插入。
#### `ClipboardScope::ClipboardScope`（方法）

```cpp
explicit ClipboardScope(UInt32 retryCount = 10) noexcept
```

尝试打开剪贴板。

- 参数 `retryCount`：失败后的重试次数。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClipboardScope::ClipboardScope`（方法）

```cpp
ClipboardScope(const ClipboardScope&)
```

构造 `ClipboardScope`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ClipboardScope&`。
#### `ClipboardScope::operator`（方法）

```cpp
ClipboardScope& operator=(const ClipboardScope&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `ClipboardScope::~ClipboardScope`（方法）

```cpp
~ClipboardScope()
```

关闭剪贴板。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `ClipboardScope::IsOpen`（方法）

```cpp
bool IsOpen() const noexcept
```

是否成功打开。

- 返回：打开时为 true。
#### `ClipboardScope::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否成功打开。

- 返回：打开时为 true。
#### `Clipboard`（类型）

```cpp
class Clipboard final {
```

剪贴板查询与读写门面。

#### `Clipboard::SequenceNumber`（方法）

```cpp
static UInt32 SequenceNumber() noexcept
```

剪贴板内容的变化序号（每次内容改变都会递增）。

- 返回：序号。
#### `Clipboard::ContainsText`（方法）

```cpp
static bool ContainsText() noexcept
```

剪贴板当前是否含 Unicode 文本。

- 返回：含文本时为 true。
#### `Clipboard::GetText`（方法）

```cpp
static String GetText(UInt32 retryCount = 10)
```

读取剪贴板文本。

- 参数 `retryCount`：打开剪贴板的重试次数。
- 返回：文本；没有文本或无法打开时返回空串。
#### `Clipboard::SetText`（方法）

```cpp
static bool SetText(const String& text, UInt32 retryCount = 10)
```

写入剪贴板文本（会先清空原有内容）。

- 参数 `text`：要写入的文本。
- 参数 `retryCount`：打开剪贴板的重试次数。
- 返回：成功时为 true。
#### `Clipboard::Clear`（方法）

```cpp
static bool Clear(UInt32 retryCount = 10)
```

清空剪贴板。

- 参数 `retryCount`：打开剪贴板的重试次数。
- 返回：成功时为 true。
#### `Clipboard::GetFormats`（方法）

```cpp
static Collections::List<String> GetFormats(UInt32 retryCount = 10)
```

枚举剪贴板当前可用的格式名。

- 参数 `retryCount`：打开剪贴板的重试次数。
- 返回：格式名列表；无法打开时为空。
#### `Clipboard::HasFormat`（方法）

```cpp
static bool HasFormat(const String& formatName)
```

剪贴板是否包含指定名字的格式。

- 参数 `formatName`：格式名，例如 `"PNG"`。
- 返回：包含时为 true。
## ASL/OSLibrary/Windows/ConsoleScreen.h

#### `ScreenColor`（类型）

```cpp
enum class ScreenColor : UInt16 {
```

控制台字符颜色（数值与 `FOREGROUND_*` 的低四位一致）。

#### `Black`（枚举值）

```cpp
Black = 0
```

黑。

#### `DarkBlue`（枚举值）

```cpp
DarkBlue = 1
```

深蓝。

#### `DarkGreen`（枚举值）

```cpp
DarkGreen = 2
```

深绿。

#### `DarkCyan`（枚举值）

```cpp
DarkCyan = 3
```

深青。

#### `DarkRed`（枚举值）

```cpp
DarkRed = 4
```

深红。

#### `DarkMagenta`（枚举值）

```cpp
DarkMagenta = 5
```

深紫。

#### `DarkYellow`（枚举值）

```cpp
DarkYellow = 6
```

深黄（土黄）。

#### `Gray`（枚举值）

```cpp
Gray = 7
```

浅灰。

#### `DarkGray`（枚举值）

```cpp
DarkGray = 8
```

深灰。

#### `Blue`（枚举值）

```cpp
Blue = 9
```

蓝。

#### `Green`（枚举值）

```cpp
Green = 10
```

绿。

#### `Cyan`（枚举值）

```cpp
Cyan = 11
```

青。

#### `Red`（枚举值）

```cpp
Red = 12
```

红。

#### `Magenta`（枚举值）

```cpp
Magenta = 13
```

紫。

#### `Yellow`（枚举值）

```cpp
Yellow = 14
```

黄。

#### `White`（枚举值）

```cpp
White = 15
```

白。

#### `ToString`（方法）

```cpp
inline const char* ToString(ScreenColor color) noexcept
```

把颜色枚举转成稳定文本。

- 参数 `color`：颜色。
- 返回：例如 `"Yellow"`。
#### `ConsoleScreen`（类型）

```cpp
class ConsoleScreen final {
```

控制台屏幕缓冲区门面。

- 说明：典型用法： if (ConsoleScreen::IsAvailable()) { ConsoleScreen::Clear(); ConsoleScreen::SetColors(ScreenColor::Yellow, ScreenColor::DarkBlue); ConsoleScreen::WriteLine("带颜色的输出"); ConsoleScreen::ResetColors(); }
#### `ConsoleScreen::IsAvailable`（方法）

```cpp
static bool IsAvailable() noexcept
```

当前进程是否挂着真实控制台（stdout 未被重定向）。

- 返回：是控制台时为 true。
#### `ConsoleScreen::Width`（方法）

```cpp
static Int32 Width() noexcept
```

缓冲区宽度（列）。

- 返回：列数；非控制台时为 0。
#### `ConsoleScreen::Height`（方法）

```cpp
static Int32 Height() noexcept
```

缓冲区高度（行）。

- 返回：行数；非控制台时为 0。
#### `ConsoleScreen::WindowWidth`（方法）

```cpp
static Int32 WindowWidth() noexcept
```

可见窗口宽度（列）。

- 返回：列数；非控制台时为 0。
#### `ConsoleScreen::WindowHeight`（方法）

```cpp
static Int32 WindowHeight() noexcept
```

可见窗口高度（行）。

- 返回：行数；非控制台时为 0。
#### `ConsoleScreen::Write`（方法）

```cpp
static bool Write(const String& text)
```

写入文本（不换行）。

- 参数 `text`：UTF-8 文本。
- 返回：成功时为 true。
- 说明：stdout 被重定向时退化为 `fwrite`，仍然返回 true。
#### `ConsoleScreen::WriteLine`（方法）

```cpp
static bool WriteLine(const String& text)
```

写入文本并换行。

- 参数 `text`：UTF-8 文本。
- 返回：成功时为 true。
#### `ConsoleScreen::WriteAt`（方法）

```cpp
static bool WriteAt(Int32 column, Int32 row, const String& text)
```

在指定位置写入文本。

- 参数 `column`：列（从 0 开始）。
- 参数 `row`：行（从 0 开始）。
- 参数 `text`：UTF-8 文本。
- 返回：成功时为 true。
#### `ConsoleScreen::Clear`（方法）

```cpp
static bool Clear() noexcept
```

清屏并把光标移到左上角，使用当前颜色填充。

- 返回：成功时为 true。
#### `ConsoleScreen::SetColors`（方法）

```cpp
static bool SetColors(ScreenColor foreground, ScreenColor background)
```

同时设置前景色与背景色。

- 参数 `foreground`：前景色。
- 参数 `background`：背景色。
- 返回：成功时为 true。
#### `ConsoleScreen::SetForeground`（方法）

```cpp
static bool SetForeground(ScreenColor foreground)
```

只设置前景色。

- 参数 `foreground`：前景色。
- 返回：成功时为 true。
#### `ConsoleScreen::ResetColors`（方法）

```cpp
static bool ResetColors()
```

恢复创建时（准确说是当前缓冲区默认）的属性。

- 返回：成功时为 true。
#### `ConsoleScreen::GetColors`（方法）

```cpp
static bool GetColors(ScreenColor& foreground, ScreenColor& background) noexcept
```

读取当前字符属性。

- 参数 `foreground`：输出前景色。
- 参数 `background`：输出背景色。
- 返回：成功时为 true。
#### `ConsoleScreen::SetCursorPosition`（方法）

```cpp
static bool SetCursorPosition(Int32 column, Int32 row) noexcept
```

移动光标。

- 参数 `column`：列（从 0 开始）。
- 参数 `row`：行（从 0 开始）。
- 返回：成功时为 true。
#### `ConsoleScreen::GetCursorPosition`（方法）

```cpp
static bool GetCursorPosition(Int32& column, Int32& row) noexcept
```

读取光标位置。

- 参数 `column`：输出列。
- 参数 `row`：输出行。
- 返回：成功时为 true。
#### `ConsoleScreen::SetCursorVisible`（方法）

```cpp
static bool SetCursorVisible(bool visible) noexcept
```

显示或隐藏光标。

- 参数 `visible`：是否可见。
- 返回：成功时为 true。
#### `ConsoleScreen::SetSize`（方法）

```cpp
static bool SetSize(Int32 width, Int32 height) noexcept
```

调整缓冲区大小。

- 参数 `width`：列数。
- 参数 `height`：行数。
- 返回：成功时为 true。
- 说明：缓冲区不能小于当前可见窗口，否则 Win32 会拒绝——这种情况返回 false， 不做"顺手帮你缩小窗口"这种隐式动作。
#### `ConsoleScreen::SetTitle`（方法）

```cpp
static bool SetTitle(const String& title)
```

设置标题栏文本。

- 参数 `title`：标题。
- 返回：成功时为 true。
#### `ConsoleScreen::GetTitle`（方法）

```cpp
static String GetTitle()
```

读取标题栏文本。

- 返回：标题；失败时返回空串。
#### `ConsoleScreen::EnableVirtualTerminal`（方法）

```cpp
static bool EnableVirtualTerminal() noexcept
```

开启 VT（ANSI 转义序列）处理。

- 返回：成功时为 true。
- 说明：打开后可以直接输出 `"\x1b[31m"` 这类序列，和在 Linux 上一样。
#### `ConsoleScreen::Flush`（方法）

```cpp
static bool Flush() noexcept
```

把缓冲区内容立刻刷给终端。

- 返回：成功时为 true。
## ASL/OSLibrary/Windows/Debugger.h

#### `Debugger`（类型）

```cpp
class Debugger final {
```

调试器检测与交互门面。

#### `Debugger::Debugger`（方法）

```cpp
Debugger()
```

构造 `Debugger`：按参数初始化实例。

#### `Debugger::IsDebuggerPresent`（方法）

```cpp
static bool IsDebuggerPresent() noexcept
```

当前进程是否正被用户态调试器附加（IsDebuggerPresent）。

- 返回：被附加返回 true。
#### `Debugger::TryCheckRemoteDebuggerPresent`（方法）

```cpp
static bool TryCheckRemoteDebuggerPresent( UInt32 processId, bool& debuggerPresent)
```

检查指定进程是否被调试器附加（CheckRemoteDebuggerPresent）。

- 参数 `processId`：目标进程 ID。
- 参数 `debuggerPresent`：输出：目标进程是否被调试。
- 返回：查询是否成功（权限不足 / 进程不存在返回 false）。
#### `Debugger::OutputDebugMessage`（方法）

```cpp
static void OutputDebugMessage(const String& message)
```

向系统调试器发送诊断文本（OutputDebugStringW；无调试器时为空操作）。

- 参数 `message`：诊断文本。
#### `Debugger::Break`（方法）

```cpp
static void Break() noexcept
```

在当前进程触发断点异常（DebugBreak；无调试器时进程会崩溃， 调用前请先用 IsDebuggerPresent 判断）。

## ASL/OSLibrary/Windows/Dialogs.h

#### `MessageBoxButtons`（类型）

```cpp
enum class MessageBoxButtons : UInt32 {
```

消息框按钮组合。

#### `Ok`（枚举值）

```cpp
Ok = 0x00000000u
```

仅「确定」。

#### `OkCancel`（枚举值）

```cpp
OkCancel = 0x00000001u
```

「确定」/「取消」。

#### `AbortRetryIgnore`（枚举值）

```cpp
AbortRetryIgnore = 0x00000002u
```

「中止」/「重试」/「忽略」。

#### `YesNoCancel`（枚举值）

```cpp
YesNoCancel = 0x00000003u
```

「是」/「否」/「取消」。

#### `YesNo`（枚举值）

```cpp
YesNo = 0x00000004u
```

「是」/「否」。

#### `RetryCancel`（枚举值）

```cpp
RetryCancel = 0x00000005u
```

「重试」/「取消」。

#### `CancelTryContinue`（枚举值）

```cpp
CancelTryContinue = 0x00000006u
```

「取消」/「重试」/「继续」。

#### `MessageBoxIcon`（类型）

```cpp
enum class MessageBoxIcon : UInt32 {
```

消息框图标。

#### `None`（枚举值）

```cpp
None = 0x00000000u
```

无图标。

#### `Error`（枚举值）

```cpp
Error = 0x00000010u
```

错误（红色叉）。

#### `Question`（枚举值）

```cpp
Question = 0x00000020u
```

询问（问号）。

#### `Warning`（枚举值）

```cpp
Warning = 0x00000030u
```

警告（黄色三角）。

#### `Information`（枚举值）

```cpp
Information = 0x00000040u
```

信息（蓝色 i）。

#### `Shield`（枚举值）

```cpp
Shield = 0x00000080u
```

盾牌（UAC 提权提示）。

#### `MessageBoxDefaultButton`（类型）

```cpp
enum class MessageBoxDefaultButton : UInt32 {
```

默认获得焦点的按钮。

#### `Button1`（枚举值）

```cpp
Button1 = 0x00000000u
```

第一个按钮。

#### `Button2`（枚举值）

```cpp
Button2 = 0x00000100u
```

第二个按钮。

#### `Button3`（枚举值）

```cpp
Button3 = 0x00000200u
```

第三个按钮。

#### `DialogResult`（类型）

```cpp
enum class DialogResult : UInt32 {
```

对话框返回值。

#### `None`（枚举值）

```cpp
None = 0
```

没有结果（调用失败或被关闭）。

#### `Ok`（枚举值）

```cpp
Ok = 1
```

确定。

#### `Cancel`（枚举值）

```cpp
Cancel = 2
```

取消。

#### `Abort`（枚举值）

```cpp
Abort = 3
```

中止。

#### `Retry`（枚举值）

```cpp
Retry = 4
```

重试。

#### `Ignore`（枚举值）

```cpp
Ignore = 5
```

忽略。

#### `Yes`（枚举值）

```cpp
Yes = 6
```

是。

#### `No`（枚举值）

```cpp
No = 7
```

否。

#### `TryAgain`（枚举值）

```cpp
TryAgain = 10
```

重试（另一种按钮组合）。

#### `Continue`（枚举值）

```cpp
Continue = 11
```

继续。

#### `ToString`（方法）

```cpp
inline const char* ToString(DialogResult result) noexcept
```

把对话框结果转成稳定文本。

- 参数 `result`：结果。
- 返回：例如 `"Yes"`。
#### `Dialogs`（类型）

```cpp
class Dialogs final {
```

对话框与提示音门面。

#### `Dialogs::Show`（方法）

```cpp
static DialogResult Show(const String& text, const String& caption = String(), MessageBoxButtons buttons = MessageBoxButtons::Ok, MessageBoxIcon icon = MessageBoxIcon::None, MessageBoxDefaultButton defaultButton = MessageBoxDefaultButton::Button1, bool topMost = false)
```

弹出消息框并等待用户选择。

- 参数 `text`：正文。
- 参数 `caption`：标题。
- 参数 `buttons`：按钮组合。
- 参数 `icon`：图标。
- 参数 `defaultButton`：默认按钮。
- 参数 `topMost`：是否置顶显示。
- 返回：用户选择的结果。
#### `Dialogs::Beep`（方法）

```cpp
static bool Beep(UInt32 frequencyHz, UInt32 durationMilliseconds) noexcept
```

播放指定频率与时长的主板蜂鸣（对应 `Beep`）。

- 参数 `frequencyHz`：频率（37..32767 Hz）。
- 参数 `durationMilliseconds`：时长（毫秒）。
- 返回：成功时为 true。
#### `Dialogs::SystemBeep`（方法）

```cpp
static bool SystemBeep(UInt32 sound = 0xFFFFFFFFu /* MB_OK */) noexcept
```

播放系统提示音。

- 参数 `sound`：声音类型（`MB_ICON*` 系列常量）。
- 返回：成功时为 true。
## ASL/OSLibrary/Windows/Environment.h

#### `EnvironmentVariable`（类型）

```cpp
struct EnvironmentVariable final {
```

一个环境变量的快照。

#### `EnvironmentVariable::Name`（字段）

```cpp
String Name
```

变量名。

#### `EnvironmentVariable::Value`（字段）

```cpp
String Value
```

变量值。

#### `Environment`（类型）

```cpp
class Environment final {
```

环境变量静态门面。

#### `Environment::Environment`（方法）

```cpp
Environment()
```

构造 `Environment`：按参数初始化实例。

#### `Environment::Enumerate`（方法）

```cpp
static Collections::List<EnvironmentVariable> Enumerate()
```

枚举当前进程的全部环境变量（按名字升序）。

- 返回：变量列表；环境块不可读时为空。
#### `Environment::TryGet`（方法）

```cpp
static bool TryGet(const String& name, String& value)
```

按名字读取变量（大小写不敏感）。

- 参数 `name`：变量名。
- 参数 `value`：输出值。
- 返回：存在返回 true。
#### `Environment::Get`（方法）

```cpp
static String Get(const String& name, const String& fallback = String())
```

按名字读取变量，缺失时返回回退值。

- 参数 `name`：变量名。
- 参数 `fallback`：回退值。
- 返回：变量值或回退值。
#### `Environment::Contains`（方法）

```cpp
static bool Contains(const String& name)
```

是否存在指定变量。

- 参数 `name`：变量名。
- 返回：存在返回 true。
#### `Environment::Expand`（方法）

```cpp
static String Expand(const String& text)
```

展开 %NAME% 引用（未知引用保持原样）。

- 参数 `text`：含引用的文本。
- 返回：展开后的文本。
## ASL/OSLibrary/Windows/Error.h

#### `Win32ErrorCode`（类型）

```cpp
enum class Win32ErrorCode : UInt32 {
```

Win32 错误码（`GetLastError` 的取值）。

- 说明：只列常用的一部分；未列出的错误码可以直接用 `UInt32` 传给 `Describe` / `Win32Exception`。数值取自 WinError.h， 不随 SDK 版本变化。
#### `Success`（枚举值）

```cpp
Success = 0
```

操作成功。

#### `FileNotFound`（枚举值）

```cpp
FileNotFound = 2
```

找不到指定的文件。

#### `PathNotFound`（枚举值）

```cpp
PathNotFound = 3
```

找不到指定的路径。

#### `AccessDenied`（枚举值）

```cpp
AccessDenied = 5
```

拒绝访问。

#### `InvalidHandle`（枚举值）

```cpp
InvalidHandle = 6
```

句柄无效。

#### `NotEnoughMemory`（枚举值）

```cpp
NotEnoughMemory = 8
```

存储空间不足，无法处理此命令。

#### `InvalidDrive`（枚举值）

```cpp
InvalidDrive = 15
```

驱动器无效。

#### `WriteProtect`（枚举值）

```cpp
WriteProtect = 19
```

写保护。

#### `NotReady`（枚举值）

```cpp
NotReady = 21
```

设备未就绪。

#### `SharingViolation`（枚举值）

```cpp
SharingViolation = 32
```

另一个程序正在使用此文件，进程无法访问。

#### `LockViolation`（枚举值）

```cpp
LockViolation = 33
```

该进程无法访问此文件，因为另一进程已锁定文件的一部分。

#### `HandleEof`（枚举值）

```cpp
HandleEof = 38
```

到达文件结尾。

#### `DiskFull`（枚举值）

```cpp
DiskFull = 39
```

磁盘已满。

#### `FileExists`（枚举值）

```cpp
FileExists = 80
```

文件已存在。

#### `CannotMake`（枚举值）

```cpp
CannotMake = 82
```

无法创建目录或文件。

#### `InvalidParameter`（枚举值）

```cpp
InvalidParameter = 87
```

参数错误。

#### `BrokenPipe`（枚举值）

```cpp
BrokenPipe = 109
```

管道已结束。

#### `OpenFailed`（枚举值）

```cpp
OpenFailed = 110
```

无法打开匿名管道。

#### `SemaphoreTimeout`（枚举值）

```cpp
SemaphoreTimeout = 121
```

信号灯超时时间已到。

#### `InsufficientBuffer`（枚举值）

```cpp
InsufficientBuffer = 122
```

传给系统调用的数据区域太小。

#### `DirectoryNotEmpty`（枚举值）

```cpp
DirectoryNotEmpty = 145
```

目录不是空的。

#### `BadPathName`（枚举值）

```cpp
BadPathName = 161
```

指定的路径无效。

#### `ProcessAborted`（枚举值）

```cpp
ProcessAborted = 162
```

等待的进程已经结束。

#### `AlreadyExists`（枚举值）

```cpp
AlreadyExists = 183
```

文件已存在（`ERROR_ALREADY_EXISTS`，创建语义下同样返回此码）。

#### `FilenameExceededRange`（枚举值）

```cpp
FilenameExceededRange = 206
```

文件名或扩展名太长。

#### `EnvVarNotFound`（枚举值）

```cpp
EnvVarNotFound = 203
```

环境变量未找到。

#### `NoMoreFiles`（枚举值）

```cpp
NoMoreFiles = 18
```

没有更多文件。

#### `InvalidState`（枚举值）

```cpp
InvalidState = 5023
```

句柄状态无效（`ERROR_INVALID_STATE`）。

#### `Describe`（方法）

```cpp
inline String Describe(UInt32 code)
```

把错误码转换成系统提供的可读文本。

- 参数 `code`：Win32 错误码。
- 返回：本地化后的消息文本；系统没有对应描述时返回空串。
#### `HResultFromWin32`（方法）

```cpp
inline Int32 HResultFromWin32(UInt32 code) noexcept
```

按 HRESULT_FROM_WIN32 的规则把 Win32 错误码合成 HRESULT。

- 参数 `code`：Win32 错误码。
- 返回：32 位 HRESULT。
#### `Win32Exception`（类型）

```cpp
class Win32Exception : public Runtime::Exception {
```

Win32 API 调用失败时抛出的异常。

- 说明：消息形如 `CreateDirectory 失败：拒绝访问 (Win32 错误 5: 拒绝访问。)`， 同时保留原始错误码，方便调用方按码分支处理。
#### `Win32Exception::Win32Exception`（方法）

```cpp
explicit Win32Exception(UInt32 code) : Exception(BuildMessage(nullptr, code), HResultFromWin32(code)) , errorCode(code)
```

用错误码构造异常。

- 参数 `code`：Win32 错误码。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Win32Exception::Win32Exception`（方法）

```cpp
Win32Exception(const char* operation, UInt32 code) : Exception(BuildMessage(operation, code), HResultFromWin32(code)) , errorCode(code)
```

用"操作名 + 错误码"构造异常。

- 参数 `operation`：失败的操作名，例如 `"CreateDirectory"`。
- 参数 `code`：Win32 错误码。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `Win32Exception::ErrorCode`（方法）

```cpp
UInt32 ErrorCode() const noexcept
```

原始 Win32 错误码。

- 返回：错误码。
#### `Win32Exception::Is`（方法）

```cpp
bool Is(Win32ErrorCode candidate) const noexcept
```

把错误码与枚举里的常见项比对。

- 参数 `candidate`：待比对的错误码。
- 返回：相等时为 true。
#### `LastError`（方法）

```cpp
inline UInt32 LastError() noexcept
```

读取当前线程的错误码。

- 返回：错误码。
#### `ThrowLastError`（方法）

```cpp
inline void ThrowLastError(const char* operation = nullptr)
```

用当前线程的错误码抛异常。

- 参数 `operation`：失败的操作名。
- 返回：本函数不会返回。
#### `ThrowIfFalse`（方法）

```cpp
inline void ThrowIfFalse(bool succeeded, const char* operation = nullptr)
```

条件失败时用当前线程的错误码抛异常。

- 参数 `succeeded`：是否成功（Win32 侧通常是 `!= 0`）。
- 参数 `operation`：失败的操作名。
#### `ThrowIfZero`（方法）

```cpp
inline void ThrowIfZero(Int32 result, const char* operation = nullptr)
```

成功标志为 0 时抛异常（`BOOL` 语义的显式版本）。

- 参数 `result`：Win32 返回值，0 表示失败。
- 参数 `operation`：失败的操作名。
#### `ThrowIfError`（方法）

```cpp
inline void ThrowIfError(UInt32 code, const char* operation = nullptr)
```

指定错误码非 0 时抛异常。

- 参数 `code`：错误码。
- 参数 `operation`：失败的操作名。
#### `ThrowIfFailed`（方法）

```cpp
inline void ThrowIfFailed(Int32 result, const char* operation = nullptr)
```

非 HRESULT 成功值时抛异常。

- 参数 `result`：HRESULT。
- 参数 `operation`：失败的操作名。
## ASL/OSLibrary/Windows/FileVersion.h

#### `FileVersionInfo`（类型）

```cpp
struct FileVersionInfo final {
```

文件版本资源快照。

#### `FileVersionInfo::HasFixedInfo`（字段）

```cpp
bool HasFixedInfo = false
```

是否读到 VS_FIXEDFILEINFO。

#### `FileVersionInfo::FileMajor`（字段）

```cpp
UInt16 FileMajor
```

文件版本四个分量。

#### `FileVersionInfo::FileMinor`（字段）

```cpp
UInt16 FileMinor
```

字段 `FileMinor`：保存所属类型的状态。

#### `FileVersionInfo::FileBuild`（字段）

```cpp
UInt16 FileBuild
```

字段 `FileBuild`：保存所属类型的状态。

#### `FileVersionInfo::FileRevision`（字段）

```cpp
UInt16 FileRevision
```

字段 `FileRevision`：保存所属类型的状态。

#### `FileVersionInfo::ProductMajor`（字段）

```cpp
UInt16 ProductMajor
```

产品版本四个分量。

#### `FileVersionInfo::ProductMinor`（字段）

```cpp
UInt16 ProductMinor
```

字段 `ProductMinor`：保存所属类型的状态。

#### `FileVersionInfo::ProductBuild`（字段）

```cpp
UInt16 ProductBuild
```

字段 `ProductBuild`：保存所属类型的状态。

#### `FileVersionInfo::ProductRevision`（字段）

```cpp
UInt16 ProductRevision
```

字段 `ProductRevision`：保存所属类型的状态。

#### `FileVersionInfo::FileVersion`（字段）

```cpp
String FileVersion
```

文件版本文本（a.b.c.d）。

#### `FileVersionInfo::ProductVersion`（字段）

```cpp
String ProductVersion
```

产品版本文本。

#### `FileVersionInfo::CompanyName`（字段）

```cpp
String CompanyName
```

公司名。

#### `FileVersionInfo::ProductName`（字段）

```cpp
String ProductName
```

产品名。

#### `FileVersionInfo::FileDescription`（字段）

```cpp
String FileDescription
```

文件描述。

#### `FileVersionInfo::OriginalFilename`（字段）

```cpp
String OriginalFilename
```

原始文件名。

#### `FileVersionInfo::InternalName`（字段）

```cpp
String InternalName
```

内部名。

#### `FileVersionInfo::LegalCopyright`（字段）

```cpp
String LegalCopyright
```

版权声明。

#### `FileVersionInfo::Comments`（字段）

```cpp
String Comments
```

备注。

#### `FileVersion`（类型）

```cpp
class FileVersion final {
```

PE 版本资源静态门面。

#### `FileVersion::FileVersion`（方法）

```cpp
FileVersion()
```

构造 `FileVersion`：按参数初始化实例。

#### `FileVersion::Format`（方法）

```cpp
static String Format(UInt32 ms, UInt32 ls)
```

把 MS/LS 版本对拼成 "a.b.c.d"。

- 参数 `ms`：高 32 位（Major.Minor）。
- 参数 `ls`：低 32 位（Build.Revision）。
- 返回：版本文本。
#### `FileVersion::Query`（方法）

```cpp
static bool Query(const String& path, FileVersionInfo& info)
```

读取文件的版本资源。

- 参数 `path`：文件路径（UTF-8）。
- 参数 `info`：输出快照。
- 返回：存在版本资源时 true。
## ASL/OSLibrary/Windows/Handles.h

#### `InvalidHandleValue`（方法）

```cpp
inline NativeHandle InvalidHandleValue() noexcept
```

`INVALID_HANDLE_VALUE` 的可移植表示（等于 `(void*)-1`）。

- 返回：`INVALID_HANDLE_VALUE` 的值。
- 说明：不能写成 constexpr 变量：`reinterpret_cast` 不是常量表达式， 而 `(void*)-1` 在不同编译器下对 constexpr 的支持并不一致。 这是一个纯读取函数，会被内联成一条常量加载。 迁移后 `IntPtr` 已是指针类型，故先经 `NativeInteger` 中转再转成 `void*`。
#### `HandleTraits`（类型）

```cpp
struct HandleTraits {
```

通用内核对象句柄（`CloseHandle`）。

#### `HandleTraits::IsValid`（方法）

```cpp
static bool IsValid(NativeHandle handle) noexcept
```

句柄是否有效。

- 参数 `handle`：句柄。
- 返回：有效时为 true。
#### `HandleTraits::Close`（方法）

```cpp
static void Close(NativeHandle handle) noexcept
```

关闭句柄；无效句柄为空操作。

- 参数 `handle`：句柄。
#### `FindHandleTraits`（类型）

```cpp
struct FindHandleTraits {
```

文件查找句柄（`FindClose`）。

#### `FindHandleTraits::IsValid`（方法）

```cpp
static bool IsValid(NativeHandle handle) noexcept
```

句柄是否有效。

- 参数 `handle`：句柄。
- 返回：有效时为 true。
#### `FindHandleTraits::Close`（方法）

```cpp
static void Close(NativeHandle handle) noexcept
```

关闭句柄。

- 参数 `handle`：句柄。
#### `LibraryTraits`（类型）

```cpp
struct LibraryTraits {
```

动态库句柄（`FreeLibrary`）。

#### `LibraryTraits::IsValid`（方法）

```cpp
static bool IsValid(NativeHandle handle) noexcept
```

句柄是否有效。

- 参数 `handle`：句柄。
- 返回：有效时为 true。
#### `LibraryTraits::Close`（方法）

```cpp
static void Close(NativeHandle handle) noexcept
```

卸载动态库。

- 参数 `handle`：模块句柄。
#### `RegistryKeyTraits`（类型）

```cpp
struct RegistryKeyTraits {
```

注册表键句柄（`RegCloseKey`）。

#### `RegistryKeyTraits::IsValid`（方法）

```cpp
static bool IsValid(NativeHandle handle) noexcept
```

句柄是否有效。

- 参数 `handle`：句柄。
- 返回：有效时为 true。
#### `RegistryKeyTraits::Close`（方法）

```cpp
static void Close(NativeHandle handle) noexcept
```

关闭注册表键。

- 参数 `handle`：键句柄。
#### `UniqueHandleT`（类型）

```cpp
class UniqueHandleT {
```

独占所有权的句柄封装，关闭方式由 决定。

- 类型参数 `Traits`：提供 `Close` / `IsValid` 的策略类型。
#### `UniqueHandleT::UniqueHandleT`（方法）

```cpp
UniqueHandleT() noexcept
```

构造空句柄。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniqueHandleT::UniqueHandleT`（方法）

```cpp
explicit UniqueHandleT(NativeHandle handle) noexcept : value(handle)
```

接管一个已存在的句柄（不增加引用计数）。

- 参数 `handle`：句柄；`nullptr` 表示空。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniqueHandleT::UniqueHandleT`（方法）

```cpp
UniqueHandleT(const UniqueHandleT&)
```

构造 `UniqueHandleT`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const UniqueHandleT&`。
#### `UniqueHandleT::operator`（方法）

```cpp
UniqueHandleT& operator=(const UniqueHandleT&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `UniqueHandleT::UniqueHandleT`（方法）

```cpp
UniqueHandleT(UniqueHandleT&& other) noexcept : value(other.Release())
```

移动构造：源对象交出所有权。

- 参数 `other`：源对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniqueHandleT::operator`（方法）

```cpp
UniqueHandleT& operator=(UniqueHandleT&& other) noexcept
```

移动赋值：先释放自身，再接管源对象。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `UniqueHandleT::~UniqueHandleT`（方法）

```cpp
~UniqueHandleT()
```

析构时按策略关闭句柄。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `UniqueHandleT::Get`（方法）

```cpp
NativeHandle Get() const noexcept
```

取原始句柄（不转移所有权）。

- 返回：原始句柄。
#### `UniqueHandleT::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `UniqueHandleT::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `UniqueHandleT::Release`（方法）

```cpp
NativeHandle Release() noexcept
```

交出所有权，自身变为空。

- 返回：原始句柄。
#### `UniqueHandleT::Reset`（方法）

```cpp
void Reset(NativeHandle handle = nullptr) noexcept
```

关闭当前句柄并接管新句柄。

- 参数 `handle`：新句柄，默认 `nullptr`（只关闭）。
#### `UniqueHandleT::Swap`（方法）

```cpp
void Swap(UniqueHandleT& other) noexcept
```

与另一个封装交换内容。

- 参数 `other`：另一个封装。
#### `UniqueHandle`（别名）

```cpp
using UniqueHandle = UniqueHandleT<HandleTraits>
```

通用内核对象句柄（文件 / 进程 / 线程 / 事件 / 管道…）。

#### `UniqueFindHandle`（别名）

```cpp
using UniqueFindHandle = UniqueHandleT<FindHandleTraits>
```

文件查找句柄（`FindFirstFileW` 的返回值）。

#### `UniqueLibrary`（别名）

```cpp
using UniqueLibrary = UniqueHandleT<LibraryTraits>
```

动态库句柄（`LoadLibraryW` 的返回值）。

#### `UniqueRegistryKey`（别名）

```cpp
using UniqueRegistryKey = UniqueHandleT<RegistryKeyTraits>
```

注册表键句柄。

#### `Swap`（方法）

```cpp
void Swap(UniqueHandleT<Traits>& left, UniqueHandleT<Traits>& right) noexcept
```

交换两个同策略的句柄封装。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 类型参数 `Traits`：关闭策略。
## ASL/OSLibrary/Windows/InputDevices.h

#### `VirtualKey`（类型）

```cpp
enum class VirtualKey : UInt16 {
```

虚拟键（数值与 Win32 VK_* 一致，便于互操作）。

#### `Backspace`（枚举值）

```cpp
Backspace = 0x08
```

退格。

#### `Tab`（枚举值）

```cpp
Tab = 0x09
```

Tab。

#### `Enter`（枚举值）

```cpp
Enter = 0x0D
```

回车。

#### `Shift`（枚举值）

```cpp
Shift = 0x10
```

Shift。

#### `Control`（枚举值）

```cpp
Control = 0x11
```

Ctrl。

#### `Alt`（枚举值）

```cpp
Alt = 0x12
```

Alt。

#### `Pause`（枚举值）

```cpp
Pause = 0x13
```

Pause。

#### `CapsLock`（枚举值）

```cpp
CapsLock = 0x14
```

Caps Lock。

#### `Escape`（枚举值）

```cpp
Escape = 0x1B
```

Escape。

#### `Space`（枚举值）

```cpp
Space = 0x20
```

空格。

#### `PageUp`（枚举值）

```cpp
PageUp = 0x21
```

Page Up。

#### `PageDown`（枚举值）

```cpp
PageDown = 0x22
```

Page Down。

#### `End`（枚举值）

```cpp
End = 0x23
```

End。

#### `Home`（枚举值）

```cpp
Home = 0x24
```

Home。

#### `Left`（枚举值）

```cpp
Left = 0x25
```

左箭头。

#### `Up`（枚举值）

```cpp
Up = 0x26
```

上箭头。

#### `Right`（枚举值）

```cpp
Right = 0x27
```

右箭头。

#### `Down`（枚举值）

```cpp
Down = 0x28
```

下箭头。

#### `Insert`（枚举值）

```cpp
Insert = 0x2D
```

Insert。

#### `Delete`（枚举值）

```cpp
Delete = 0x2E
```

Delete。

#### `Digit0`（枚举值）

```cpp
Digit0 = 0x30
```

数字 0。

#### `Digit1`（枚举值）

```cpp
Digit1 = 0x31
```

数字 1。

#### `Digit2`（枚举值）

```cpp
Digit2 = 0x32
```

数字 2。

#### `Digit3`（枚举值）

```cpp
Digit3 = 0x33
```

数字 3。

#### `Digit4`（枚举值）

```cpp
Digit4 = 0x34
```

数字 4。

#### `Digit5`（枚举值）

```cpp
Digit5 = 0x35
```

数字 5。

#### `Digit6`（枚举值）

```cpp
Digit6 = 0x36
```

数字 6。

#### `Digit7`（枚举值）

```cpp
Digit7 = 0x37
```

数字 7。

#### `Digit8`（枚举值）

```cpp
Digit8 = 0x38
```

数字 8。

#### `Digit9`（枚举值）

```cpp
Digit9 = 0x39
```

数字 9。

#### `KeyA`（枚举值）

```cpp
KeyA = 0x41
```

字母 A。

#### `KeyB`（枚举值）

```cpp
KeyB = 0x42
```

字母 B。

#### `KeyC`（枚举值）

```cpp
KeyC = 0x43
```

字母 C。

#### `KeyV`（枚举值）

```cpp
KeyV = 0x56
```

字母 V。

#### `KeyX`（枚举值）

```cpp
KeyX = 0x58
```

字母 X。

#### `KeyY`（枚举值）

```cpp
KeyY = 0x59
```

字母 Y。

#### `KeyZ`（枚举值）

```cpp
KeyZ = 0x5A
```

字母 Z。

#### `LeftWindows`（枚举值）

```cpp
LeftWindows = 0x5B
```

左 Win 键。

#### `RightWindows`（枚举值）

```cpp
RightWindows = 0x5C
```

右 Win 键。

#### `NumPad0`（枚举值）

```cpp
NumPad0 = 0x60
```

数字键盘 0。

#### `NumPad9`（枚举值）

```cpp
NumPad9 = 0x69
```

数字键盘 9。

#### `Multiply`（枚举值）

```cpp
Multiply = 0x6A
```

乘号（小键盘）。

#### `Add`（枚举值）

```cpp
Add = 0x6B
```

加号（小键盘）。

#### `Subtract`（枚举值）

```cpp
Subtract = 0x6D
```

减号（小键盘）。

#### `Decimal`（枚举值）

```cpp
Decimal = 0x6E
```

小数点（小键盘）。

#### `Divide`（枚举值）

```cpp
Divide = 0x6F
```

除号（小键盘）。

#### `F1`（枚举值）

```cpp
F1 = 0x70
```

F1。

#### `F12`（枚举值）

```cpp
F12 = 0x7B
```

F12。

#### `NumLock`（枚举值）

```cpp
NumLock = 0x90
```

Num Lock。

#### `ScrollLock`（枚举值）

```cpp
ScrollLock = 0x91
```

Scroll Lock。

#### `LeftShift`（枚举值）

```cpp
LeftShift = 0xA0
```

左 Shift。

#### `RightShift`（枚举值）

```cpp
RightShift = 0xA1
```

右 Shift。

#### `LeftControl`（枚举值）

```cpp
LeftControl = 0xA2
```

左 Ctrl。

#### `RightControl`（枚举值）

```cpp
RightControl = 0xA3
```

右 Ctrl。

#### `LeftAlt`（枚举值）

```cpp
LeftAlt = 0xA4
```

左 Alt。

#### `RightAlt`（枚举值）

```cpp
RightAlt = 0xA5
```

右 Alt。

#### `MouseButton`（类型）

```cpp
enum class MouseButton : UInt8 {
```

鼠标按钮。

#### `Left`（枚举值）

```cpp
Left
```

左键。

#### `Right`（枚举值）

```cpp
Right
```

右键。

#### `Middle`（枚举值）

```cpp
Middle
```

中键。

#### `X1`（枚举值）

```cpp
X1
```

扩展按钮 1。

#### `X2`（枚举值）

```cpp
X2
```

扩展按钮 2。

#### `ScreenPoint`（类型）

```cpp
struct ScreenPoint final {
```

屏幕坐标（像素，原点在虚拟屏幕左上角）。

#### `ScreenPoint::X`（字段）

```cpp
Int32 X
```

X 坐标。

#### `ScreenPoint::Y`（字段）

```cpp
Int32 Y
```

Y 坐标。

#### `ScreenPoint::operator`（方法）

```cpp
bool operator==(const ScreenPoint& other) const noexcept
```

相等比较。

- 参数 `other`：另一个点。
- 返回：坐标完全相同返回 true。
#### `ScreenPoint::operator`（方法）

```cpp
bool operator!=(const ScreenPoint& other) const noexcept
```

不等比较。

- 参数 `other`：另一个点。
- 返回：任一坐标不同返回 true。
#### `KeyName`（方法）

```cpp
inline StringView KeyName(VirtualKey key) noexcept
```

虚拟键的可读名称（调试/日志用）。

- 参数 `key`：虚拟键。
- 返回：名称；未收录返回 "Key"。
#### `KeyboardState`（类型）

```cpp
class KeyboardState final {
```

键盘状态查询（不产生输入事件）。

#### `KeyboardState::IsDown`（方法）

```cpp
static bool IsDown(VirtualKey key) noexcept
```

键当前是否按下。

- 参数 `key`：虚拟键。
- 返回：按下返回 true；非 Windows 平台恒为 false。
#### `KeyboardState::IsToggled`（方法）

```cpp
static bool IsToggled(VirtualKey key) noexcept
```

切换键（Caps/Num/Scroll）当前是否处于打开状态。

- 参数 `key`：切换键。
- 返回：打开返回 true。
#### `KeyStateTracker`（类型）

```cpp
class KeyStateTracker final {
```

键盘边沿状态追踪：两次 Update 之间新按下的键。

#### `KeyStateTracker::Update`（方法）

```cpp
void Update() noexcept
```

刷新状态（每帧调用一次）。

#### `KeyStateTracker::IsDown`（方法）

```cpp
bool IsDown(VirtualKey key) const noexcept
```

当前是否按下。

- 参数 `key`：虚拟键。
- 返回：状态。
#### `KeyStateTracker::WasPressed`（方法）

```cpp
bool WasPressed(VirtualKey key) const noexcept
```

本次 Update 是否为刚按下。

- 参数 `key`：虚拟键。
- 返回：边沿触发返回 true。
#### `KeyStateTracker::Reset`（方法）

```cpp
void Reset() noexcept
```

清空全部状态。

#### `Keyboard`（类型）

```cpp
class Keyboard final {
```

键盘输入注入。

#### `Keyboard::Down`（方法）

```cpp
static bool Down(VirtualKey key) noexcept
```

按下键（直到调用 Up）。

- 参数 `key`：虚拟键。
- 返回：成功返回 true。
#### `Keyboard::Up`（方法）

```cpp
static bool Up(VirtualKey key) noexcept
```

释放键。

- 参数 `key`：虚拟键。
- 返回：成功返回 true。
#### `Keyboard::Tap`（方法）

```cpp
static bool Tap(VirtualKey key) noexcept
```

按下并释放键。

- 参数 `key`：虚拟键。
- 返回：成功返回 true。
#### `Keyboard::Chord`（方法）

```cpp
static bool Chord(VirtualKey modifier, VirtualKey key) noexcept
```

组合键（先按下修饰键，再点击主键，逆序释放）。

- 参数 `modifier`：修饰键（Control/Shift/Alt）。
- 参数 `key`：主键。
- 返回：成功返回 true。
#### `Keyboard::TypeText`（方法）

```cpp
static bool TypeText(const String& text)
```

输入 UTF-8 文本（Unicode 注入，与键盘布局无关）。

- 参数 `text`：要输入的文本。
- 返回：成功返回 true；空文本返回 true。
#### `Mouse`（类型）

```cpp
class Mouse final {
```

鼠标状态查询与输入注入。

#### `Mouse::Position`（方法）

```cpp
static ScreenPoint Position() noexcept
```

当前光标位置。

- 返回：屏幕坐标；失败返回 {0,0}。
#### `Mouse::SetPosition`（方法）

```cpp
static bool SetPosition(const ScreenPoint& point) noexcept
```

移动光标到绝对位置。

- 参数 `point`：屏幕坐标。
- 返回：成功返回 true。
#### `Mouse::MoveBy`（方法）

```cpp
static bool MoveBy(Int32 deltaX, Int32 deltaY) noexcept
```

相对移动光标。

- 参数 `deltaX`：X 增量。
- 参数 `deltaY`：Y 增量。
- 返回：成功返回 true。
#### `Mouse::IsDown`（方法）

```cpp
static bool IsDown(MouseButton button) noexcept
```

按键状态查询。

- 参数 `button`：鼠标按钮。
- 返回：按下返回 true。
#### `Mouse::Down`（方法）

```cpp
static bool Down(MouseButton button) noexcept
```

按下鼠标按钮。

- 参数 `button`：鼠标按钮。
- 返回：成功返回 true。
#### `Mouse::Up`（方法）

```cpp
static bool Up(MouseButton button) noexcept
```

释放鼠标按钮。

- 参数 `button`：鼠标按钮。
- 返回：成功返回 true。
#### `Mouse::Click`（方法）

```cpp
static bool Click(MouseButton button) noexcept
```

点击。

- 参数 `button`：鼠标按钮。
- 返回：成功返回 true。
#### `Mouse::DoubleClick`（方法）

```cpp
static bool DoubleClick(MouseButton button) noexcept
```

双击（两次点击，间隔由系统双击时间决定，这里用 60ms）。

- 参数 `button`：鼠标按钮。
- 返回：成功返回 true。
#### `Mouse::Scroll`（方法）

```cpp
static bool Scroll(Int32 delta) noexcept
```

滚轮（正值向上）。

- 参数 `delta`：滚轮增量（通常 120 的倍数）。
- 返回：成功返回 true。
#### `Mouse::Drag`（方法）

```cpp
static bool Drag(const ScreenPoint& from, const ScreenPoint& to, Int32 steps = 12) noexcept
```

拖动：按下 → 线性移动 → 释放。

- 参数 `from`：起点。
- 参数 `to`：终点。
- 参数 `steps`：中间步数（至少 1）。
- 返回：成功返回 true。
## ASL/OSLibrary/Windows/KernelObjects.h

#### `WaitResult`（类型）

```cpp
enum class WaitResult : UInt32 {
```

内核对象等待结果。

#### `Signaled`（枚举值）

```cpp
Signaled = 0
```

对象已触发。

#### `Abandoned`（枚举值）

```cpp
Abandoned = 0x80
```

互斥体被上一个持有者遗弃（持有者线程/进程已退出）。

#### `Timeout`（枚举值）

```cpp
Timeout = 0x102
```

超时。

#### `Failed`（枚举值）

```cpp
Failed = 0xFFFFFFFFu
```

等待失败（句柄无效等）。

#### `ToString`（方法）

```cpp
inline const char* ToString(WaitResult result) noexcept
```

把等待结果转成稳定文本。

- 参数 `result`：等待结果。
- 返回：例如 `"Signaled"`。
#### `EventResetMode`（类型）

```cpp
enum class EventResetMode : UInt32 {
```

自动/手动重置事件。

#### `AutoReset`（枚举值）

```cpp
AutoReset = 0
```

等待被满足后自动复位（一对一唤醒）。

#### `ManualReset`（枚举值）

```cpp
ManualReset = 1
```

保持触发状态，直到显式 `Reset`（一对多唤醒）。

#### `TranslateWait`（方法）

```cpp
inline WaitResult TranslateWait(DWORD status) noexcept
```

把等待返回值翻译成枚举。

- 参数 `status`：Win32 等待返回值。
- 返回：对应枚举。
#### `NamedEvent`（类型）

```cpp
class NamedEvent final {
```

命名事件对象（跨进程）。

#### `NamedEvent::NamedEvent`（方法）

```cpp
NamedEvent()
```

构造空对象。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedEvent::Create`（方法）

```cpp
static NamedEvent Create(const String& name, EventResetMode mode, bool initialState = false, bool* createdNew = nullptr)
```

创建或打开命名事件。

- 参数 `name`：对象名；允许 `Global\\` / `Local\\` 前缀。
- 参数 `mode`：复位方式。
- 参数 `initialState`：初始是否触发。
- 参数 `createdNew`：可选输出：是否新建。
- 返回：事件对象；失败时 `IsValid` 为 false。
#### `NamedEvent::Open`（方法）

```cpp
static NamedEvent Open(const String& name)
```

打开已存在的命名事件。

- 参数 `name`：对象名。
- 返回：事件对象；不存在时 `IsValid` 为 false。
#### `NamedEvent::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `NamedEvent::Name`（方法）

```cpp
const String& Name() const noexcept
```

对象名。

- 返回：名字；无效对象返回空串。
#### `NamedEvent::Get`（方法）

```cpp
NativeHandle Get() const noexcept
```

取原始句柄。

- 返回：句柄。
#### `NamedEvent::Set`（方法）

```cpp
bool Set() noexcept
```

置为触发状态。

- 返回：成功时为 true。
#### `NamedEvent::Reset`（方法）

```cpp
bool Reset() noexcept
```

置为未触发状态。

- 返回：成功时为 true。
#### `NamedEvent::Wait`（方法）

```cpp
WaitResult Wait(UInt32 timeoutMilliseconds = Internal::InfiniteTimeout) const noexcept
```

等待事件触发。

- 参数 `timeoutMilliseconds`：超时毫秒数；默认无限等待。
- 返回：等待结果。
#### `NamedMutex`（类型）

```cpp
class NamedMutex final {
```

命名互斥体（跨进程互斥）。

#### `NamedMutex::NamedMutex`（方法）

```cpp
NamedMutex()
```

构造空对象。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedMutex::Create`（方法）

```cpp
static NamedMutex Create(const String& name, bool initialOwner = false, bool* createdNew = nullptr)
```

创建或打开命名互斥体。

- 参数 `name`：对象名。
- 参数 `initialOwner`：创建时是否立即持有。
- 参数 `createdNew`：可选输出：是否新建。
- 返回：互斥体对象；失败时 `IsValid` 为 false。
#### `NamedMutex::Open`（方法）

```cpp
static NamedMutex Open(const String& name)
```

打开已存在的命名互斥体。

- 参数 `name`：对象名。
- 返回：互斥体对象；不存在时 `IsValid` 为 false。
#### `NamedMutex::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `NamedMutex::Name`（方法）

```cpp
const String& Name() const noexcept
```

对象名。

- 返回：名字。
#### `NamedMutex::Get`（方法）

```cpp
NativeHandle Get() const noexcept
```

取原始句柄。

- 返回：句柄。
#### `NamedMutex::Wait`（方法）

```cpp
WaitResult Wait(UInt32 timeoutMilliseconds = Internal::InfiniteTimeout) const noexcept
```

等待取得所有权。

- 参数 `timeoutMilliseconds`：超时毫秒数。
- 返回：等待结果；`Abandoned` 表示上一个持有者已崩溃，所有权仍归调用方。
#### `NamedMutex::Release`（方法）

```cpp
bool Release() noexcept
```

释放所有权。

- 返回：成功时为 true。
#### `NamedSemaphore`（类型）

```cpp
class NamedSemaphore final {
```

命名信号量（跨进程计数信号量）。

#### `NamedSemaphore::NamedSemaphore`（方法）

```cpp
NamedSemaphore()
```

构造空对象。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedSemaphore::Create`（方法）

```cpp
static NamedSemaphore Create(const String& name, Int32 initialCount, Int32 maximumCount, bool* createdNew = nullptr)
```

创建或打开命名信号量。

- 参数 `name`：对象名。
- 参数 `initialCount`：初始计数。
- 参数 `maximumCount`：最大计数。
- 参数 `createdNew`：可选输出：是否新建。
- 返回：信号量对象；失败时 `IsValid` 为 false。
#### `NamedSemaphore::Open`（方法）

```cpp
static NamedSemaphore Open(const String& name)
```

打开已存在的命名信号量。

- 参数 `name`：对象名。
- 返回：信号量对象；不存在时 `IsValid` 为 false。
#### `NamedSemaphore::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `NamedSemaphore::Name`（方法）

```cpp
const String& Name() const noexcept
```

对象名。

- 返回：名字。
#### `NamedSemaphore::Get`（方法）

```cpp
NativeHandle Get() const noexcept
```

取原始句柄。

- 返回：句柄。
#### `NamedSemaphore::Wait`（方法）

```cpp
WaitResult Wait(UInt32 timeoutMilliseconds = Internal::InfiniteTimeout) const noexcept
```

等待计数减一。

- 参数 `timeoutMilliseconds`：超时毫秒数。
- 返回：等待结果。
#### `NamedSemaphore::Release`（方法）

```cpp
bool Release(Int32 count = 1) noexcept
```

增加计数。

- 参数 `count`：增加量。
- 返回：成功时为 true（超过最大值时失败）。
#### `JobStatistics`（类型）

```cpp
struct JobStatistics {
```

作业统计快照（时间单位为 100 纳秒）。

#### `JobStatistics::TotalUserTime`（字段）

```cpp
UInt64 TotalUserTime
```

累计用户态时间。

#### `JobStatistics::TotalKernelTime`（字段）

```cpp
UInt64 TotalKernelTime
```

累计内核态时间。

#### `JobStatistics::ThisPeriodUserTime`（字段）

```cpp
UInt64 ThisPeriodUserTime
```

本周期用户态时间。

#### `JobStatistics::ThisPeriodKernelTime`（字段）

```cpp
UInt64 ThisPeriodKernelTime
```

本周期内核态时间。

#### `JobStatistics::TotalPageFaultCount`（字段）

```cpp
UInt32 TotalPageFaultCount
```

缺页总数。

#### `JobStatistics::TotalProcesses`（字段）

```cpp
UInt32 TotalProcesses
```

曾经加入作业的进程总数。

#### `JobStatistics::ActiveProcesses`（字段）

```cpp
UInt32 ActiveProcesses
```

当前活动进程数。

#### `JobStatistics::TotalTerminatedProcesses`（字段）

```cpp
UInt32 TotalTerminatedProcesses
```

已终止进程数。

#### `JobLimits`（类型）

```cpp
struct JobLimits {
```

作业限制快照。

#### `JobLimits::Flags`（字段）

```cpp
UInt32 Flags
```

限制标志位（`JOB_OBJECT_LIMIT_*`）。

#### `JobLimits::ActiveProcessLimit`（字段）

```cpp
UInt32 ActiveProcessLimit
```

活动进程上限（仅当 ActiveProcess 标志置位时有意义）。

#### `JobLimits::ProcessMemoryLimit`（字段）

```cpp
UInt64 ProcessMemoryLimit
```

单进程内存上限（字节）。

#### `JobLimits::JobMemoryLimit`（字段）

```cpp
UInt64 JobMemoryLimit
```

作业总内存上限（字节）。

#### `JobObject`（类型）

```cpp
class JobObject final {
```

作业对象：把一组进程作为整体管理（限制、统计、一次性终止）。 对应 Win32 的 Job Object，可用于沙箱、批处理与「关宿主即杀子进程」。

- 说明：只做句柄所有权与常用查询/设置，不封装 I/O 完成端口与 UI 限制。 同名作业与命名事件一样共享系统命名空间；匿名作业用空名字创建。
#### `JobObject::LimitActiveProcess`（字段）

```cpp
static constexpr UInt32 LimitActiveProcess = 0x00000008u
```

活动进程数上限标志。

#### `JobObject::LimitDieOnUnhandledException`（字段）

```cpp
static constexpr UInt32 LimitDieOnUnhandledException = 0x00000400u
```

未处理异常即终止进程标志。

#### `JobObject::LimitBreakawayOk`（字段）

```cpp
static constexpr UInt32 LimitBreakawayOk = 0x00000800u
```

允许子进程脱离作业标志。

#### `JobObject::LimitSilentBreakawayOk`（字段）

```cpp
static constexpr UInt32 LimitSilentBreakawayOk = 0x00001000u
```

允许静默脱离作业标志。

#### `JobObject::LimitKillOnJobClose`（字段）

```cpp
static constexpr UInt32 LimitKillOnJobClose = 0x00002000u
```

作业最后一个句柄关闭时终止全部进程。

#### `JobObject::LimitProcessMemory`（字段）

```cpp
static constexpr UInt32 LimitProcessMemory = 0x00000100u
```

限制单进程内存标志。

#### `JobObject::LimitJobMemory`（字段）

```cpp
static constexpr UInt32 LimitJobMemory = 0x00000200u
```

限制作业总内存标志。

#### `JobObject::JobObject`（方法）

```cpp
JobObject()
```

构造空对象。

#### `JobObject::JobObject`（方法）

```cpp
JobObject(JobObject&&) noexcept
```

移动构造。

#### `JobObject::operator`（方法）

```cpp
JobObject& operator=(JobObject&&) noexcept
```

移动赋值。

#### `JobObject::JobObject`（方法）

```cpp
JobObject(const JobObject&)
```

构造 `JobObject`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const JobObject&`。
#### `JobObject::operator`（方法）

```cpp
JobObject& operator=(const JobObject&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const JobObject&`。
- 返回：操作结果。
#### `JobObject::Create`（方法）

```cpp
static JobObject Create(const String& name = String(), bool* createdNew = nullptr)
```

创建或打开命名作业；空名字创建匿名作业。

- 参数 `name`：作业名；允许 `Global\\` / `Local\\` 前缀。
- 参数 `createdNew`：可选输出：是否新建。
- 返回：作业对象；失败时 `IsValid` 为 false。
#### `JobObject::Open`（方法）

```cpp
static JobObject Open(const String& name)
```

打开已存在的命名作业。

- 参数 `name`：作业名。
- 返回：作业对象；不存在时 `IsValid` 为 false。
#### `JobObject::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `JobObject::Name`（方法）

```cpp
const String& Name() const noexcept
```

作业名（匿名作业为空串）。

- 返回：名字。
#### `JobObject::Get`（方法）

```cpp
NativeHandle Get() const noexcept
```

取原始句柄。

- 返回：句柄。
#### `JobObject::Close`（方法）

```cpp
void Close() noexcept
```

提前关闭句柄（之后对象无效）。

#### `JobObject::AssignProcess`（方法）

```cpp
bool AssignProcess(NativeHandle process) noexcept
```

把进程加入作业。

- 参数 `process`：进程句柄（需 `PROCESS_SET_QUOTA` 权限）。
- 返回：成功返回 true。
#### `JobObject::Terminate`（方法）

```cpp
bool Terminate(UInt32 exitCode = 1) noexcept
```

终止作业内全部进程。

- 参数 `exitCode`：进程退出码。
- 返回：成功返回 true。
#### `JobObject::QueryStatistics`（方法）

```cpp
bool QueryStatistics(JobStatistics& statistics) const noexcept
```

查询基本统计。

- 参数 `statistics`：输出统计。
- 返回：成功返回 true。
#### `JobObject::QueryLimits`（方法）

```cpp
bool QueryLimits(JobLimits& limits) const noexcept
```

查询扩展限制。

- 参数 `limits`：输出限制。
- 返回：成功返回 true。
#### `JobObject::SetLimitFlags`（方法）

```cpp
bool SetLimitFlags(UInt32 flags) noexcept
```

整体替换限制标志位（保留其他限制数值）。

- 参数 `flags`：新标志位。
- 返回：成功返回 true。
#### `JobObject::SetActiveProcessLimit`（方法）

```cpp
bool SetActiveProcessLimit(UInt32 limit) noexcept
```

设置活动进程上限并置位对应标志。

- 参数 `limit`：上限（0 表示不限制）。
- 返回：成功返回 true。
#### `JobObject::SetProcessMemoryLimit`（方法）

```cpp
bool SetProcessMemoryLimit(UInt64 bytes) noexcept
```

设置单进程内存上限。

- 参数 `bytes`：字节数（0 表示不限制）。
- 返回：成功返回 true。
#### `JobObject::SetJobMemoryLimit`（方法）

```cpp
bool SetJobMemoryLimit(UInt64 bytes) noexcept
```

设置作业总内存上限。

- 参数 `bytes`：字节数（0 表示不限制）。
- 返回：成功返回 true。
## ASL/OSLibrary/Windows/Memory.h

#### `PageProtection`（类型）

```cpp
enum class PageProtection : UInt32 {
```

页保护属性（数值与 `PAGE_*` 一致）。

#### `NoAccess`（枚举值）

```cpp
NoAccess = 0x01
```

禁止任何访问。

#### `ReadOnly`（枚举值）

```cpp
ReadOnly = 0x02
```

只读。

#### `ReadWrite`（枚举值）

```cpp
ReadWrite = 0x04
```

读写。

#### `WriteCopy`（枚举值）

```cpp
WriteCopy = 0x08
```

写时复制。

#### `Execute`（枚举值）

```cpp
Execute = 0x10
```

仅执行。

#### `ExecuteRead`（枚举值）

```cpp
ExecuteRead = 0x20
```

执行 + 读。

#### `ExecuteReadWrite`（枚举值）

```cpp
ExecuteReadWrite = 0x40
```

执行 + 读写。

#### `ExecuteWriteCopy`（枚举值）

```cpp
ExecuteWriteCopy = 0x80
```

执行 + 写时复制。

#### `ToString`（方法）

```cpp
inline const char* ToString(PageProtection protection) noexcept
```

把保护属性转成稳定文本。

- 参数 `protection`：保护属性。
- 返回：例如 `"ReadWrite"`。
#### `PageState`（类型）

```cpp
enum class PageState : UInt32 {
```

页状态（数值与 `MEM_*` 一致）。

#### `Commit`（枚举值）

```cpp
Commit = 0x1000
```

已提交（占用物理存储 / 页面文件）。

#### `Reserve`（枚举值）

```cpp
Reserve = 0x2000
```

已保留但未提交（只占地址空间）。

#### `Free`（枚举值）

```cpp
Free = 0x10000
```

空闲。

#### `VirtualRegionInfo`（类型）

```cpp
struct VirtualRegionInfo {
```

一段虚拟地址区域的描述（对应 `MEMORY_BASIC_INFORMATION`）。

- 说明：名字不能叫 `MemoryRegionInfo`：Windows SDK 从 Win10 起在**全局命名空间** 定义了同名类型（配合 `QueryVirtualMemoryInformation`）， 用户一旦 `using namespace ASL::OSLibrary::Windows;` 就会歧义。
#### `VirtualRegionInfo::BaseAddress`（字段）

```cpp
UInt64 BaseAddress
```

区域起始地址（页对齐）。

#### `VirtualRegionInfo::AllocationBase`（字段）

```cpp
UInt64 AllocationBase
```

所属分配块的起始地址（`VirtualAlloc` 返回的地址）。

#### `VirtualRegionInfo::AllocationProtect`（字段）

```cpp
PageProtection AllocationProtect = PageProtection::NoAccess
```

分配时的保护属性。

#### `VirtualRegionInfo::RegionSize`（字段）

```cpp
UInt64 RegionSize
```

区域大小（字节）。

#### `VirtualRegionInfo::State`（字段）

```cpp
PageState State = PageState::Free
```

当前状态。

#### `VirtualRegionInfo::Protection`（字段）

```cpp
PageProtection Protection = PageProtection::NoAccess
```

当前保护属性。

#### `VirtualRegionInfo::Type`（字段）

```cpp
UInt32 Type
```

区域类型（`MEM_IMAGE` / `MEM_MAPPED` / `MEM_PRIVATE`）。

#### `VirtualMemory`（类型）

```cpp
class VirtualMemory final {
```

虚拟内存静态门面。

#### `VirtualMemory::PageSize`（方法）

```cpp
static UInt32 PageSize() noexcept
```

系统页大小（字节），通常是 4096。

- 返回：页大小。
#### `VirtualMemory::AllocationGranularity`（方法）

```cpp
static UInt32 AllocationGranularity() noexcept
```

地址空间分配粒度（字节），通常是 64KB。

- 返回：分配粒度。
#### `VirtualMemory::RoundToGranularity`（方法）

```cpp
static SizeType RoundToGranularity(SizeType bytes) noexcept
```

按分配粒度向上取整。

- 参数 `bytes`：字节数。
- 返回：取整后的字节数。
#### `VirtualMemory::RoundToPage`（方法）

```cpp
static SizeType RoundToPage(SizeType bytes) noexcept
```

按页大小向上取整。

- 参数 `bytes`：字节数。
- 返回：取整后的字节数。
#### `VirtualMemory::Allocate`（方法）

```cpp
static void* Allocate(SizeType bytes, PageProtection protection = PageProtection::ReadWrite) noexcept
```

保留并提交一块内存（`VirtualAlloc(MEM_RESERVE|MEM_COMMIT)`）。

- 参数 `bytes`：字节数。
- 参数 `protection`：保护属性。
- 返回：起始地址；失败时返回 nullptr。
#### `VirtualMemory::Reserve`（方法）

```cpp
static void* Reserve(SizeType bytes) noexcept
```

只保留地址空间，不提交（`VirtualAlloc(MEM_RESERVE)`）。

- 参数 `bytes`：字节数。
- 返回：起始地址；失败时返回 nullptr。
#### `VirtualMemory::Commit`（方法）

```cpp
static bool Commit(void* address, SizeType bytes, PageProtection protection = PageProtection::ReadWrite) noexcept
```

提交已保留的地址空间。

- 参数 `address`：起始地址（必须落在已保留区域内）。
- 参数 `bytes`：字节数。
- 参数 `protection`：保护属性。
- 返回：成功时为 true。
#### `VirtualMemory::Decommit`（方法）

```cpp
static bool Decommit(void* address, SizeType bytes = 0) noexcept
```

撤销提交（保留地址空间，释放物理存储）。

- 参数 `address`：起始地址。
- 参数 `bytes`：字节数；0 表示整块。
- 返回：成功时为 true。
#### `VirtualMemory::Release`（方法）

```cpp
static bool Release(void* address) noexcept
```

释放整块（保留 + 提交一起归还）。

- 参数 `address`：`VirtualAlloc` 返回的地址。
- 返回：成功时为 true。
- 说明：按 Win32 的规则，释放时 `dwSize` 必须是 0。
#### `VirtualMemory::Protect`（方法）

```cpp
static bool Protect(void* address, SizeType bytes, PageProtection protection, PageProtection* previous = nullptr) noexcept
```

修改保护属性。

- 参数 `address`：起始地址。
- 参数 `bytes`：字节数。
- 参数 `protection`：新属性。
- 参数 `previous`：可选输出：旧属性。
- 返回：成功时为 true。
#### `VirtualMemory::FlushInstructionCache`（方法）

```cpp
static bool FlushInstructionCache(const void* address, SizeType bytes) noexcept
```

刷新一段代码地址的指令缓存（`FlushInstructionCache`）。

- 参数 `address`：代码起始地址。
- 参数 `bytes`：字节数。
- 返回：成功时为 true。
- 说明：x86-64 的指令缓存与数据缓存硬件保持一致，但 Windows 仍要求 JIT 在写入代码或切换可执行保护之后调用本接口；ARM64 上它是必须的。
#### `VirtualMemory::Query`（方法）

```cpp
static bool Query(const void* address, VirtualRegionInfo& info) noexcept
```

查询地址所在区域。

- 参数 `address`：任意地址。
- 参数 `info`：输出结构。
- 返回：地址属于本进程时为 true。
#### `VirtualMemory::WorkingSetBytes`（方法）

```cpp
static UInt64 WorkingSetBytes() noexcept
```

当前进程的工作集大小（字节）。

- 返回：工作集字节数；查询失败时返回 0。
#### `VirtualMemory::PrivateBytes`（方法）

```cpp
static UInt64 PrivateBytes() noexcept
```

当前进程的私有提交大小（字节）。

- 返回：字节数；查询失败时返回 0。
#### `VirtualMemory::TrimWorkingSet`（方法）

```cpp
static bool TrimWorkingSet() noexcept
```

把工作集尽量换出（`SetProcessWorkingSetSize(-1, -1)`）。

- 返回：成功时为 true。
- 说明：主要用于"空闲后释放物理内存"的场景，之后访问会再缺页换入。
#### `VirtualMemory::AvailableVirtualBytes`（方法）

```cpp
static UInt64 AvailableVirtualBytes() noexcept
```

当前可用的用户态虚拟地址空间（字节）。

- 返回：字节数。
#### `VirtualBuffer`（类型）

```cpp
class VirtualBuffer final {
```

一块虚拟内存的 RAII 持有者。

- 说明：默认「保留 + 提交」一次性完成；需要按需提交时用 `Reserve(预留量, 首段提交量)`，之后调用 `CommitMore`。 析构自动 `MEM_RELEASE`，不可拷贝、可移动。
#### `VirtualBuffer::VirtualBuffer`（方法）

```cpp
VirtualBuffer()
```

构造空对象。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VirtualBuffer::VirtualBuffer`（方法）

```cpp
explicit VirtualBuffer(SizeType bytes, PageProtection protection = PageProtection::ReadWrite) noexcept
```

分配一块可读写的内存。

- 参数 `bytes`：字节数。
- 参数 `protection`：保护属性。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VirtualBuffer::VirtualBuffer`（方法）

```cpp
VirtualBuffer(const VirtualBuffer&)
```

构造 `VirtualBuffer`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const VirtualBuffer&`。
#### `VirtualBuffer::operator`（方法）

```cpp
VirtualBuffer& operator=(const VirtualBuffer&)
```

保存 `operator` 的状态；类型与取值范围见声明。

#### `VirtualBuffer::VirtualBuffer`（方法）

```cpp
VirtualBuffer(VirtualBuffer&& other) noexcept : data_(other.data_) , size_(other.size_) , committed_(other.committed_) , protection_(other.protection_)
```

移动构造：接管所有权。

- 参数 `other`：源对象。
- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VirtualBuffer::operator`（方法）

```cpp
VirtualBuffer& operator=(VirtualBuffer&& other) noexcept
```

移动赋值。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `VirtualBuffer::~VirtualBuffer`（方法）

```cpp
~VirtualBuffer()
```

析构时释放整块内存。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `VirtualBuffer::Reserve`（方法）

```cpp
static VirtualBuffer Reserve(SizeType reserveBytes, SizeType commitBytes = 0, PageProtection protection = PageProtection::ReadWrite) noexcept
```

保留地址空间，并只提交首段。

- 参数 `reserveBytes`：要保留的总字节数（按 64KB 取整）。
- 参数 `commitBytes`：首段提交字节数（按 4KB 取整，可为 0）。
- 参数 `protection`：保护属性。
- 返回：保留成功时返回对象；失败时 `IsValid` 为 false。
#### `VirtualBuffer::Data`（方法）

```cpp
void* Data() const noexcept
```

内存起始地址。

- 返回：地址；空对象返回 nullptr。
#### `VirtualBuffer::Size`（方法）

```cpp
SizeType Size() const noexcept
```

总保留大小（字节，已按分配粒度取整）。

- 返回：字节数。
#### `VirtualBuffer::CommittedSize`（方法）

```cpp
SizeType CommittedSize() const noexcept
```

已提交大小（字节）。

- 返回：字节数。
#### `VirtualBuffer::Protection`（方法）

```cpp
PageProtection Protection() const noexcept
```

当前保护属性。

- 返回：保护属性。
#### `VirtualBuffer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有内存。

- 返回：持有内存时为 true。
#### `VirtualBuffer::CommitMore`（方法）

```cpp
bool CommitMore(SizeType bytes) noexcept
```

在保留区内追加提交。

- 参数 `bytes`：追加的字节数（按页取整）。
- 返回：成功时为 true。
#### `VirtualBuffer::DecommitAll`（方法）

```cpp
bool DecommitAll() noexcept
```

撤销整块提交（保留地址空间）。

- 返回：成功时为 true。
#### `VirtualBuffer::Protect`（方法）

```cpp
bool Protect(PageProtection protection) noexcept
```

修改保护属性（整块）。

- 参数 `protection`：新属性。
- 返回：成功时为 true。
#### `VirtualBuffer::Clear`（方法）

```cpp
void Clear() noexcept
```

清零已提交部分。

#### `VirtualBuffer::Free`（方法）

```cpp
void Free() noexcept
```

释放整块内存。

#### `VirtualBuffer::Release`（方法）

```cpp
void* Release() noexcept
```

交出所有权（返回地址，自身变空）。

- 返回：内存地址。
## ASL/OSLibrary/Windows/Modules.h

#### `LibraryLoadFlags`（类型）

```cpp
enum class LibraryLoadFlags : UInt32 {
```

动态库加载标志（对应 `LoadLibraryEx` 的 dwFlags）。

#### `Default`（枚举值）

```cpp
Default = 0
```

默认策略：仅从"应用程序目录 + System32 + 已加载模块"里解析依赖。 这是 `LOAD_LIBRARY_SEARCH_DEFAULT_DIRS`，能挡住当前目录劫持。

#### `FromLibraryDirectory`（枚举值）

```cpp
FromLibraryDirectory
```

从 DLL 自身所在目录解析依赖。

#### `FromLoadedModules`（枚举值）

```cpp
FromLoadedModules
```

只解析已加载模块（不搜索磁盘）。

#### `ExplicitOnly`（枚举值）

```cpp
ExplicitOnly
```

只使用显式给出的搜索路径（配合 `LOAD_LIBRARY_SEARCH_USER_DIRS`）。

#### `DataFileOnly`（枚举值）

```cpp
DataFileOnly
```

只把 DLL 当作数据文件映射，不执行 DllMain（用于检查/读资源）。

#### `ModuleNameEquals`（方法）

```cpp
inline bool ModuleNameEquals(const String& left, const String& right) noexcept
```

ASCII 大小写无关比较（模块名 / 文件名场景足够，不需要 Unicode 折叠）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：忽略大小写后相等时为 true。
#### `ModuleEntry`（类型）

```cpp
struct ModuleEntry final {
```

一个已加载模块的摘要信息。

#### `ModuleEntry::Base`（字段）

```cpp
NativeHandle Base = nullptr
```

模块基址。

#### `ModuleEntry::Path`（字段）

```cpp
String Path
```

完整路径（UTF-8）。

#### `ModuleEntry::Name`（字段）

```cpp
String Name
```

模块名（含扩展名，不含目录）。

#### `ModuleEntry::Size`（字段）

```cpp
UInt32 Size
```

映像大小（字节）。

#### `ModuleEntry::NameEquals`（方法）

```cpp
bool NameEquals(const String& other) const noexcept
```

判断模块名是否匹配（Windows 的文件名与模块名不区分大小写）。

- 参数 `other`：要比较的名字，例如 "kernel32.dll"。
- 返回：匹配时 true。
#### `ExportedSymbol`（类型）

```cpp
struct ExportedSymbol final {
```

一个导出符号。

#### `ExportedSymbol::Name`（字段）

```cpp
String Name
```

符号名；按序号导出且没有名字时为空。

#### `ExportedSymbol::Ordinal`（字段）

```cpp
UInt32 Ordinal
```

序号。

#### `ExportedSymbol::Address`（字段）

```cpp
UInt64 Address
```

符号地址（模块内地址，不是解锁后的指针）。

#### `ExportedSymbol::Forwarded`（字段）

```cpp
bool Forwarded = false
```

是否为前向导出（转发到另一个 DLL!函数）。

#### `ExportedSymbol::Forwarder`（字段）

```cpp
String Forwarder
```

前向导出的目标，例如 "NTDLL.RtlSizeHeap"。

#### `TranslateLoadFlags`（方法）

```cpp
inline UInt32 TranslateLoadFlags(LibraryLoadFlags flags) noexcept
```

把强类型加载标志翻译成 `LoadLibraryExW` 的位标志。

- 参数 `flags`：加载策略。
- 返回：位标志。
#### `BaseNameOf`（方法）

```cpp
inline String BaseNameOf(const String& path)
```

取模块的基础文件名（去目录）。

- 参数 `path`：路径。
- 返回：文件名。
#### `DynamicLibrary`（类型）

```cpp
class DynamicLibrary final {
```

一个已加载的动态库（RAII）。只可移动，不可拷贝。

#### `DynamicLibrary::DynamicLibrary`（方法）

```cpp
DynamicLibrary() noexcept
```

构造空对象（未加载）。

#### `DynamicLibrary::DynamicLibrary`（方法）

```cpp
explicit DynamicLibrary(NativeHandle module) noexcept : library(module)
```

接管一个模块句柄（不增加引用计数）。

- 参数 `module`：模块基址。
#### `DynamicLibrary::Load`（方法）

```cpp
static DynamicLibrary Load(const String& path, LibraryLoadFlags flags = LibraryLoadFlags::Default)
```

按路径加载 DLL；失败抛 `Win32Exception`。

- 参数 `path`：DLL 路径或模块名。
- 参数 `flags`：加载策略。
- 返回：已加载对象。
#### `DynamicLibrary::TryLoad`（方法）

```cpp
static DynamicLibrary TryLoad( const String& path, LibraryLoadFlags flags = LibraryLoadFlags::Default) noexcept
```

尝试按路径加载 DLL；失败返回未加载的空对象。

- 参数 `path`：DLL 路径或模块名。
- 参数 `flags`：加载策略。
- 返回：已加载对象或空对象。
#### `DynamicLibrary::IsLoaded`（方法）

```cpp
bool IsLoaded() const noexcept
```

是否已成功加载。

- 返回：已加载时 true。
#### `DynamicLibrary::Handle`（方法）

```cpp
NativeHandle Handle() const noexcept
```

模块基址。

- 返回：句柄；未加载时为 nullptr。
#### `DynamicLibrary::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

显式判断运算符（便于 `if (library)`）。

- 返回：已加载时 true。
#### `DynamicLibrary::Path`（方法）

```cpp
String Path() const noexcept
```

模块完整路径（UTF-8）。

- 返回：失败时返回空串。
#### `DynamicLibrary::Name`（方法）

```cpp
String Name() const
```

模块名（含扩展名，不含目录）。

- 返回：未加载时返回空串。
#### `DynamicLibrary::SymbolAddress`（方法）

```cpp
void* SymbolAddress(const String& name) const noexcept
```

取符号地址（raw）。

- 参数 `name`：符号名。
- 返回：地址；不存在时返回 nullptr。
#### `DynamicLibrary::SymbolAddress`（方法）

```cpp
void* SymbolAddress(UInt32 ordinal) const noexcept
```

取符号地址（按序号）。

- 参数 `ordinal`：序号。
- 返回：地址；不存在时返回 nullptr。
#### `DynamicLibrary::GetSymbol`（方法）

```cpp
T GetSymbol(const String& name) const noexcept
```

按类型取符号；不存在时返回 nullptr。

- 参数 `name`：符号名。
- 类型参数 `T`：函数指针类型。
- 返回：函数指针。
#### `DynamicLibrary::RequireSymbol`（方法）

```cpp
T RequireSymbol(const String& name) const
```

按类型取符号；不存在时抛异常。

- 参数 `name`：符号名。
- 类型参数 `T`：函数指针类型。
- 返回：函数指针。
#### `DynamicLibrary::HasSymbol`（方法）

```cpp
bool HasSymbol(const String& name) const noexcept
```

是否存在指定名字的导出。

- 参数 `name`：符号名。
- 返回：存在时 true。
#### `DynamicLibrary::Pin`（方法）

```cpp
bool Pin() const noexcept
```

固定（增加一次引用计数），使模块在进程生命周期内不被卸载。

- 返回：是否成功。
- 说明：LoadLibraryEx 每调用一次引用计数加一，FreeLibrary 减一。 插件宿主把 DLL 交给别的线程长期使用时，可以调一次 Pin()， 之后本对象析构也只减掉它自己那一份。
#### `DynamicLibrary::Exports`（方法）

```cpp
Collections::List<ExportedSymbol> Exports() const
```

枚举本模块的导出符号。

- 返回：符号列表；不是有效 PE 映像时为空。
#### `DynamicLibrary::Share`（方法）

```cpp
DynamicLibrary Share() const
```

同时给本对象与另一个对象共享所有权（引用计数 +1）。

- 返回：持有同一模块的新对象。
#### `DynamicLibrary::Unload`（方法）

```cpp
void Unload() noexcept
```

提前卸载（之后 IsLoaded 为 false）。

#### `DynamicLibrary::Release`（方法）

```cpp
NativeHandle Release() noexcept
```

交出句柄所有权（调用方负责 FreeLibrary）。

- 返回：句柄。
#### `Modules`（类型）

```cpp
class Modules final {
```

进程内模块查询与地址归属。

#### `Modules::Modules`（方法）

```cpp
Modules()
```

禁用实例化。

#### `Modules::ExecutablePath`（方法）

```cpp
static String ExecutablePath()
```

取当前进程的可执行文件完整路径。

- 返回：路径；失败时返回空串。
#### `Modules::Find`（方法）

```cpp
static NativeHandle Find(const String& name) noexcept
```

取某个模块的基址（按名字，不需要先加载）。

- 参数 `name`：模块名，例如 "kernel32.dll"。
- 返回：基址；未加载时返回 nullptr。
#### `Modules::Open`（方法）

```cpp
static DynamicLibrary Open(const String& name) noexcept
```

按名字取模块，并包装成可查询导出表的对象（不转移所有权）。

- 参数 `name`：模块名。
- 返回：对象；模块未加载时为空对象。
#### `Modules::FindEntry`（方法）

```cpp
static bool FindEntry(const String& name, ModuleEntry& entry)
```

按名字找已加载的模块（大小写无关）。

- 参数 `name`：模块名，例如 "kernel32.dll"。
- 参数 `entry`：输出：命中的模块信息。
- 返回：找到时 true。
#### `Modules::Enumerate`（方法）

```cpp
static Collections::List<ModuleEntry> Enumerate()
```

枚举当前进程已加载的全部模块。

- 返回：模块列表。
#### `Modules::PathOf`（方法）

```cpp
static String PathOf(NativeHandle module) noexcept
```

取模块完整路径。

- 参数 `module`：模块基址。
- 返回：路径；失败时返回空串。
#### `Modules::SizeOf`（方法）

```cpp
static UInt32 SizeOf(NativeHandle module) noexcept
```

取模块映像大小（字节）。

- 参数 `module`：模块基址。
- 返回：大小；失败时返回 0。
#### `Modules::Locate`（方法）

```cpp
static SizeType Locate(const void* address, NativeHandle& module) noexcept
```

判断一个地址落在哪个模块内（崩溃报告 / 符号化的常用起点）。

- 参数 `address`：地址。
- 参数 `module`：输出：所属模块基址。
- 返回：模块偏移；不属于任何模块时返回 `InvalidIndex`。
#### `Modules::DescribeAddress`（方法）

```cpp
static String DescribeAddress(const void* address)
```

把地址格式化成 "模块名+0x1A2B"（日志 / 崩溃报告用）。

- 参数 `address`：地址。
- 返回：文本；无法归属时形如 "0x7FFC..."。
#### `Modules::SystemPathOf`（方法）

```cpp
static String SystemPathOf(const String& name) noexcept
```

取系统目录下的模块完整路径（不加载）。

- 参数 `name`：模块名，例如 "kernel32.dll" 或 "vcruntime140.dll"。
- 返回：路径；不存在时返回空串。
#### `Modules::SiblingPath`（方法）

```cpp
static String SiblingPath(NativeHandle module, const String& fileName)
```

取"本 DLL 同目录下的某个文件"的完整路径（插件定位自带资源用）。

- 参数 `module`：模块基址。
- 参数 `fileName`：同目录下的文件名。
- 返回：路径；模块无效时返回空串。
## ASL/OSLibrary/Windows/NamedPipe.h

#### `PipeDirection`（类型）

```cpp
enum class PipeDirection : UInt32 {
```

管道方向。

#### `In`（枚举值）

```cpp
In = 0
```

只允许客户端写入、服务端读取。

#### `Out`（枚举值）

```cpp
Out = 1
```

只允许服务端写入、客户端读取。

#### `InOut`（枚举值）

```cpp
InOut = 2
```

双向。

#### `PipeTransmissionMode`（类型）

```cpp
enum class PipeTransmissionMode : UInt32 {
```

传输模式。

#### `Byte`（枚举值）

```cpp
Byte = 0
```

字节流：没有消息边界。

#### `Message`（枚举值）

```cpp
Message = 1
```

消息流：每次写入对应一次读取。

#### `NamedPipeOptions`（类型）

```cpp
struct NamedPipeOptions {
```

管道创建参数。

#### `NamedPipeOptions::Direction`（字段）

```cpp
PipeDirection Direction = PipeDirection::InOut
```

方向。

#### `NamedPipeOptions::Mode`（字段）

```cpp
PipeTransmissionMode Mode = PipeTransmissionMode::Byte
```

传输模式。

#### `NamedPipeOptions::InBufferSize`（字段）

```cpp
UInt32 InBufferSize
```

输入缓冲区字节数（0 表示用系统默认值）。

#### `NamedPipeOptions::OutBufferSize`（字段）

```cpp
UInt32 OutBufferSize
```

输出缓冲区字节数（0 表示用系统默认值）。

#### `NamedPipeOptions::DefaultTimeoutMilliseconds`（字段）

```cpp
UInt32 DefaultTimeoutMilliseconds
```

默认超时（毫秒）；0 表示 50ms 的系统默认值。

#### `NormalizePipeName`（方法）

```cpp
inline std::wstring NormalizePipeName(const String& name)
```

把用户给的名字规范成 `\\.\pipe\name`。

- 参数 `name`：管道名。
- 返回：规范化后的名字。
#### `NamedPipeServer`（类型）

```cpp
class NamedPipeServer final {
```

命名管道服务端。

- 说明：一个实例对应一次连接。要并发服务多个客户端，需要创建多个实例 （`Create` 的 `maxInstances` > 1）并各自调用 `Connect`。
#### `NamedPipeServer::UnlimitedInstances`（字段）

```cpp
static constexpr UInt32 UnlimitedInstances = 255
```

实例数上限（`PIPE_UNLIMITED_INSTANCES`）。

#### `NamedPipeServer::NamedPipeServer`（方法）

```cpp
NamedPipeServer()
```

构造空对象。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeServer::Create`（方法）

```cpp
static NamedPipeServer Create(const String& name, const NamedPipeOptions& options = NamedPipeOptions(), UInt32 maxInstances = 1, bool firstInstance = false)
```

创建命名管道实例。

- 参数 `name`：管道名（可省略 `\\.\pipe\` 前缀）。
- 参数 `options`：创建参数。
- 参数 `maxInstances`：最大实例数（1..255）。
- 参数 `firstInstance`：是否独占名字（已存在同名管道时创建失败）。
- 返回：服务端对象；失败时 `IsValid` 为 false。
#### `NamedPipeServer::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `NamedPipeServer::Name`（方法）

```cpp
const String& Name() const noexcept
```

管道名。

- 返回：创建时传入的名字。
#### `NamedPipeServer::Get`（方法）

```cpp
NativeHandle Get() const noexcept
```

取原始句柄。

- 返回：句柄。
#### `NamedPipeServer::Connect`（方法）

```cpp
bool Connect() noexcept
```

等待客户端连接（阻塞）。

- 返回：连接成功（或客户端早已连上）时为 true。
- 说明：没有客户端时会一直阻塞。需要可控等待请先在客户端侧连上来， 或者把本调用放到工作线程里。
#### `NamedPipeServer::Read`（方法）

```cpp
Int32 Read(void* buffer, SizeType size) noexcept
```

读取数据（阻塞，直到有数据或对端关闭）。

- 参数 `buffer`：目标缓冲。
- 参数 `size`：最多读取的字节数。
- 返回：读到的字节数；0 表示对端已关闭；-1 表示失败。
#### `NamedPipeServer::ReadText`（方法）

```cpp
String ReadText(SizeType maxBytes = 4096)
```

读取文本。

- 参数 `maxBytes`：最多读取的字节数。
- 返回：读到的 UTF-8 文本；对端关闭或失败时返回空串。
#### `NamedPipeServer::Write`（方法）

```cpp
Int32 Write(const void* data, SizeType size) noexcept
```

写入数据。

- 参数 `data`：源数据。
- 参数 `size`：字节数。
- 返回：写入的字节数；-1 表示失败。
#### `NamedPipeServer::WriteText`（方法）

```cpp
Int32 WriteText(const String& text) noexcept
```

写入文本。

- 参数 `text`：UTF-8 文本。
- 返回：写入的字节数；-1 表示失败。
#### `NamedPipeServer::Flush`（方法）

```cpp
bool Flush() noexcept
```

刷出缓冲区，确保对端能立刻收到。

- 返回：成功时为 true。
#### `NamedPipeServer::Disconnect`（方法）

```cpp
bool Disconnect() noexcept
```

断开当前客户端，准备下一次 `Connect`。

- 返回：成功时为 true。
#### `NamedPipeServer::Close`（方法）

```cpp
void Close() noexcept
```

关闭管道。

#### `NamedPipeClient`（类型）

```cpp
class NamedPipeClient final {
```

命名管道客户端。

#### `NamedPipeClient::NamedPipeClient`（方法）

```cpp
NamedPipeClient()
```

构造空对象。

- 返回：返回操作结果或计算值；失败条件见方法说明。
#### `NamedPipeClient::Connect`（方法）

```cpp
static NamedPipeClient Connect(const String& name, PipeTransmissionMode mode = PipeTransmissionMode::Byte, UInt32 timeoutMilliseconds = 5000)
```

连接命名管道服务端。

- 参数 `name`：管道名（可省略 `\\.\pipe\` 前缀）。
- 参数 `mode`：期望的读取模式（消息模式下每次读对应一次写）。
- 参数 `timeoutMilliseconds`：等待服务端出现的最长时间。
- 返回：客户端对象；失败时 `IsValid` 为 false。
#### `NamedPipeClient::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效句柄。

- 返回：有效时为 true。
#### `NamedPipeClient::Name`（方法）

```cpp
const String& Name() const noexcept
```

管道名。

- 返回：连接时传入的名字。
#### `NamedPipeClient::Get`（方法）

```cpp
NativeHandle Get() const noexcept
```

取原始句柄。

- 返回：句柄。
#### `NamedPipeClient::Read`（方法）

```cpp
Int32 Read(void* buffer, SizeType size) noexcept
```

读取数据（阻塞）。

- 参数 `buffer`：目标缓冲。
- 参数 `size`：最多读取的字节数。
- 返回：读到的字节数；0 表示服务端已关闭；-1 表示失败。
#### `NamedPipeClient::ReadText`（方法）

```cpp
String ReadText(SizeType maxBytes = 4096)
```

读取文本。

- 参数 `maxBytes`：最多读取的字节数。
- 返回：读到的 UTF-8 文本。
#### `NamedPipeClient::Write`（方法）

```cpp
Int32 Write(const void* data, SizeType size) noexcept
```

写入数据。

- 参数 `data`：源数据。
- 参数 `size`：字节数。
- 返回：写入的字节数；-1 表示失败。
#### `NamedPipeClient::WriteText`（方法）

```cpp
Int32 WriteText(const String& text) noexcept
```

写入文本。

- 参数 `text`：UTF-8 文本。
- 返回：写入的字节数；-1 表示失败。
#### `NamedPipeClient::Close`（方法）

```cpp
void Close() noexcept
```

关闭连接。

## ASL/OSLibrary/Windows/NetworkInterfaces.h

#### `NetworkInterfaceInfo`（类型）

```cpp
struct NetworkInterfaceInfo final {
```

一个网络接口的只读快照。

#### `NetworkInterfaceInfo::Name`（字段）

```cpp
String Name
```

友好名（FriendlyName；为空时退回描述）。

#### `NetworkInterfaceInfo::Description`（字段）

```cpp
String Description
```

驱动描述（设备管理器中的名称）。

#### `NetworkInterfaceInfo::Index`（字段）

```cpp
UInt32 Index
```

接口索引（IfIndex）。

#### `NetworkInterfaceInfo::IfType`（字段）

```cpp
UInt32 IfType
```

IANA 接口类型（IF_TYPE_*；以太网 6、回环 24、Wi-Fi 71）。

#### `NetworkInterfaceInfo::Mtu`（字段）

```cpp
UInt32 Mtu
```

最大传输单元。

#### `NetworkInterfaceInfo::Speed`（字段）

```cpp
UInt64 Speed
```

发送链路速率（bit/s；未知为 0）。

#### `NetworkInterfaceInfo::MacAddress`（字段）

```cpp
String MacAddress
```

介质访问控制地址（"AA-BB-CC-DD-EE-FF"；无物理地址为空串）。

#### `NetworkInterfaceInfo::IPv4Addresses`（字段）

```cpp
Collections::List<String> IPv4Addresses
```

IPv4 单播地址文本（不含前缀长度）。

#### `NetworkInterfaceInfo::HasIPv6`（字段）

```cpp
bool HasIPv6 = false
```

是否存在 IPv6 单播地址。

#### `NetworkInterfaceInfo::IsUp`（字段）

```cpp
bool IsUp = false
```

是否处于 Up 状态（IfOperStatusUp）。

#### `NetworkInterfaceInfo::IsLoopback`（字段）

```cpp
bool IsLoopback = false
```

是否为软件回环接口（IF_TYPE_SOFTWARE_LOOPBACK）。

#### `NetworkInterfaceInfo::HasIPv4`（方法）

```cpp
bool HasIPv4() const noexcept
```

是否至少有一个 IPv4 地址。

- 返回：有地址返回 true。
#### `NetworkInterfaces`（类型）

```cpp
class NetworkInterfaces final {
```

本机网络接口静态门面。

#### `NetworkInterfaces::NetworkInterfaces`（方法）

```cpp
NetworkInterfaces()
```

构造 `NetworkInterfaces`：按参数初始化实例。

#### `NetworkInterfaces::Enumerate`（方法）

```cpp
static Collections::List<NetworkInterfaceInfo> Enumerate( bool includeLoopback = true)
```

枚举全部网络接口（含未连接/虚拟适配器）。

- 参数 `includeLoopback`：是否包含软件回环接口。
- 返回：接口快照列表；API 失败时为空。
#### `NetworkInterfaces::TryFind`（方法）

```cpp
static bool TryFind(const String& name, NetworkInterfaceInfo& result)
```

按名称（友好名或描述）查找接口。

- 参数 `name`：名称。
- 参数 `result`：命中的快照。
- 返回：找到返回 true。
#### `NetworkInterfaces::CountUp`（方法）

```cpp
static SizeType CountUp(bool includeLoopback = true)
```

统计处于 Up 状态的接口数。

- 参数 `includeLoopback`：是否包含软件回环接口。
- 返回：数量。
## ASL/OSLibrary/Windows/ProcessMemory.h

#### `MemoryProtection`（类型）

```cpp
enum class MemoryProtection : UInt8 {
```

内存页保护属性。

#### `NoAccess`（枚举值）

```cpp
NoAccess = 0
```

PAGE_NOACCESS。

#### `ReadOnly`（枚举值）

```cpp
ReadOnly = 1
```

PAGE_READONLY。

#### `ReadWrite`（枚举值）

```cpp
ReadWrite = 2
```

PAGE_READWRITE。

#### `WriteCopy`（枚举值）

```cpp
WriteCopy = 3
```

PAGE_WRITECOPY。

#### `Execute`（枚举值）

```cpp
Execute = 4
```

PAGE_EXECUTE。

#### `ExecuteRead`（枚举值）

```cpp
ExecuteRead = 5
```

PAGE_EXECUTE_READ。

#### `ExecuteReadWrite`（枚举值）

```cpp
ExecuteReadWrite = 6
```

PAGE_EXECUTE_READWRITE。

#### `MemoryState`（类型）

```cpp
enum class MemoryState : UInt8 {
```

地址区域提交状态。

#### `Free`（枚举值）

```cpp
Free = 0
```

未使用（MEM_FREE）。

#### `Reserved`（枚举值）

```cpp
Reserved = 1
```

已保留未提交（MEM_RESERVE）。

#### `Committed`（枚举值）

```cpp
Committed = 2
```

已提交可访问（MEM_COMMIT）。

#### `MemoryRegionType`（类型）

```cpp
enum class MemoryRegionType : UInt8 {
```

地址区域底层存储类型。

#### `Unknown`（枚举值）

```cpp
Unknown = 0
```

未定义（空闲区域）。

#### `Private`（枚举值）

```cpp
Private = 1
```

私有页（堆 / 栈等）。

#### `Mapped`（枚举值）

```cpp
Mapped = 2
```

映射文件（MEM_MAPPED）。

#### `Image`（枚举值）

```cpp
Image = 3
```

映像（EXE / DLL，MEM_IMAGE）。

#### `MemoryRegionInfo`（类型）

```cpp
struct MemoryRegionInfo {
```

进程地址空间的一个区域（VirtualQueryEx 结果）。

#### `MemoryRegionInfo::BaseAddress`（字段）

```cpp
UInt64 BaseAddress
```

区域起始地址。

#### `MemoryRegionInfo::Size`（字段）

```cpp
UInt64 Size
```

区域大小（字节）。

#### `MemoryRegionInfo::State`（字段）

```cpp
MemoryState State = MemoryState::Free
```

提交状态。

#### `MemoryRegionInfo::Protection`（字段）

```cpp
MemoryProtection Protection = MemoryProtection::NoAccess
```

保护属性（Free 区域无意义）。

#### `MemoryRegionInfo::Type`（字段）

```cpp
MemoryRegionType Type = MemoryRegionType::Unknown
```

底层存储类型。

#### `ToNativeProtection`（方法）

```cpp
inline UInt32 ToNativeProtection(MemoryProtection protection) noexcept
```

MemoryProtection → PAGE_*。

- 参数 `protection`：枚举。
- 返回：Win32 保护常量。
#### `FromNativeProtection`（方法）

```cpp
inline MemoryProtection FromNativeProtection(UInt32 native) noexcept
```

PAGE_* → MemoryProtection（忽略修饰位）。

- 参数 `native`：Win32 保护常量。
- 返回：枚举。
#### `ProtectionName`（方法）

```cpp
inline String ProtectionName(MemoryProtection protection)
```

MemoryProtection → 可读性描述（调试用）。

- 参数 `protection`：枚举。
- 返回：如 "RW"、"RX"。
#### `ProcessMemory`（类型）

```cpp
class ProcessMemory final {
```

进程内存操作门面。

#### `ProcessMemory::ProcessMemory`（方法）

```cpp
ProcessMemory()
```

构造 `ProcessMemory`：按参数初始化实例。

#### `ProcessMemory::TryRead`（方法）

```cpp
static bool TryRead(UInt32 processId, UInt64 address, SizeType size, Collections::List<Byte>& buffer)
```

读取目标进程的一段内存（ReadProcessMemory）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `size`：读取字节数。
- 参数 `buffer`：输出缓冲（成功时长度 = size）。
- 返回：是否完全读取成功。
#### `ProcessMemory::TryRead`（方法）

```cpp
static bool TryRead(const UniqueHandle& process, UInt64 address, SizeType size, Collections::List<Byte>& buffer)
```

用已有进程句柄读取一段内存（避免反复 OpenProcess）。

- 参数 `process`：进程句柄（需具备 PROCESS_VM_READ 权限）。
- 参数 `address`：目标地址。
- 参数 `size`：读取字节数。
- 参数 `buffer`：输出缓冲（成功时长度 = size）。
- 返回：是否完全读取成功。
#### `ProcessMemory::Read`（方法）

```cpp
static Collections::List<Byte> Read(UInt32 processId, UInt64 address, SizeType size)
```

读取目标进程内存；失败抛异常（需要"必须成功"的场景）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `size`：字节数。
- 返回：读到的字节。
#### `ProcessMemory::TryWrite`（方法）

```cpp
static bool TryWrite(UInt32 processId, UInt64 address, const void* data, SizeType size)
```

写入目标进程的一段内存（WriteProcessMemory）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `data`：源数据。
- 参数 `size`：写入字节数。
- 返回：是否完全写入成功。
#### `ProcessMemory::TryWrite`（方法）

```cpp
static bool TryWrite(const UniqueHandle& process, UInt64 address, const void* data, SizeType size)
```

用已有进程句柄写入一段内存（避免反复 OpenProcess）。

- 参数 `process`：进程句柄（需具备 PROCESS_VM_WRITE 权限）。
- 参数 `address`：目标地址。
- 参数 `data`：源数据。
- 参数 `size`：写入字节数。
- 返回：是否完全写入成功。
#### `ProcessMemory::QueryRegions`（方法）

```cpp
static Collections::List<MemoryRegionInfo> QueryRegions( UInt32 processId, bool committedOnly = true, SizeType maxRegions = 65536)
```

枚举目标进程的已提交区域（VirtualQueryEx 自低地址向上扫描）。

- 参数 `processId`：目标进程 ID。
- 参数 `committedOnly`：true = 只返回 MEM_COMMIT 区域。
- 参数 `maxRegions`：区域数量上限（防异常进程）。
- 返回：区域列表；打开失败返回空列表。
#### `ProcessMemory::QueryRegions`（方法）

```cpp
static Collections::List<MemoryRegionInfo> QueryRegions( const UniqueHandle& process, bool committedOnly = true, SizeType maxRegions = 65536)
```

用已有进程句柄枚举已提交区域（避免反复 OpenProcess）。

- 参数 `process`：进程句柄（需具备 PROCESS_VM_READ 权限）。
- 参数 `committedOnly`：true = 只返回 MEM_COMMIT 区域。
- 参数 `maxRegions`：区域数量上限（防异常进程）。
- 返回：区域列表；句柄无效返回空列表。
#### `ProcessMemory::TryChangeProtect`（方法）

```cpp
static bool TryChangeProtect(UInt32 processId, UInt64 address, SizeType size, MemoryProtection newProtection, MemoryProtection& oldProtection)
```

修改一段内存的保护属性（VirtualProtectEx）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：页对齐的地址。
- 参数 `size`：字节数（按页取整）。
- 参数 `newProtection`：新保护属性。
- 参数 `oldProtection`：输出：原保护属性。
- 返回：是否成功。
#### `ProcessMemory::TryChangeProtect`（方法）

```cpp
static bool TryChangeProtect(const UniqueHandle& process, UInt64 address, SizeType size, MemoryProtection protection, MemoryProtection* oldProtection = nullptr)
```

用已有进程句柄修改一段内存的保护属性。

- 参数 `process`：进程句柄（需具备 PROCESS_VM_OPERATION 权限）。
- 参数 `address`：页对齐的地址。
- 参数 `size`：字节数（按页取整）。
- 参数 `protection`：新保护属性。
- 参数 `oldProtection`：可选输出：原保护属性（可为 nullptr）。
- 返回：是否成功。
#### `ProcessMemory::TryAllocate`（方法）

```cpp
static bool TryAllocate(UInt32 processId, SizeType size, MemoryProtection protection, UInt64& address)
```

在目标进程里分配一块内存（VirtualAllocEx，MEM_RESERVE|COMMIT）。

- 参数 `processId`：目标进程 ID。
- 参数 `size`：字节数（系统按页取整）。
- 参数 `protection`：保护属性。
- 参数 `address`：输出：分配基址。
- 返回：是否成功。
#### `ProcessMemory::TryAllocate`（方法）

```cpp
static bool TryAllocate(const UniqueHandle& process, SizeType size, MemoryProtection protection, UInt64& address)
```

用已有进程句柄分配一块内存（避免反复 OpenProcess）。

- 参数 `process`：进程句柄（需具备 PROCESS_VM_OPERATION 权限）。
- 参数 `size`：字节数（系统按页取整）。
- 参数 `protection`：保护属性。
- 参数 `address`：输出：分配基址。
- 返回：是否成功。
#### `ProcessMemory::TryFree`（方法）

```cpp
static bool TryFree(UInt32 processId, UInt64 address)
```

释放目标进程里由 TryAllocate 分配的内存（VirtualFreeEx）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：分配基址。
- 返回：是否成功。
#### `ProcessMemory::TryFree`（方法）

```cpp
static bool TryFree(const UniqueHandle& process, UInt64 address)
```

用已有进程句柄释放由 TryAllocate 分配的内存。

- 参数 `process`：进程句柄（需具备 PROCESS_VM_OPERATION 权限）。
- 参数 `address`：分配基址。
- 返回：是否成功。
#### `ProcessMemory::TryReadCurrent`（方法）

```cpp
static bool TryReadCurrent(UInt64 address, SizeType size, Collections::List<Byte>& buffer)
```

读取当前进程的一段内存（等价 ReadProcessMemory(GetCurrentProcess)）。

- 参数 `address`：本进程内的地址。
- 参数 `size`：字节数。
- 参数 `buffer`：输出缓冲。
- 返回：是否成功。
#### `ProcessMemory::TryWriteCurrent`（方法）

```cpp
static bool TryWriteCurrent(UInt64 address, const void* data, SizeType size)
```

写入当前进程的一段内存。

- 参数 `address`：本进程内的地址。
- 参数 `data`：源数据。
- 参数 `size`：字节数。
- 返回：是否成功。
#### `ProcessMemory::QueryCurrentRegions`（方法）

```cpp
static Collections::List<MemoryRegionInfo> QueryCurrentRegions( bool committedOnly = true)
```

枚举当前进程的已提交区域。

- 参数 `committedOnly`：只返回已提交区域。
- 返回：区域列表。
#### `ProcessMemory::TryRead`（方法）

```cpp
static bool TryRead(UInt32 processId, IntPtr address, SizeType size, Collections::List<Byte>& buffer)
```

读取内存；地址用有符号指针宽度整数表示。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `size`：读取字节数。
- 参数 `buffer`：输出缓冲。
- 返回：是否完全读取成功。
#### `ProcessMemory::TryWrite`（方法）

```cpp
static bool TryWrite(UInt32 processId, IntPtr address, const void* data, SizeType size)
```

写入内存；地址用有符号指针宽度整数表示。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `data`：源数据。
- 参数 `size`：写入字节数。
- 返回：是否完全写入成功。
#### `ProcessMemory::TryRead`（方法）

```cpp
static bool TryRead(UInt32 processId, UInt64 address, Collections::Span<Byte> destination)
```

读取内存到 Span 视图（先读入临时缓冲再按字节拷贝）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `destination`：目标字节视图。
- 返回：是否成功填满 destination。
#### `ProcessMemory::TryWrite`（方法）

```cpp
static bool TryWrite(UInt32 processId, UInt64 address, Collections::Span<const Byte> source)
```

把 Span 视图写入内存。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `source`：源字节视图。
- 返回：是否完全写入成功。
#### `ProcessMemory::TryRead`（方法）

```cpp
static bool TryRead(UInt32 processId, UInt64 address, T& value)
```

读取一个平凡可复制类型的值。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `value`：输出值。
- 类型参数 `T`：平凡可复制类型。
- 返回：是否成功。
#### `ProcessMemory::Read`（方法）

```cpp
static T Read(UInt32 processId, UInt64 address)
```

读取一个平凡可复制类型的值；失败抛异常。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 类型参数 `T`：平凡可复制类型。
- 返回：读到的值。
#### `ProcessMemory::TryWrite`（方法）

```cpp
static bool TryWrite(UInt32 processId, UInt64 address, const T& value)
```

写入一个平凡可复制类型的值。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `value`：源值。
- 类型参数 `T`：平凡可复制类型。
- 返回：是否成功。
#### `ProcessMemory::TryReadCurrent`（方法）

```cpp
static bool TryReadCurrent(UInt64 address, T& value)
```

读取当前进程里一个平凡可复制类型的值。

- 参数 `address`：本进程内的地址。
- 参数 `value`：输出值。
- 类型参数 `T`：平凡可复制类型。
- 返回：是否成功。
#### `ProcessMemory::TryWriteCurrent`（方法）

```cpp
static bool TryWriteCurrent(UInt64 address, const T& value)
```

写入当前进程里一个平凡可复制类型的值。

- 参数 `address`：本进程内的地址。
- 参数 `value`：源值。
- 类型参数 `T`：平凡可复制类型。
- 返回：是否成功。
#### `ProcessMemory::TryReadUtf8`（方法）

```cpp
static bool TryReadUtf8(UInt32 processId, UInt64 address, SizeType byteLength, String& text)
```

按字节长度读取 UTF-8 文本（不要求远端以 NUL 结尾）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `byteLength`：读取字节数。
- 参数 `text`：输出文本；失败时置空。
- 返回：是否成功。
#### `ProcessMemory::TryReadUtf16`（方法）

```cpp
static bool TryReadUtf16(UInt32 processId, UInt64 address, SizeType charCount, String& text)
```

按码元数读取 UTF-16 文本并转成 UTF-8 String。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `charCount`：UTF-16 码元数。
- 参数 `text`：输出文本；失败时置空。
- 返回：是否成功。
#### `ProcessMemory::TryReadCString`（方法）

```cpp
static bool TryReadCString(UInt32 processId, UInt64 address, SizeType maxBytes, String& text)
```

扫描远端以 NUL 结尾的 UTF-8 字符串（最多扫描 maxBytes 字节）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `maxBytes`：扫描上限（含 NUL）。
- 参数 `text`：输出文本；失败时置空。
- 返回：是否成功；若上限内未遇到 NUL，约定返回全部已读字节。
#### `ProcessMemory::TryWriteUtf8`（方法）

```cpp
static bool TryWriteUtf8(UInt32 processId, UInt64 address, StringView text)
```

写入 UTF-8 文本（含结尾 NUL）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `text`：源文本。
- 返回：是否成功。
#### `ProcessMemory::TryWriteUtf16`（方法）

```cpp
static bool TryWriteUtf16(UInt32 processId, UInt64 address, StringView text)
```

写入 UTF-16 文本（含结尾 NUL）。

- 参数 `processId`：目标进程 ID。
- 参数 `address`：目标地址。
- 参数 `text`：源文本（UTF-8）。
- 返回：是否成功；UTF-8 转 UTF-16 失败时返回 false。
## ASL/OSLibrary/Windows/Processes.h

#### `ProcessInfo`（类型）

```cpp
struct ProcessInfo {
```

进程信息。

- 说明：`GetProcesses` 只填快照能直接给出的字段（PID 组、线程数、优先级、映像名）； 其余字段由 `GetProcess` / `TryGetProcess` 通过打开进程补全， 打开失败时保持为 0。
#### `ProcessInfo::ProcessId`（字段）

```cpp
UInt32 ProcessId
```

进程 ID。

#### `ProcessInfo::ParentProcessId`（字段）

```cpp
UInt32 ParentProcessId
```

父进程 ID。

#### `ProcessInfo::ThreadCount`（字段）

```cpp
UInt32 ThreadCount
```

线程数。

#### `ProcessInfo::BasePriority`（字段）

```cpp
Int32 BasePriority
```

基础优先级（`PROCESSENTRY32W::pcPriClassBase`）。

#### `ProcessInfo::SessionId`（字段）

```cpp
UInt32 SessionId = 0xFFFFFFFFu
```

会话 ID；取不到时为 `0xFFFFFFFF`。

#### `ProcessInfo::ExecutableName`（字段）

```cpp
String ExecutableName
```

可执行文件名（不含路径）。

#### `ProcessInfo::ExecutablePath`（字段）

```cpp
String ExecutablePath
```

完整映像路径（需要打开进程，可能为空）。

#### `ProcessInfo::WorkingSetBytes`（字段）

```cpp
UInt64 WorkingSetBytes
```

工作集大小（字节）。

#### `ProcessInfo::PrivateBytes`（字段）

```cpp
UInt64 PrivateBytes
```

私有提交字节数。

#### `ProcessInfo::HandleCount`（字段）

```cpp
UInt32 HandleCount
```

句柄数。

#### `ProcessInfo::HasDetails`（字段）

```cpp
bool HasDetails = false
```

是否成功打开并读到详细信息。

#### `TokenInfo`（类型）

```cpp
struct TokenInfo {
```

进程令牌信息（身份、完整性级别、提权状态）。

#### `TokenInfo::UserName`（字段）

```cpp
String UserName
```

账户名，形如 `DOMAIN\user`；解析失败时为空串。

#### `TokenInfo::UserSid`（字段）

```cpp
String UserSid
```

用户 SID 的字符串形式，例如 `S-1-5-21-...`。

#### `TokenInfo::IntegrityLevel`（字段）

```cpp
String IntegrityLevel
```

完整性级别：`Untrusted` / `Low` / `Medium` / `High` / `System` / `Protected`。

#### `TokenInfo::IntegrityRid`（字段）

```cpp
UInt32 IntegrityRid
```

令牌完整性级别 RID（0x0000 / 0x1000 / 0x2000 / 0x3000 / 0x4000 / 0x5000）。

#### `TokenInfo::IsElevated`（字段）

```cpp
bool IsElevated = false
```

是否已提权（UAC 提升后的管理员令牌）。

#### `TokenInfo::IsAppContainer`（字段）

```cpp
bool IsAppContainer = false
```

是否处于 AppContainer 沙箱（UWP / 受保护进程）。

#### `TokenInfo::SessionId`（字段）

```cpp
UInt32 SessionId = 0xFFFFFFFFu
```

令牌所属会话 ID。

#### `TokenInfo::PrivilegeCount`（字段）

```cpp
UInt32 PrivilegeCount
```

启用的特权数量。

#### `TokenInfo::IsValid`（字段）

```cpp
bool IsValid = false
```

是否成功读到任何字段。

#### `ThreadInfo`（类型）

```cpp
struct ThreadInfo {
```

进程内的线程信息（Toolhelp 快照）。

#### `ThreadInfo::ThreadId`（字段）

```cpp
UInt32 ThreadId
```

线程 ID。

#### `ThreadInfo::OwnerProcessId`（字段）

```cpp
UInt32 OwnerProcessId
```

所属进程 ID。

#### `ThreadInfo::BasePriority`（字段）

```cpp
Int32 BasePriority
```

基础优先级。

#### `ThreadInfo::DeltaPriority`（字段）

```cpp
Int32 DeltaPriority
```

相对优先级增量。

#### `ThreadInfo::Flags`（字段）

```cpp
UInt32 Flags
```

线程标志（`THREAD_*`）。

#### `ModuleInfo`（类型）

```cpp
struct ModuleInfo {
```

进程加载的模块（DLL / EXE）信息。

#### `ModuleInfo::ModuleName`（字段）

```cpp
String ModuleName
```

模块短名，例如 `kernel32.dll`。

#### `ModuleInfo::FilePath`（字段）

```cpp
String FilePath
```

模块完整路径。

#### `ModuleInfo::BaseAddress`（字段）

```cpp
UInt64 BaseAddress
```

加载基址。

#### `ModuleInfo::Size`（字段）

```cpp
UInt64 Size
```

映像大小（字节）。

#### `ModuleInfo::GlobalUsageCount`（字段）

```cpp
UInt32 GlobalUsageCount
```

全局引用计数。

#### `ModuleInfo::ProcessUsageCount`（字段）

```cpp
UInt32 ProcessUsageCount
```

进程引用计数。

#### `ProcessStatistics`（类型）

```cpp
struct ProcessStatistics {
```

进程列表的汇总统计（按已填字段累加，不额外打开进程）。

#### `ProcessStatistics::ProcessCount`（字段）

```cpp
SizeType ProcessCount
```

进程数。

#### `ProcessStatistics::ThreadCount`（字段）

```cpp
SizeType ThreadCount
```

线程总数。

#### `ProcessStatistics::WorkingSetBytes`（字段）

```cpp
UInt64 WorkingSetBytes
```

工作集总计（字节；只累加已读到详情的进程）。

#### `ProcessStatistics::PrivateBytes`（字段）

```cpp
UInt64 PrivateBytes
```

私有提交总计（字节；只累加已读到详情的进程）。

#### `ProcessStatistics::DetailedProcessCount`（字段）

```cpp
SizeType DetailedProcessCount
```

成功读到详情的进程数。

#### `Processes`（类型）

```cpp
class Processes final {
```

进程查询与控制门面。

#### `Processes::CurrentProcessId`（方法）

```cpp
static UInt32 CurrentProcessId() noexcept
```

当前进程 ID。

- 返回：PID。
#### `Processes::GetProcesses`（方法）

```cpp
static Collections::List<ProcessInfo> GetProcesses()
```

枚举本机所有进程（Toolhelp 快照）。

- 返回：进程列表；快照失败时返回空列表。
#### `Processes::FindByName`（方法）

```cpp
static Collections::List<ProcessInfo> FindByName(StringView imageName)
```

按映像名筛选进程（不含路径，大小写不敏感）。

- 参数 `imageName`：映像名，例如 `explorer.exe`。
- 返回：匹配的进程列表。
#### `Processes::GetChildren`（方法）

```cpp
static Collections::List<ProcessInfo> GetChildren( UInt32 parentProcessId)
```

按父进程 ID 筛选直接子进程。

- 参数 `parentProcessId`：父进程 ID。
- 返回：子进程列表。
#### `Processes::Summarize`（方法）

```cpp
static ProcessStatistics Summarize( const Collections::List<ProcessInfo>& processes)
```

汇总一批进程信息（内存字段只累加已读到详情的进程）。

- 参数 `processes`：进程列表。
- 返回：汇总结果。
#### `Processes::GetStatistics`（方法）

```cpp
static ProcessStatistics GetStatistics()
```

对当前快照做汇总（不打开进程，内存字段为 0）。

- 返回：汇总结果。
#### `Processes::GetThreads`（方法）

```cpp
static Collections::List<ThreadInfo> GetThreads(UInt32 processId)
```

枚举指定进程的所有线程。

- 参数 `processId`：进程 ID。
- 返回：线程列表；快照失败时为空。
#### `Processes::GetModules`（方法）

```cpp
static Collections::List<ModuleInfo> GetModules(UInt32 processId)
```

枚举指定进程加载的模块（EXE 与所有 DLL）。

- 参数 `processId`：进程 ID。
- 返回：模块列表（第一项通常是主可执行文件）；快照失败时为空。
- 说明：需要 `PROCESS_QUERY_INFORMATION` 权限，服务进程 / 受保护进程可能失败。
#### `Processes::TryGetProcess`（方法）

```cpp
static bool TryGetProcess(UInt32 processId, ProcessInfo& result)
```

查询单个进程的完整信息。

- 参数 `processId`：进程 ID。
- 参数 `result`：输出参数。
- 返回：进程存在且至少读到基本信息时为 true。
#### `Processes::GetProcess`（方法）

```cpp
static ProcessInfo GetProcess(UInt32 processId)
```

查询单个进程的完整信息，进程不存在时抛异常。

- 参数 `processId`：进程 ID。
- 返回：进程信息。
#### `Processes::Exists`（方法）

```cpp
static bool Exists(UInt32 processId) noexcept
```

进程是否存在（以能否打开查询句柄为准）。

- 参数 `processId`：进程 ID。
- 返回：存在时为 true。
#### `Processes::GetExecutablePath`（方法）

```cpp
static String GetExecutablePath(UInt32 processId)
```

查询进程的完整映像路径。

- 参数 `processId`：进程 ID。
- 返回：路径；打不开或没有权限时返回空串。
#### `Processes::GetOwner`（方法）

```cpp
static String GetOwner(UInt32 processId)
```

查询进程所属账户，形如 `DOMAIN\user`。

- 参数 `processId`：进程 ID。
- 返回：账户名；查询失败时返回空串。
#### `Processes::GetToken`（方法）

```cpp
static TokenInfo GetToken(UInt32 processId)
```

读取进程令牌信息（身份 / 完整性级别 / 提权状态）。

- 参数 `processId`：进程 ID；传 0 表示当前进程。
- 返回：令牌信息；查询失败时 `IsValid` 为 false。
#### `Processes::IsCurrentProcessElevated`（方法）

```cpp
static bool IsCurrentProcessElevated()
```

当前进程是否已提权。

- 返回：已提权为 true。
#### `Processes::Terminate`（方法）

```cpp
static bool Terminate(UInt32 processId, UInt32 exitCode = 0) noexcept
```

终止进程。

- 参数 `processId`：进程 ID。
- 参数 `exitCode`：退出码。
- 返回：成功时为 true。
#### `Processes::WaitForExit`（方法）

```cpp
static bool WaitForExit(UInt32 processId, UInt32 timeoutMilliseconds = Internal::InfiniteTimeout, UInt32* exitCode = nullptr) noexcept
```

等待进程退出。

- 参数 `processId`：进程 ID。
- 参数 `timeoutMilliseconds`：超时毫秒数；默认无限等待。
- 参数 `exitCode`：可选的退出码输出。
- 返回：进程已退出时为 true；超时或无法打开时为 false。
#### `Processes::TryGetExitCode`（方法）

```cpp
static bool TryGetExitCode(UInt32 processId, UInt32& exitCode) noexcept
```

读取退出码。

- 参数 `processId`：进程 ID。
- 参数 `exitCode`：输出参数。
- 返回：成功时为 true；进程仍在运行时 为 `STILL_ACTIVE`。
## ASL/OSLibrary/Windows/Registry.h

#### `RegistryHive`（类型）

```cpp
enum class RegistryHive : UInt32 {
```

注册表根键。

#### `ClassesRoot`（枚举值）

```cpp
ClassesRoot = 0
```

枚举值 `ClassesRoot`。

#### `CurrentUser`（枚举值）

```cpp
CurrentUser = 1
```

枚举值 `CurrentUser`。

#### `LocalMachine`（枚举值）

```cpp
LocalMachine = 2
```

枚举值 `LocalMachine`。

#### `Users`（枚举值）

```cpp
Users = 3
```

枚举值 `Users`。

#### `CurrentConfig`（枚举值）

```cpp
CurrentConfig = 4
```

枚举值 `CurrentConfig`。

#### `RegistryAccess`（类型）

```cpp
enum class RegistryAccess : UInt32 {
```

注册表键访问权限。

#### `Read`（枚举值）

```cpp
Read = 0x20019u
```

枚举值 `Read`。

#### `ReadWrite`（枚举值）

```cpp
ReadWrite = 0x2001Fu
```

枚举值 `ReadWrite`。

#### `RegistryValueType`（类型）

```cpp
enum class RegistryValueType : UInt32 {
```

注册表值类型（与 Win32 REG_* 对齐）。

#### `None`（枚举值）

```cpp
None = REG_NONE
```

枚举值 `None`。

#### `String`（枚举值）

```cpp
String = REG_SZ
```

枚举值 `String`。

#### `ExpandString`（枚举值）

```cpp
ExpandString = REG_EXPAND_SZ
```

枚举值 `ExpandString`。

#### `Binary`（枚举值）

```cpp
Binary = REG_BINARY
```

枚举值 `Binary`。

#### `DWord`（枚举值）

```cpp
DWord = REG_DWORD
```

枚举值 `DWord`。

#### `QWord`（枚举值）

```cpp
QWord = REG_QWORD
```

枚举值 `QWord`。

#### `MultiString`（枚举值）

```cpp
MultiString = REG_MULTI_SZ
```

枚举值 `MultiString`。

#### `Unknown`（枚举值）

```cpp
Unknown = 0xFFFFFFFFu
```

枚举值 `Unknown`。

#### `RegistryKey`（类型）

```cpp
class RegistryKey final {
```

只读或可写的注册表键。

#### `RegistryKey::RegistryKey`（方法）

```cpp
RegistryKey() noexcept
```

构造空键。

#### `RegistryKey::RegistryKey`（方法）

```cpp
RegistryKey(const RegistryKey&)
```

构造 `RegistryKey`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const RegistryKey&`。
#### `RegistryKey::operator`（方法）

```cpp
RegistryKey& operator=(const RegistryKey&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const RegistryKey&`。
- 返回：操作结果。
#### `RegistryKey::RegistryKey`（方法）

```cpp
RegistryKey(RegistryKey&&) noexcept
```

构造 `RegistryKey`：按参数初始化实例。

- 参数 `arg1`：输入参数 `RegistryKey&&`。
#### `RegistryKey::operator`（方法）

```cpp
RegistryKey& operator=(RegistryKey&&) noexcept
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `RegistryKey&&`。
- 返回：操作结果。
#### `RegistryKey::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效键。

#### `RegistryKey::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否持有有效键。

#### `RegistryKey::TryOpen`（方法）

```cpp
static RegistryKey TryOpen(RegistryHive hive, const String& subKey, RegistryAccess access = RegistryAccess::Read) noexcept
```

打开根键下的子键；失败返回空对象。

#### `RegistryKey::Open`（方法）

```cpp
static RegistryKey Open(RegistryHive hive, const String& subKey, RegistryAccess access = RegistryAccess::Read)
```

打开根键下的子键；失败抛 Win32Exception。

#### `RegistryKey::TryCreate`（方法）

```cpp
static RegistryKey TryCreate(RegistryHive hive, const String& subKey, RegistryAccess access = RegistryAccess::ReadWrite) noexcept
```

尝试创建或打开根键下的子键；权限不足时返回空对象。

#### `RegistryKey::Create`（方法）

```cpp
static RegistryKey Create(RegistryHive hive, const String& subKey, RegistryAccess access = RegistryAccess::ReadWrite)
```

创建或打开根键下的子键。

#### `RegistryKey::Delete`（方法）

```cpp
static bool Delete(RegistryHive hive, const String& subKey) noexcept
```

删除根键下的空子键。

#### `RegistryKey::TryGetString`（方法）

```cpp
bool TryGetString(const String& valueName, String& result) const
```

读取字符串值。

#### `RegistryKey::SetString`（方法）

```cpp
void SetString(const String& valueName, const String& value)
```

写入字符串值；valueName 为空表示默认值。

#### `RegistryKey::TryGetUInt32`（方法）

```cpp
bool TryGetUInt32(const String& valueName, UInt32& result) const noexcept
```

读取 32 位整数值。

#### `RegistryKey::SetUInt32`（方法）

```cpp
void SetUInt32(const String& valueName, UInt32 value)
```

写入 32 位整数值。

#### `RegistryKey::DeleteValue`（方法）

```cpp
bool DeleteValue(const String& valueName) noexcept
```

删除值；不存在时返回 false。

#### `RegistryKey::DeleteSubKey`（方法）

```cpp
bool DeleteSubKey(const String& subKey) noexcept
```

删除子键；只适用于空子键。

#### `RegistryKey::ValueCount`（方法）

```cpp
UInt32 ValueCount() const noexcept
```

本键直接包含的值个数。

- 返回：值个数；键无效时为 0。
#### `RegistryKey::ValueNameAt`（方法）

```cpp
bool ValueNameAt(UInt32 index, String& name) const
```

按索引取值名（RegEnumValue 顺序）。

- 参数 `index`：值下标。
- 参数 `name`：输出值名；默认值输出空串。
- 返回：下标有效时 true。
#### `RegistryKey::SubKeyCount`（方法）

```cpp
UInt32 SubKeyCount() const noexcept
```

本键直接包含的子键个数。

- 返回：子键个数；键无效时为 0。
#### `RegistryKey::SubKeyNameAt`（方法）

```cpp
bool SubKeyNameAt(UInt32 index, String& name) const
```

按索引取子键名（RegEnumKeyEx 顺序）。

- 参数 `index`：子键下标。
- 参数 `name`：输出子键名。
- 返回：下标有效时 true。
#### `RegistryKey::TryGetType`（方法）

```cpp
bool TryGetType(const String& valueName, RegistryValueType& type) const noexcept
```

查询值类型（不读取数据）。

- 参数 `valueName`：值名。
- 参数 `type`：输出类型；未识别类型为 Unknown。
- 返回：值存在时 true。
#### `RegistryKey::TryGetQWord`（方法）

```cpp
bool TryGetQWord(const String& valueName, UInt64& result) const noexcept
```

读取 64 位整数值。

- 参数 `valueName`：值名。
- 参数 `result`：输出数值。
- 返回：类型与长度匹配时 true。
#### `RegistryKey::SetQWord`（方法）

```cpp
void SetQWord(const String& valueName, UInt64 value)
```

写入 64 位整数值。

- 参数 `valueName`：值名。
- 参数 `value`：数值。
#### `RegistryKey::TryGetBinary`（方法）

```cpp
bool TryGetBinary(const String& valueName, std::vector<UInt8>& result) const
```

读取二进制值。

- 参数 `valueName`：值名。
- 参数 `result`：输出字节序列。
- 返回：值为 REG_BINARY 时 true。
#### `RegistryKey::SetBinary`（方法）

```cpp
void SetBinary(const String& valueName, const UInt8* data, SizeType size)
```

写入二进制值。

- 参数 `valueName`：值名。
- 参数 `data`：字节指针；空序列可传 nullptr。
- 参数 `size`：字节数。
#### `RegistryKey::TryGetMultiString`（方法）

```cpp
bool TryGetMultiString(const String& valueName, std::vector<String>& result) const
```

读取多字符串值（REG_MULTI_SZ）。

- 参数 `valueName`：值名。
- 参数 `result`：输出字符串列表。
- 返回：类型匹配时 true。
#### `RegistryKey::SetMultiString`（方法）

```cpp
void SetMultiString(const String& valueName, const std::vector<String>& values)
```

写入多字符串值（REG_MULTI_SZ）。

- 参数 `valueName`：值名。
- 参数 `values`：字符串列表。
#### `Registry`（类型）

```cpp
class Registry final {
```

注册表静态门面。

#### `Registry::Registry`（方法）

```cpp
Registry()
```

构造 `Registry`：按参数初始化实例。

#### `Registry::CurrentUser`（方法）

```cpp
static RegistryKey CurrentUser() noexcept
```

函数 `CurrentUser`：按参数完成对应操作。

- 返回：操作结果。
#### `Registry::LocalMachine`（方法）

```cpp
static RegistryKey LocalMachine() noexcept
```

函数 `LocalMachine`：按参数完成对应操作。

- 返回：操作结果。
#### `Registry::Delete`（方法）

```cpp
static bool Delete(RegistryHive hive, const String& subKey) noexcept
```

函数 `Delete`：按参数完成对应操作。

- 参数 `hive`：输入参数 `hive`。
- 参数 `subKey`：输入参数 `subKey`。
- 返回：操作结果。
#### `Registry::Open`（方法）

```cpp
static RegistryKey Open(RegistryHive hive, const String& subKey, RegistryAccess access = RegistryAccess::Read) noexcept
```

函数 `Open`：按参数完成对应操作。

- 参数 `hive`：输入参数 `hive`。
- 参数 `subKey`：输入参数 `subKey`。
- 参数 `access`：输入参数 `access`。
- 返回：操作结果。
## ASL/OSLibrary/Windows/Services.h

#### `ServiceState`（类型）

```cpp
enum class ServiceState : UInt32 {
```

服务运行状态（与 SERVICE_* 对齐）。

#### `Stopped`（枚举值）

```cpp
Stopped = SERVICE_STOPPED
```

枚举值 `Stopped`。

#### `StartPending`（枚举值）

```cpp
StartPending = SERVICE_START_PENDING
```

枚举值 `StartPending`。

#### `StopPending`（枚举值）

```cpp
StopPending = SERVICE_STOP_PENDING
```

枚举值 `StopPending`。

#### `Running`（枚举值）

```cpp
Running = SERVICE_RUNNING
```

枚举值 `Running`。

#### `ContinuePending`（枚举值）

```cpp
ContinuePending = SERVICE_CONTINUE_PENDING
```

枚举值 `ContinuePending`。

#### `PausePending`（枚举值）

```cpp
PausePending = SERVICE_PAUSE_PENDING
```

枚举值 `PausePending`。

#### `Paused`（枚举值）

```cpp
Paused = SERVICE_PAUSED
```

枚举值 `Paused`。

#### `Unknown`（枚举值）

```cpp
Unknown = 0xFFFFFFFFu
```

枚举值 `Unknown`。

#### `ServiceStartType`（类型）

```cpp
enum class ServiceStartType : UInt32 {
```

服务启动类型（与 SERVICE_*_START 对齐）。

#### `Boot`（枚举值）

```cpp
Boot = SERVICE_BOOT_START
```

枚举值 `Boot`。

#### `System`（枚举值）

```cpp
System = SERVICE_SYSTEM_START
```

枚举值 `System`。

#### `Automatic`（枚举值）

```cpp
Automatic = SERVICE_AUTO_START
```

枚举值 `Automatic`。

#### `Manual`（枚举值）

```cpp
Manual = SERVICE_DEMAND_START
```

枚举值 `Manual`。

#### `Disabled`（枚举值）

```cpp
Disabled = SERVICE_DISABLED
```

枚举值 `Disabled`。

#### `Unknown`（枚举值）

```cpp
Unknown = 0xFFFFFFFFu
```

枚举值 `Unknown`。

#### `ServiceInfo`（类型）

```cpp
struct ServiceInfo final {
```

一个服务的快照信息。

#### `ServiceInfo::Name`（字段）

```cpp
String Name
```

服务名（注册表键名 / API 使用的名字）。

#### `ServiceInfo::DisplayName`（字段）

```cpp
String DisplayName
```

显示名。

#### `ServiceInfo::BinaryPath`（字段）

```cpp
String BinaryPath
```

二进制路径（含命令行参数）。

#### `ServiceInfo::ProcessId`（字段）

```cpp
UInt32 ProcessId
```

进程 ID；内核驱动或未运行时为 0。

#### `ServiceInfo::State`（字段）

```cpp
ServiceState State = ServiceState::Unknown
```

运行状态。

#### `ServiceInfo::StartType`（字段）

```cpp
ServiceStartType StartType = ServiceStartType::Unknown
```

启动类型。

#### `ServiceInfo::ControlsAccepted`（字段）

```cpp
UInt32 ControlsAccepted
```

服务可接受的控制位掩码（SERVICE_ACCEPT_*）。

#### `ServiceInfo::Win32ExitCode`（字段）

```cpp
UInt32 Win32ExitCode
```

Win32 退出码。

#### `ServiceInfo::Type`（字段）

```cpp
UInt32 Type
```

服务类型位掩码（SERVICE_WIN32_OWN_PROCESS 等）。

#### `ServiceInfo::IsRunning`（方法）

```cpp
bool IsRunning() const noexcept
```

是否正在运行。

#### `Services`（类型）

```cpp
class Services final {
```

Windows 服务静态门面。

#### `Services::Services`（方法）

```cpp
Services()
```

构造 `Services`：按参数初始化实例。

#### `Services::Enumerate`（方法）

```cpp
static Collections::List<ServiceInfo> Enumerate()
```

枚举本机全部 Win32 服务与驱动。

- 返回：服务快照列表；SCM 打不开时为空。
#### `Services::TryQuery`（方法）

```cpp
static bool TryQuery(const String& name, ServiceInfo& info)
```

查询单个服务的状态与配置。

- 参数 `name`：服务名（不是显示名）。
- 参数 `info`：输出快照。
- 返回：服务存在且可查询时 true。
#### `Services::Exists`（方法）

```cpp
static bool Exists(const String& name)
```

服务是否存在。

- 参数 `name`：服务名。
- 返回：存在时 true。
#### `Services::IsRunning`（方法）

```cpp
static bool IsRunning(const String& name)
```

服务是否正在运行。

- 参数 `name`：服务名。
- 返回：查询成功且状态为 Running 时 true。
#### `Services::Start`（方法）

```cpp
static bool Start(const String& name) noexcept
```

请求启动服务（不等待进入 Running）。

- 参数 `name`：服务名。
- 返回：请求被接受时 true；权限不足或不存在返回 false。
#### `Services::Stop`（方法）

```cpp
static bool Stop(const String& name) noexcept
```

请求停止服务（不等待进入 Stopped）。

- 参数 `name`：服务名。
- 返回：请求被接受时 true；权限不足或不存在返回 false。
#### `Services::MapState`（方法）

```cpp
static ServiceState MapState(DWORD state) noexcept
```

把 Win32 状态码映射为枚举。

- 参数 `state`：dwCurrentState。
- 返回：对应枚举；未知值返回 Unknown。
#### `Services::MapStartType`（方法）

```cpp
static ServiceStartType MapStartType(DWORD type) noexcept
```

把 Win32 启动类型映射为枚举。

- 参数 `type`：dwStartType。
- 返回：对应枚举；未知值返回 Unknown。
## ASL/OSLibrary/Windows/SharedMemory.h

#### `SharedMemory`（类型）

```cpp
class SharedMemory final {
```

命名共享内存：创建/打开 + 映射视图。

#### `SharedMemory::SharedMemory`（方法）

```cpp
SharedMemory() noexcept
```

构造空对象。

#### `SharedMemory::SharedMemory`（方法）

```cpp
SharedMemory(const SharedMemory&)
```

构造 `SharedMemory`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const SharedMemory&`。
#### `SharedMemory::operator`（方法）

```cpp
SharedMemory& operator=(const SharedMemory&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const SharedMemory&`。
- 返回：操作结果。
#### `SharedMemory::SharedMemory`（方法）

```cpp
SharedMemory(SharedMemory&& other) noexcept : mapping(std::move(other.mapping)), view(other.view), size(other.size), writable(other.writable)
```

移动构造：接管句柄与视图。

- 参数 `other`：源对象。
#### `SharedMemory::operator`（方法）

```cpp
SharedMemory& operator=(SharedMemory&& other) noexcept
```

移动赋值。

- 参数 `other`：源对象。
- 返回：自身。
#### `SharedMemory::~SharedMemory`（方法）

```cpp
~SharedMemory()
```

析构：解除映射并关闭句柄。

#### `SharedMemory::Unmap`（方法）

```cpp
void Unmap() noexcept
```

解除视图映射（句柄保留）。

#### `SharedMemory::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有有效映射。

- 返回：视图非空时 true。
#### `SharedMemory::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否持有有效映射。

#### `SharedMemory::Data`（方法）

```cpp
UInt8* Data() noexcept
```

视图起始地址。

- 返回：可写字节指针；无效时 nullptr。
#### `SharedMemory::Data`（方法）

```cpp
const UInt8* Data() const noexcept
```

视图起始地址（只读）。

- 返回：字节指针；无效时 nullptr。
#### `SharedMemory::Size`（方法）

```cpp
SizeType Size() const noexcept
```

视图字节数（创建时为请求值，打开时按页对齐）。

- 返回：字节数。
#### `SharedMemory::IsWritable`（方法）

```cpp
bool IsWritable() const noexcept
```

映射是否可写。

- 返回：可写返回 true。
#### `SharedMemory::Create`（方法）

```cpp
static SharedMemory Create(const String& name, SizeType bytes)
```

创建命名共享内存；失败抛 Win32Exception。

- 参数 `name`：名字（空串表示匿名映射）。
- 参数 `bytes`：字节数，必须大于 0。
- 返回：已映射的共享内存。
#### `SharedMemory::TryCreate`（方法）

```cpp
static SharedMemory TryCreate(const String& name, SizeType bytes) noexcept
```

尝试创建命名共享内存；失败返回空对象。

- 参数 `name`：名字（空串表示匿名映射）。
- 参数 `bytes`：字节数，必须大于 0。
- 返回：已映射的共享内存；失败为空。
#### `SharedMemory::TryOpen`（方法）

```cpp
static SharedMemory TryOpen(const String& name, SizeType bytes = 0, bool canWrite = true) noexcept
```

打开已存在的命名共享内存；失败返回空对象。

- 参数 `name`：名字。
- 参数 `bytes`：期望字节数；0 表示按实际映射大小。
- 参数 `canWrite`：是否请求写权限。
- 返回：已映射的共享内存；失败为空。
## ASL/OSLibrary/Windows/Shell.h

#### `KnownFolder`（类型）

```cpp
enum class KnownFolder : UInt32 {
```

已知文件夹（对应 `FOLDERID_*` 的常用子集）。

#### `Desktop`（枚举值）

```cpp
Desktop = 0
```

桌面。

#### `Documents`（枚举值）

```cpp
Documents
```

文档。

#### `Downloads`（枚举值）

```cpp
Downloads
```

下载。

#### `Music`（枚举值）

```cpp
Music
```

音乐。

#### `Pictures`（枚举值）

```cpp
Pictures
```

图片。

#### `Videos`（枚举值）

```cpp
Videos
```

视频。

#### `RoamingAppData`（枚举值）

```cpp
RoamingAppData
```

漫游 AppData（`%APPDATA%`）。

#### `LocalAppData`（枚举值）

```cpp
LocalAppData
```

本地 AppData（`%LOCALAPPDATA%`）。

#### `ProgramData`（枚举值）

```cpp
ProgramData
```

程序数据（`%ProgramData%`）。

#### `ProgramFiles`（枚举值）

```cpp
ProgramFiles
```

Program Files。

#### `ProgramFilesX86`（枚举值）

```cpp
ProgramFilesX86
```

Program Files (x86)。

#### `Windows`（枚举值）

```cpp
Windows
```

Windows 目录。

#### `System`（枚举值）

```cpp
System
```

System32。

#### `SystemX86`（枚举值）

```cpp
SystemX86
```

SysWOW64。

#### `UserProfile`（枚举值）

```cpp
UserProfile
```

用户配置目录。

#### `Public`（枚举值）

```cpp
Public
```

公共目录。

#### `Startup`（枚举值）

```cpp
Startup
```

启动文件夹。

#### `CommonStartup`（枚举值）

```cpp
CommonStartup
```

公共启动文件夹。

#### `Fonts`（枚举值）

```cpp
Fonts
```

字体目录。

#### `Templates`（枚举值）

```cpp
Templates
```

模板目录。

#### `CommonDesktop`（枚举值）

```cpp
CommonDesktop
```

公共桌面。

#### `CommonDocuments`（枚举值）

```cpp
CommonDocuments
```

公共文档。

#### `ShellExecuteResult`（类型）

```cpp
struct ShellExecuteResult {
```

ShellExecuteEx 的执行结果。

#### `ShellExecuteResult::Started`（字段）

```cpp
bool Started = false
```

是否成功启动。

#### `ShellExecuteResult::ProcessId`（字段）

```cpp
UInt32 ProcessId
```

子进程 ID（`SEE_MASK_NOCLOSEPROCESS` 有效时）。

#### `ShellExecuteResult::ExitCode`（字段）

```cpp
UInt32 ExitCode
```

退出码；未等待或未启动时为 0。

#### `ShellExecuteResult::HasExitCode`（字段）

```cpp
bool HasExitCode = false
```

是否拿到了退出码。

#### `ShellExecuteResult::ErrorCode`（字段）

```cpp
UInt32 ErrorCode
```

失败时的 Win32 错误码。

#### `ShellIntegration`（类型）

```cpp
class ShellIntegration final {
```

Shell 集成门面。

#### `ShellIntegration::GetFolderPath`（方法）

```cpp
static String GetFolderPath(KnownFolder folder)
```

取已知文件夹的物理路径。

- 参数 `folder`：已知文件夹。
- 返回：路径；失败时返回空串（例如该文件夹被策略重定向且不存在）。
#### `ShellIntegration::TryGetFolderPath`（方法）

```cpp
static bool TryGetFolderPath(KnownFolder folder, String& result)
```

取已知文件夹的物理路径。

- 参数 `folder`：已知文件夹。
- 参数 `result`：输出参数。
- 返回：成功时为 true。
#### `ShellIntegration::Execute`（方法）

```cpp
static ShellExecuteResult Execute(const String& target, const String& arguments = String(), const String& verb = String("open"), const String& workingDirectory = String(), bool wait = false, UInt32 timeoutMilliseconds = 60000)
```

用系统关联的方式打开文件 / 网址 / 文件夹。

- 参数 `target`：目标路径或 URL。
- 参数 `arguments`：命令行参数（已按需加引号）。
- 参数 `verb`：动作，例如 `"open"` / `"runas"` / `"print"`。
- 参数 `workingDirectory`：工作目录；空表示由系统决定。
- 参数 `wait`：是否等待进程结束并取退出码。
- 参数 `timeoutMilliseconds`：等待上限（毫秒）。
- 返回：执行结果。
#### `ShellIntegration::OpenUrl`（方法）

```cpp
static ShellExecuteResult OpenUrl(const String& url)
```

用默认浏览器打开网址。

- 参数 `url`：网址。
- 返回：执行结果。
#### `ShellIntegration::ShowInExplorer`（方法）

```cpp
static bool ShowInExplorer(const String& path)
```

在资源管理器中定位文件 / 打开文件夹。

- 参数 `path`：文件或目录路径。
- 返回：成功时为 true。
#### `ShellIntegration::SendToRecycleBin`（方法）

```cpp
static bool SendToRecycleBin(const String& path)
```

把文件或目录移入回收站（可撤销，不是永久删除）。

- 参数 `path`：文件或目录的完整路径。
- 返回：成功时为 true。
#### `ShellIntegration::EmptyRecycleBin`（方法）

```cpp
static bool EmptyRecycleBin(bool showProgress = false, bool showConfirmation = false, bool playSound = false)
```

清空回收站。

- 参数 `showProgress`：是否显示进度界面。
- 参数 `showConfirmation`：是否要求确认。
- 参数 `playSound`：是否播放提示音。
- 返回：成功时为 true。
## ASL/OSLibrary/Windows/SyncWait.h

#### `Wait`（类型）

```cpp
class Wait final {
```

等待静态门面。

#### `Wait::Wait`（方法）

```cpp
Wait()
```

构造 `Wait`：按参数初始化实例。

#### `Wait::Infinite`（字段）

```cpp
static constexpr UInt32 Infinite = 0xFFFFFFFFu
```

无限等待的毫秒数。

#### `Wait::MaximumObjects`（字段）

```cpp
static constexpr SizeType MaximumObjects = 64
```

WaitForMultipleObjects 的句柄上限。

#### `Wait::WaitAny`（方法）

```cpp
static Int32 WaitAny(const NativeHandle* handles, SizeType count, UInt32 timeoutMs = Infinite) noexcept
```

等待任意一个对象触发。

- 参数 `handles`：句柄数组。
- 参数 `count`：句柄数量（1..64）。
- 参数 `timeoutMs`：超时毫秒，`Infinite` 表示无限。
- 返回：触发对象下标；超时或失败返回 -1。
#### `Wait::WaitAll`（方法）

```cpp
static bool WaitAll(const NativeHandle* handles, SizeType count, UInt32 timeoutMs = Infinite) noexcept
```

等待全部对象触发。

- 参数 `handles`：句柄数组。
- 参数 `count`：句柄数量（1..64）。
- 参数 `timeoutMs`：超时毫秒。
- 返回：全部触发返回 true；超时或失败返回 false。
#### `Wait::WaitOne`（方法）

```cpp
static bool WaitOne(NativeHandle handle, UInt32 timeoutMs = Infinite) noexcept
```

等待单个对象。

- 参数 `handle`：句柄。
- 参数 `timeoutMs`：超时毫秒。
- 返回：触发返回 true；超时或失败返回 false。
## ASL/OSLibrary/Windows/SystemInformation.h

#### `ProcessorArchitecture`（类型）

```cpp
enum class ProcessorArchitecture : UInt32 {
```

处理器架构（数值与 `PROCESSOR_ARCHITECTURE_*` 一致）。

#### `Unknown`（枚举值）

```cpp
Unknown = 0xFFFF
```

未知。

#### `X86`（枚举值）

```cpp
X86 = 0
```

x86。

#### `Arm`（枚举值）

```cpp
Arm = 5
```

ARM（32 位）。

#### `Ia64`（枚举值）

```cpp
Ia64 = 6
```

Itanium。

#### `Amd64`（枚举值）

```cpp
Amd64 = 9
```

x64。

#### `Arm64`（枚举值）

```cpp
Arm64 = 12
```

ARM64。

#### `ToString`（方法）

```cpp
inline const char* ToString(ProcessorArchitecture architecture) noexcept
```

把架构枚举转成稳定文本。

- 参数 `architecture`：架构。
- 返回：例如 `"x64"` / `"ARM64"`；未知时返回 `"Unknown"`。
#### `OsVersionInfo`（类型）

```cpp
struct OsVersionInfo {
```

操作系统版本信息。

#### `OsVersionInfo::MajorVersion`（字段）

```cpp
UInt32 MajorVersion
```

主版本号。

#### `OsVersionInfo::MinorVersion`（字段）

```cpp
UInt32 MinorVersion
```

次版本号。

#### `OsVersionInfo::BuildNumber`（字段）

```cpp
UInt32 BuildNumber
```

内部版本号（build）。

#### `OsVersionInfo::Revision`（字段）

```cpp
UInt32 Revision
```

修订号（来自 UBR 注册表项，取不到时为 0）。

#### `OsVersionInfo::PlatformId`（字段）

```cpp
UInt32 PlatformId
```

平台标识（Win32 上恒为 2）。

#### `OsVersionInfo::ServicePackMajor`（字段）

```cpp
UInt16 ServicePackMajor
```

Service Pack 主版本号。

#### `OsVersionInfo::ServicePackMinor`（字段）

```cpp
UInt16 ServicePackMinor
```

Service Pack 次版本号。

#### `OsVersionInfo::SuiteMask`（字段）

```cpp
UInt16 SuiteMask
```

套件掩码（`VER_SUITE_*` 的组合）。

#### `OsVersionInfo::ProductType`（字段）

```cpp
UInt8 ProductType
```

产品类型：1 = 工作站，2 = 域控制器，3 = 服务器。

#### `OsVersionInfo::IsServer`（字段）

```cpp
bool IsServer = false
```

是否服务器版本。

#### `OsVersionInfo::ProductName`（字段）

```cpp
String ProductName
```

市场名称，例如 `"Windows 11 24H2"`。

#### `OsVersionInfo::VersionString`（字段）

```cpp
String VersionString
```

"major.minor.build.revision" 形式的版本串。

#### `MemoryStatus`（类型）

```cpp
struct MemoryStatus {
```

物理内存与页面文件使用情况（对应 `MEMORYSTATUSEX`）。

#### `MemoryStatus::TotalPhysical`（字段）

```cpp
UInt64 TotalPhysical
```

物理内存总量（字节）。

#### `MemoryStatus::AvailablePhysical`（字段）

```cpp
UInt64 AvailablePhysical
```

可用物理内存（字节）。

#### `MemoryStatus::TotalPageFile`（字段）

```cpp
UInt64 TotalPageFile
```

提交限制总量（字节）。

#### `MemoryStatus::AvailablePageFile`（字段）

```cpp
UInt64 AvailablePageFile
```

可用提交量（字节）。

#### `MemoryStatus::TotalVirtual`（字段）

```cpp
UInt64 TotalVirtual
```

用户态虚拟地址空间总量（字节）。

#### `MemoryStatus::AvailableVirtual`（字段）

```cpp
UInt64 AvailableVirtual
```

可用用户态虚拟地址空间（字节）。

#### `MemoryStatus::LoadPercent`（字段）

```cpp
UInt32 LoadPercent
```

已用物理内存百分比（0..100）。

#### `ScreenMetrics`（类型）

```cpp
struct ScreenMetrics {
```

屏幕度量。

#### `ScreenMetrics::PrimaryWidth`（字段）

```cpp
Int32 PrimaryWidth
```

主显示器宽度（像素）。

#### `ScreenMetrics::PrimaryHeight`（字段）

```cpp
Int32 PrimaryHeight
```

主显示器高度（像素）。

#### `ScreenMetrics::VirtualLeft`（字段）

```cpp
Int32 VirtualLeft
```

虚拟屏幕左上角 X（多显示器时可能为负）。

#### `ScreenMetrics::VirtualTop`（字段）

```cpp
Int32 VirtualTop
```

虚拟屏幕左上角 Y（多显示器时可能为负）。

#### `ScreenMetrics::VirtualWidth`（字段）

```cpp
Int32 VirtualWidth
```

虚拟屏幕总宽度。

#### `ScreenMetrics::VirtualHeight`（字段）

```cpp
Int32 VirtualHeight
```

虚拟屏幕总高度。

#### `ScreenMetrics::MonitorCount`（字段）

```cpp
UInt32 MonitorCount
```

显示器数量。

#### `ScreenMetrics::Dpi`（字段）

```cpp
UInt32 Dpi = 96
```

系统 DPI（96 表示 100% 缩放）。

#### `MonitorInfo`（类型）

```cpp
struct MonitorInfo {
```

单个显示器的几何与身份。

#### `MonitorInfo::Left`（字段）

```cpp
Int32 Left
```

显示器矩形左边界（虚拟屏幕坐标）。

#### `MonitorInfo::Top`（字段）

```cpp
Int32 Top
```

显示器矩形上边界。

#### `MonitorInfo::Right`（字段）

```cpp
Int32 Right
```

显示器矩形右边界（不含）。

#### `MonitorInfo::Bottom`（字段）

```cpp
Int32 Bottom
```

显示器矩形下边界（不含）。

#### `MonitorInfo::WorkLeft`（字段）

```cpp
Int32 WorkLeft
```

工作区左边界（扣除任务栏）。

#### `MonitorInfo::WorkTop`（字段）

```cpp
Int32 WorkTop
```

工作区上边界。

#### `MonitorInfo::WorkRight`（字段）

```cpp
Int32 WorkRight
```

工作区右边界。

#### `MonitorInfo::WorkBottom`（字段）

```cpp
Int32 WorkBottom
```

工作区下边界。

#### `MonitorInfo::IsPrimary`（字段）

```cpp
bool IsPrimary = false
```

是否主显示器。

#### `MonitorInfo::DeviceName`（字段）

```cpp
String DeviceName
```

设备名，例如 `"\\\\.\\DISPLAY1"`。

#### `PowerStatus`（类型）

```cpp
struct PowerStatus {
```

电源状态快照（对应 `SYSTEM_POWER_STATUS`）。

#### `PowerStatus::AcLineOnline`（字段）

```cpp
bool AcLineOnline = false
```

是否接交流电；未知时为 false。

#### `PowerStatus::BatteryPresent`（字段）

```cpp
bool BatteryPresent = false
```

是否存在电池。

#### `PowerStatus::Charging`（字段）

```cpp
bool Charging = false
```

是否正在充电。

#### `PowerStatus::BatteryPercent`（字段）

```cpp
UInt8 BatteryPercent = 255
```

剩余电量百分比（0..100）；未知时为 255。

#### `PowerStatus::BatteryLifeSeconds`（字段）

```cpp
UInt32 BatteryLifeSeconds = 0xFFFFFFFFu
```

剩余电池秒数；未知时为 0xFFFFFFFF。

#### `PowerStatus::BatteryFullLifeSeconds`（字段）

```cpp
UInt32 BatteryFullLifeSeconds = 0xFFFFFFFFu
```

满电电池秒数；未知时为 0xFFFFFFFF。

#### `PerformanceInfo`（类型）

```cpp
struct PerformanceInfo {
```

系统级内存与对象计数（对应 `PERFORMANCE_INFORMATION`）。

- 说明：除 `PageSize` 与三个计数外，其余字段的单位都是**页**—— 这是 `GetPerformanceInfo` 的原生单位。需要字节数时用 `CommitTotalBytes()` 这类换算函数，别自己乘错。
#### `PerformanceInfo::CommitTotal`（字段）

```cpp
UInt64 CommitTotal
```

已提交页数（全系统）。

#### `PerformanceInfo::CommitLimit`（字段）

```cpp
UInt64 CommitLimit
```

可提交上限（物理内存 + 页面文件）。

#### `PerformanceInfo::CommitPeak`（字段）

```cpp
UInt64 CommitPeak
```

历史提交峰值。

#### `PerformanceInfo::PhysicalTotal`（字段）

```cpp
UInt64 PhysicalTotal
```

物理内存总页数。

#### `PerformanceInfo::PhysicalAvailable`（字段）

```cpp
UInt64 PhysicalAvailable
```

可用物理页数。

#### `PerformanceInfo::SystemCache`（字段）

```cpp
UInt64 SystemCache
```

系统缓存页数。

#### `PerformanceInfo::KernelTotal`（字段）

```cpp
UInt64 KernelTotal
```

内核占用总页数。

#### `PerformanceInfo::KernelPaged`（字段）

```cpp
UInt64 KernelPaged
```

内核可分页页数。

#### `PerformanceInfo::KernelNonpaged`（字段）

```cpp
UInt64 KernelNonpaged
```

内核不可分页页数。

#### `PerformanceInfo::PageSize`（字段）

```cpp
UInt32 PageSize
```

页大小（字节）。

#### `PerformanceInfo::HandleCount`（字段）

```cpp
UInt32 HandleCount
```

系统句柄总数。

#### `PerformanceInfo::ProcessCount`（字段）

```cpp
UInt32 ProcessCount
```

进程总数。

#### `PerformanceInfo::ThreadCount`（字段）

```cpp
UInt32 ThreadCount
```

线程总数。

#### `PerformanceInfo::CommitTotalBytes`（方法）

```cpp
UInt64 CommitTotalBytes() const noexcept
```

已提交字节数。

- 返回：字节数。
#### `PerformanceInfo::CommitLimitBytes`（方法）

```cpp
UInt64 CommitLimitBytes() const noexcept
```

可提交上限字节数。

- 返回：字节数。
#### `PerformanceInfo::PhysicalTotalBytes`（方法）

```cpp
UInt64 PhysicalTotalBytes() const noexcept
```

物理内存总字节数。

- 返回：字节数。
#### `PerformanceInfo::PhysicalAvailableBytes`（方法）

```cpp
UInt64 PhysicalAvailableBytes() const noexcept
```

可用物理内存字节数。

- 返回：字节数。
#### `SystemInformation`（类型）

```cpp
class SystemInformation final {
```

只读系统信息门面，全部是静态函数。

- 说明：这些查询没有副作用，可以在任意线程并发调用（Win32 侧本身无状态）。
#### `SystemInformation::OsVersion`（方法）

```cpp
static OsVersionInfo OsVersion()
```

查询操作系统版本（失败时返回全零结构）。

- 返回：版本信息。
#### `SystemInformation::ComputerName`（方法）

```cpp
static String ComputerName()
```

计算机名（NetBIOS 名，最长 15 字符）。

- 返回：名称；失败时返回空串。
#### `SystemInformation::DnsHostName`（方法）

```cpp
static String DnsHostName()
```

计算机的 DNS 主机名（可能含域名后缀）。

- 返回：名称；失败时返回空串。
#### `SystemInformation::UserName`（方法）

```cpp
static String UserName()
```

当前登录用户名。

- 返回：用户名；失败时返回空串。
#### `SystemInformation::UserDomain`（方法）

```cpp
static String UserDomain()
```

当前用户所属的域 / 工作组名。

- 返回：域名；取不到时返回空串。
#### `SystemInformation::UserProfileDirectory`（方法）

```cpp
static String UserProfileDirectory()
```

当前用户的配置文件目录（`%USERPROFILE%` 的真实值）。

- 返回：目录路径；失败时返回空串。
#### `SystemInformation::ProcessorCount`（方法）

```cpp
static UInt32 ProcessorCount() noexcept
```

可用逻辑处理器数量（跨处理器组，等价于 .NET 的 `ProcessorCount`）。

- 返回：处理器数量；至少为 1。
#### `SystemInformation::Architecture`（方法）

```cpp
static ProcessorArchitecture Architecture() noexcept
```

本机（不是进程）的处理器架构。

- 返回：架构。
#### `SystemInformation::PageSize`（方法）

```cpp
static UInt32 PageSize() noexcept
```

系统页大小（字节）。

- 返回：页大小。
#### `SystemInformation::AllocationGranularity`（方法）

```cpp
static UInt32 AllocationGranularity() noexcept
```

虚拟内存分配粒度（字节）。

- 返回：分配粒度。
#### `SystemInformation::Memory`（方法）

```cpp
static MemoryStatus Memory() noexcept
```

物理内存状态快照。

- 返回：内存状态；查询失败时返回全零结构。
#### `SystemInformation::TotalPhysicalMemory`（方法）

```cpp
static UInt64 TotalPhysicalMemory() noexcept
```

物理内存总量（字节）。

- 返回：字节数。
#### `SystemInformation::Performance`（方法）

```cpp
static PerformanceInfo Performance() noexcept
```

系统级内存与对象计数（提交量 / 内核占用 / 句柄数 / 进程线程数）。

- 返回：性能计数；查询失败时返回全零结构。
#### `SystemInformation::TickCount`（方法）

```cpp
static UInt64 TickCount() noexcept
```

系统启动至今的毫秒数（对应 `Environment.TickCount64`）。

- 返回：毫秒数。
#### `SystemInformation::UptimeMilliseconds`（方法）

```cpp
static UInt64 UptimeMilliseconds() noexcept
```

系统启动至今的毫秒数。

- 返回：毫秒数。
#### `SystemInformation::BootTimeFileTime`（方法）

```cpp
static UInt64 BootTimeFileTime() noexcept
```

系统启动时刻，以 Windows FILETIME 表示（自 1601-01-01 UTC 起的 100ns 数）。

- 返回：FILETIME 值；失败时返回 0。
#### `SystemInformation::SystemDirectory`（方法）

```cpp
static String SystemDirectory()
```

系统目录（通常是 `C:\Windows\System32`）。

- 返回：目录路径；失败时返回空串。
#### `SystemInformation::WindowsDirectory`（方法）

```cpp
static String WindowsDirectory()
```

Windows 目录。

- 返回：目录路径；失败时返回空串。
#### `SystemInformation::TempPath`（方法）

```cpp
static String TempPath()
```

当前进程的临时目录（不含末尾反斜杠）。

- 返回：目录路径；失败时返回空串。
#### `SystemInformation::Screen`（方法）

```cpp
static ScreenMetrics Screen() noexcept
```

屏幕度量（主显示器、虚拟屏幕、显示器数量、DPI）。

- 返回：度量结果。
#### `SystemInformation::Monitors`（方法）

```cpp
static std::vector<MonitorInfo> Monitors()
```

枚举全部显示器（几何、工作区、主屏标记与设备名）。

- 返回：显示器列表；枚举失败时为空。
#### `SystemInformation::Power`（方法）

```cpp
static PowerStatus Power() noexcept
```

查询电源状态（交流电、电池、电量与续航）。

- 返回：电源状态；查询失败时字段保持默认值。
#### `SystemInformation::ExpandEnvironment`（方法）

```cpp
static String ExpandEnvironment(const String& text)
```

展开 `%VAR%` 形式的环境变量；失败时原样返回。

- 参数 `text`：含环境变量引用的文本。
- 返回：展开后的文本。
#### `SystemInformation::CommandLine`（方法）

```cpp
static String CommandLine()
```

当前进程的完整命令行。

- 返回：命令行文本；失败时为空串。
#### `SystemInformation::CurrentDirectory`（方法）

```cpp
static String CurrentDirectory()
```

当前工作目录（不含结尾反斜杠，根目录除外）。

- 返回：目录路径；失败时为空串。
#### `SystemInformation::IsRemoteSession`（方法）

```cpp
static bool IsRemoteSession() noexcept
```

当前会话是否为远程桌面会话。

- 返回：是远程会话时为 true。
#### `SystemInformation::IsServer`（方法）

```cpp
static bool IsServer() noexcept
```

操作系统是否为服务器版本。

- 返回：服务器版本为 true。
## ASL/OSLibrary/Windows/Volumes.h

#### `VolumeType`（类型）

```cpp
enum class VolumeType : UInt32 {
```

卷类型。

- 说明：名字不能叫 `DriveType`：`shlobj_core.h` 在全局命名空间里声明了 同名函数 `DriveType(int)`，函数名会遮蔽类型名， 用户一旦 `using namespace` 就没法再写 `DriveType::Fixed`。 跨平台的等价物也已相应改名为 `ASL::IO::DriveKind`。
#### `Unknown`（枚举值）

```cpp
Unknown = 0
```

无法确定。

#### `NoRootDirectory`（枚举值）

```cpp
NoRootDirectory = 1
```

根目录无效。

#### `Removable`（枚举值）

```cpp
Removable = 2
```

可移动驱动器（U 盘、软驱）。

#### `Fixed`（枚举值）

```cpp
Fixed = 3
```

固定驱动器（硬盘、SSD）。

#### `Network`（枚举值）

```cpp
Network = 4
```

网络驱动器。

#### `CdRom`（枚举值）

```cpp
CdRom = 5
```

光盘驱动器。

#### `RamDisk`（枚举值）

```cpp
RamDisk = 6
```

RAM 磁盘。

#### `ToString`（方法）

```cpp
inline const char* ToString(VolumeType type) noexcept
```

把驱动器类型转成稳定文本。

- 参数 `type`：驱动器类型。
- 返回：例如 `"Fixed"`。
#### `VolumeInfo`（类型）

```cpp
struct VolumeInfo {
```

单个卷的信息。

#### `VolumeInfo::RootPath`（字段）

```cpp
String RootPath
```

根路径，形如 `"C:\\"`（不含结尾反斜杠时为 `"C:"`）。

#### `VolumeInfo::Label`（字段）

```cpp
String Label
```

卷标；无卷标时为空串。

#### `VolumeInfo::FileSystemName`（字段）

```cpp
String FileSystemName
```

文件系统名，例如 `"NTFS"` / `"exFAT"`。

#### `VolumeInfo::Type`（字段）

```cpp
VolumeType Type = VolumeType::Unknown
```

卷类型。

- 说明：名字不能叫 `DriveType`：`shlobj_core.h` 在全局命名空间里声明了 同名函数 `DriveType(int)`，函数名会遮蔽类型名， 用户一旦 `using namespace` 就没法再写 `DriveType::Fixed`。 跨平台的等价物也已相应改名为 `ASL::IO::DriveKind`。
#### `VolumeInfo::TotalBytes`（字段）

```cpp
UInt64 TotalBytes
```

卷总容量（字节）。

#### `VolumeInfo::FreeBytes`（字段）

```cpp
UInt64 FreeBytes
```

可用空间（字节，按当前用户配额计算）。

#### `VolumeInfo::AvailableFreeBytes`（字段）

```cpp
UInt64 AvailableFreeBytes
```

可用空间（字节，不按配额计算，等于 `FreeBytes` 时表示无配额）。

#### `VolumeInfo::SerialNumber`（字段）

```cpp
UInt32 SerialNumber
```

卷序列号（格式化时生成，非硬件序列号）。

#### `VolumeInfo::MaxComponentLength`（字段）

```cpp
UInt32 MaxComponentLength
```

文件名最大长度（字符）。

#### `VolumeInfo::FileSystemFlags`（字段）

```cpp
UInt32 FileSystemFlags
```

文件系统标志（`FILE_*` 位组合：大小写敏感、支持压缩等）。

#### `VolumeInfo::IsReady`（字段）

```cpp
bool IsReady = false
```

卷是否已就绪（有介质且可访问）。

#### `VolumeInfo::UsedBytes`（方法）

```cpp
UInt64 UsedBytes() const noexcept
```

已用容量（字节）。

- 返回：总容量减去可用容量。
#### `VolumeInfo::UsageRatio`（方法）

```cpp
double UsageRatio() const noexcept
```

已用比例（0..1）。

- 返回：比例；总容量为 0 时返回 0。
#### `Volumes`（类型）

```cpp
class Volumes final {
```

驱动器 / 卷查询门面。

#### `Volumes::GetVolume`（方法）

```cpp
static VolumeInfo GetVolume(const String& root)
```

查询指定根路径的卷信息。

- 参数 `root`：根路径，例如 `"C:\\"` 或 `"C:"`。
- 返回：卷信息；路径无效时 `Type` 为 `Unknown`、`IsReady` 为 false。
#### `Volumes::GetVolumes`（方法）

```cpp
static Collections::List<VolumeInfo> GetVolumes()
```

枚举本机所有逻辑驱动器。

- 返回：卷列表；顺序与系统返回一致（通常是盘符顺序）。
#### `Volumes::IsReady`（方法）

```cpp
static bool IsReady(const String& root)
```

卷是否就绪。

- 参数 `root`：根路径。
- 返回：就绪时为 true。
#### `Volumes::GetTotalBytes`（方法）

```cpp
static UInt64 GetTotalBytes(const String& root)
```

卷的总容量（字节）。

- 参数 `root`：根路径。
- 返回：容量；卷不可用时返回 0。
#### `Volumes::GetFreeBytes`（方法）

```cpp
static UInt64 GetFreeBytes(const String& root)
```

卷的可用容量（字节）。

- 参数 `root`：根路径。
- 返回：可用容量；卷不可用时返回 0。
## ASL/OSLibrary/Windows/Windowing.h

#### `WindowRect`（类型）

```cpp
struct WindowRect final {
```

窗口矩形（屏幕坐标）。

#### `WindowRect::X`（字段）

```cpp
Int32 X
```

左上角 X。

#### `WindowRect::Y`（字段）

```cpp
Int32 Y
```

左上角 Y。

#### `WindowRect::Width`（字段）

```cpp
Int32 Width
```

宽度。

#### `WindowRect::Height`（字段）

```cpp
Int32 Height
```

高度。

#### `WindowHandle`（类型）

```cpp
class WindowHandle final {
```

窗口句柄包装（不暴露 Win32 类型）。

#### `WindowHandle::WindowHandle`（方法）

```cpp
WindowHandle() noexcept
```

默认构造空句柄。

#### `WindowHandle::WindowHandle`（方法）

```cpp
explicit WindowHandle(void* value) noexcept : value(value)
```

从原生指针构造。

- 参数 `value`：原生句柄。
#### `WindowHandle::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

句柄是否有效。

#### `WindowHandle::Native`（方法）

```cpp
void* Native() const noexcept
```

原生句柄（仅在确认平台时使用）。

#### `WindowHandle::operator`（方法）

```cpp
bool operator==(const WindowHandle& other) const noexcept
```

相等比较。

- 参数 `other`：另一个句柄。
- 返回：相同返回 true。
#### `WindowHandle::operator`（方法）

```cpp
bool operator!=(const WindowHandle& other) const noexcept
```

不等比较。

- 参数 `other`：另一个句柄。
- 返回：不同返回 true。
#### `WindowInfo`（类型）

```cpp
struct WindowInfo final {
```

顶层窗口快照。

#### `WindowInfo::Handle`（字段）

```cpp
WindowHandle Handle
```

窗口句柄。

#### `WindowInfo::Title`（字段）

```cpp
String Title
```

窗口标题。

#### `WindowInfo::ClassName`（字段）

```cpp
String ClassName
```

窗口类名。

#### `WindowInfo::Rect`（字段）

```cpp
WindowRect Rect
```

窗口矩形。

#### `WindowInfo::IsVisible`（字段）

```cpp
bool IsVisible = false
```

是否可见。

#### `Windowing`（类型）

```cpp
class Windowing final {
```

顶层窗口查询与管理。

#### `Windowing::Foreground`（方法）

```cpp
static WindowHandle Foreground() noexcept
```

当前前台窗口。

- 返回：句柄；没有前台窗口时无效。
#### `Windowing::SetForeground`（方法）

```cpp
static bool SetForeground(WindowHandle handle) noexcept
```

把窗口置于前台。

- 参数 `handle`：窗口句柄。
- 返回：成功返回 true。
#### `Windowing::FindByTitle`（方法）

```cpp
static WindowHandle FindByTitle(StringView title, bool exact = true) noexcept
```

按标题查找顶层窗口。

- 参数 `title`：标题文本。
- 参数 `exact`：是否要求完全一致；否则按子串匹配。
- 返回：找到的句柄。
#### `Windowing::FindByClass`（方法）

```cpp
static WindowHandle FindByClass(StringView className) noexcept
```

按窗口类名查找顶层窗口。

- 参数 `className`：类名（区分大小写）。
- 返回：找到的句柄。
#### `Windowing::EnumerateTopLevel`（方法）

```cpp
static Collections::List<WindowInfo> EnumerateTopLevel()
```

枚举全部顶层窗口。

- 返回：窗口快照列表（包含不可见窗口）。
#### `Windowing::GetTitle`（方法）

```cpp
static String GetTitle(WindowHandle handle) noexcept
```

读取窗口标题。

- 参数 `handle`：窗口句柄。
- 返回：UTF-8 标题；失败返回空串。
#### `Windowing::GetClassName`（方法）

```cpp
static String GetClassName(WindowHandle handle) noexcept
```

读取窗口类名。

- 参数 `handle`：窗口句柄。
- 返回：UTF-8 类名；失败返回空串。
#### `Windowing::GetRect`（方法）

```cpp
static WindowRect GetRect(WindowHandle handle) noexcept
```

读取窗口矩形。

- 参数 `handle`：窗口句柄。
- 返回：矩形；失败返回全 0。
#### `Windowing::IsVisible`（方法）

```cpp
static bool IsVisible(WindowHandle handle) noexcept
```

窗口是否可见。

- 参数 `handle`：窗口句柄。
- 返回：可见返回 true。
#### `Windowing::SetBounds`（方法）

```cpp
static bool SetBounds(WindowHandle handle, const WindowRect& rect, bool repaint = true) noexcept
```

移动并调整窗口矩形（不改变 Z 序与激活状态）。

- 参数 `handle`：窗口句柄。
- 参数 `rect`：目标矩形（屏幕坐标）。
- 参数 `repaint`：是否立即重绘。
- 返回：成功返回 true。
#### `Windowing::Move`（方法）

```cpp
static bool Move(WindowHandle handle, Int32 deltaX, Int32 deltaY) noexcept
```

相对移动窗口（保持大小）。

- 参数 `handle`：窗口句柄。
- 参数 `deltaX`：X 增量。
- 参数 `deltaY`：Y 增量。
- 返回：成功返回 true。
#### `Windowing::Resize`（方法）

```cpp
static bool Resize(WindowHandle handle, Int32 width, Int32 height) noexcept
```

调整窗口大小（保持位置）。

- 参数 `handle`：窗口句柄。
- 参数 `width`：新宽度（不得为负）。
- 参数 `height`：新高度（不得为负）。
- 返回：成功返回 true。
#### `Windowing::Show`（方法）

```cpp
static bool Show(WindowHandle handle, bool visible) noexcept
```

显示或隐藏窗口。

- 参数 `handle`：窗口句柄。
- 参数 `visible`：是否显示。
- 返回：成功返回 true。
#### `Windowing::Minimize`（方法）

```cpp
static bool Minimize(WindowHandle handle) noexcept
```

最小化窗口。

- 参数 `handle`：窗口句柄。
- 返回：成功返回 true。
#### `Windowing::Maximize`（方法）

```cpp
static bool Maximize(WindowHandle handle) noexcept
```

最大化窗口。

- 参数 `handle`：窗口句柄。
- 返回：成功返回 true。
#### `Windowing::Restore`（方法）

```cpp
static bool Restore(WindowHandle handle) noexcept
```

还原窗口（从最小化/最大化恢复）。

- 参数 `handle`：窗口句柄。
- 返回：成功返回 true。
#### `Windowing::IsMinimized`（方法）

```cpp
static bool IsMinimized(WindowHandle handle) noexcept
```

窗口是否最小化。

- 参数 `handle`：窗口句柄。
- 返回：最小化返回 true。
#### `Windowing::IsMaximized`（方法）

```cpp
static bool IsMaximized(WindowHandle handle) noexcept
```

窗口是否最大化。

- 参数 `handle`：窗口句柄。
- 返回：最大化返回 true。
#### `Windowing::SetTopmost`（方法）

```cpp
static bool SetTopmost(WindowHandle handle, bool topmost) noexcept
```

设置/取消置顶。

- 参数 `handle`：窗口句柄。
- 参数 `topmost`：是否置顶。
- 返回：成功返回 true。
#### `Windowing::SetTitle`（方法）

```cpp
static bool SetTitle(WindowHandle handle, StringView title) noexcept
```

设置窗口标题。

- 参数 `handle`：窗口句柄。
- 参数 `title`：UTF-8 标题。
- 返回：成功返回 true。
#### `Windowing::Close`（方法）

```cpp
static bool Close(WindowHandle handle) noexcept
```

请求窗口关闭（投递 WM_CLOSE，不强制终止）。

- 参数 `handle`：窗口句柄。
- 返回：投递成功返回 true。
## ASL/OSLibrary/Windows/Internal/Api.h

#### `NativeHandle`（别名）

```cpp
using NativeHandle = void*
```

原生句柄的不透明表示。

- 说明：与 `HANDLE` 的布局完全一致（都是指针宽度），但类型是 `void*`， 因此公开头文件不需要 `<windows.h>`，也不会把 `HANDLE` 这个 typedef 带进用户命名空间。 内部使用时用 `reinterpret_cast<HANDLE>` 换回去，这在 Windows 上是 value-preserving 的。
#### `InvalidNativeHandle`（字段）

```cpp
inline constexpr NativeHandle InvalidNativeHandle = nullptr
```

无效句柄：Win32 侧的 `NULL` / `INVALID_HANDLE_VALUE` 由各封装自行判定。

#### `Widen`（方法）

```cpp
inline std::wstring Widen(const char* text, SizeType length = InvalidIndex)
```

把 UTF-8 文本转成 UTF-16（供 Win32 的 W 系列 API 使用）。

- 参数 `text`：UTF-8 起始位置。
- 参数 `length`：字节数；传 `InvalidIndex` 表示按 '\0' 结尾计算。
- 返回：UTF-16 文本；转换失败时返回空串。
#### `Widen`（方法）

```cpp
inline std::wstring Widen(const String& text)
```

把 UTF-8 文本转成 UTF-16。

- 参数 `text`：UTF-8 文本。
- 返回：UTF-16 文本。
#### `Narrow`（方法）

```cpp
inline String Narrow(const wchar_t* text, int length = -1)
```

把 UTF-16 文本转成 UTF-8。

- 参数 `text`：UTF-16 起始位置。
- 参数 `length`：码元数；传 -1 表示按 '\0' 结尾计算。
- 返回：UTF-8 文本；失败时返回空串。
#### `Narrow`（方法）

```cpp
inline String Narrow(const std::wstring& text)
```

把 UTF-16 文本转成 UTF-8。

- 参数 `text`：UTF-16 文本。
- 返回：UTF-8 文本。
#### `LastError`（方法）

```cpp
inline UInt32 LastError() noexcept
```

读取线程最近一次失败的错误码（对应 `GetLastError`）。

- 返回：错误码。
#### `SetLastError`（方法）

```cpp
inline void SetLastError(UInt32 code) noexcept
```

写入线程最近一次错误码（对应 `SetLastError`）。

- 参数 `code`：错误码。
#### `InfiniteTimeout`（字段）

```cpp
inline constexpr UInt32 InfiniteTimeout = 0xFFFFFFFFu
```

无限等待（对应 `INFINITE`）。

#### `Utf8CodePage`（字段）

```cpp
inline constexpr UInt32 Utf8CodePage = 65001u
```

UTF-8 代码页（对应 `CP_UTF8`）。
