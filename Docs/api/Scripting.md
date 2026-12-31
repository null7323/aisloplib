# ASL API 参考 · Scripting

> 本页由本地文档工具从源码 XML 注释自动生成，请勿手工编辑。

| 指标 | 数量 |
|---|---:|
| 头文件 | 57 |
| 类型 / 别名 | 176 |
| 方法 / 函数 | 919 |
| 字段 | 343 |
| 枚举值 | 230 |
| 符号总数 | 1668 |
| 已文档化 | 1668 |

## 头文件

- `ASL/Scripting/BrainfuckInterpreter.h`
- `ASL/Scripting/BreakpointSet.h`
- `ASL/Scripting/Bytecode.h`
- `ASL/Scripting/BytecodeDiff.h`
- `ASL/Scripting/BytecodeMetrics.h`
- `ASL/Scripting/BytecodePerfKernels.h`
- `ASL/Scripting/BytecodeVerifier.h`
- `ASL/Scripting/BytecodeWord.h`
- `ASL/Scripting/ChunkCompactor.h`
- `ASL/Scripting/CronBridge.h`
- `ASL/Scripting/Disassembler.h`
- `ASL/Scripting/EventLoop.h`
- `ASL/Scripting/ExecutionBudget.h`
- `ASL/Scripting/ForthInterpreter.h`
- `ASL/Scripting/GraphicsBinding.h`
- `ASL/Scripting/HostBindings.h`
- `ASL/Scripting/HotPath.h`
- `ASL/Scripting/ImmediateDecode.h`
- `ASL/Scripting/IntLiteralParse.h`
- `ASL/Scripting/JavaScriptCompiler.h`
- `ASL/Scripting/JitCode.h`
- `ASL/Scripting/JumpResolve.h`
- `ASL/Scripting/LuaCompiler.h`
- `ASL/Scripting/NameTable.h`
- `ASL/Scripting/NativeBinding.h`
- `ASL/Scripting/NativeInterop.h`
- `ASL/Scripting/OpcodeDispatchTable.h`
- `ASL/Scripting/OpcodeFoldLite.h`
- `ASL/Scripting/OpcodeWidth.h`
- `ASL/Scripting/Optimizer.h`
- `ASL/Scripting/Promise.h`
- `ASL/Scripting/PythonCompiler.h`
- `ASL/Scripting/RegisterAllocator.h`
- `ASL/Scripting/RegisterMachine.h`
- `ASL/Scripting/RegisterNameFormat.h`
- `ASL/Scripting/RegisterOptimizer.h`
- `ASL/Scripting/SchemeInterpreter.h`
- `ASL/Scripting/ScriptAssert.h`
- `ASL/Scripting/ScriptBatchRunner.h`
- `ASL/Scripting/ScriptBenchmark.h`
- `ASL/Scripting/ScriptConstantPool.h`
- `ASL/Scripting/ScriptDiagnosticFormatter.h`
- `ASL/Scripting/ScriptEngine.h`
- `ASL/Scripting/ScriptJit.h`
- `ASL/Scripting/ScriptModuleCache.h`
- `ASL/Scripting/ScriptRepl.h`
- `ASL/Scripting/ScriptSession.h`
- `ASL/Scripting/ScriptSourceMap.h`
- `ASL/Scripting/ScriptTemplate.h`
- `ASL/Scripting/ScriptValue.h`
- `ASL/Scripting/ScriptValueFormatter.h`
- `ASL/Scripting/Scripting.h`
- `ASL/Scripting/StackDelta.h`
- `ASL/Scripting/StackFrameLite.h`
- `ASL/Scripting/TypedScript.h`
- `ASL/Scripting/VirtualMachine.h`
- `ASL/Scripting/X64Assembler.h`

## ASL/Scripting/BrainfuckInterpreter.h

#### `BrainfuckResult`（类型）

```cpp
struct BrainfuckResult {
```

Brainfuck 执行结果。

#### `BrainfuckResult::Success`（字段）

```cpp
bool Success = false
```

是否成功。

#### `BrainfuckResult::OutputChecksum`（字段）

```cpp
UInt64 OutputChecksum
```

输出字节校验和。

#### `BrainfuckResult::OutputCount`（字段）

```cpp
SizeType OutputCount
```

输出字节数。

#### `BrainfuckResult::Output`（字段）

```cpp
String Output
```

输出文本（最多 1 MiB，超出后只累计校验和）。

#### `BrainfuckResult::Steps`（字段）

```cpp
SizeType Steps
```

执行指令数。

#### `BrainfuckInterpreter`（类型）

```cpp
class BrainfuckInterpreter final {
```

Brainfuck 解释器。

#### `BrainfuckInterpreter::BrainfuckInterpreter`（方法）

```cpp
BrainfuckInterpreter()
```

构造 `BrainfuckInterpreter`：按参数初始化实例。

#### `BrainfuckInterpreter::Run`（方法）

```cpp
static BrainfuckResult Run(StringView program, StringView input)
```

执行一段程序。

- 参数 `program`：程序文本。
- 参数 `input`：输入文本。
- 返回：执行结果。
## ASL/Scripting/BreakpointSet.h

#### `BreakpointSet`（类型）

```cpp
class BreakpointSet final {
```

有序断点行号集合。

#### `BreakpointSet::Insert`（方法）

```cpp
bool Insert(Int32 line)
```

添加断点行。

- 参数 `line`：行号。
- 返回：新添加返回 true；已存在返回 false。
#### `BreakpointSet::Remove`（方法）

```cpp
bool Remove(Int32 line)
```

移除断点行。

- 参数 `line`：行号。
- 返回：存在并移除返回 true。
#### `BreakpointSet::Toggle`（方法）

```cpp
bool Toggle(Int32 line)
```

切换断点行。

- 参数 `line`：行号。
- 返回：切换后处于启用状态返回 true。
#### `BreakpointSet::Contains`（方法）

```cpp
bool Contains(Int32 line) const noexcept
```

判断行是否设置断点。

- 参数 `line`：行号。
- 返回：存在返回 true。
#### `BreakpointSet::NextAtOrAfter`（方法）

```cpp
bool NextAtOrAfter(Int32 line, Int32& foundLine) const noexcept
```

查找大于等于给定行的下一个断点。

- 参数 `line`：起始行。
- 参数 `foundLine`：输出断点行。
- 返回：存在返回 true。
#### `BreakpointSet::Count`（方法）

```cpp
SizeType Count() const noexcept
```

断点数量。

- 返回：数量。
#### `BreakpointSet::Clear`（方法）

```cpp
void Clear() noexcept
```

清空断点。

## ASL/Scripting/Bytecode.h

#### `OpCode`（类型）

```cpp
enum class OpCode : UInt8 {
```

字节码操作码。

#### `Constant`（枚举值）

```cpp
Constant = 0
```

压入常量（A 为常量下标）。

#### `Undefined`（枚举值）

```cpp
Undefined
```

压入 undefined。

#### `Null`（枚举值）

```cpp
Null
```

压入 null。

#### `True`（枚举值）

```cpp
True
```

压入 true。

#### `False`（枚举值）

```cpp
False
```

压入 false。

#### `Dup`（枚举值）

```cpp
Dup
```

复制栈顶值。

#### `Pop`（枚举值）

```cpp
Pop
```

弹出栈顶。

#### `GetGlobal`（枚举值）

```cpp
GetGlobal
```

读全局（A 为名字常量下标）。

#### `SetGlobal`（枚举值）

```cpp
SetGlobal
```

写全局（A 为名字常量下标，保留值）。

#### `SetGlobalDiscard`（枚举值）

```cpp
SetGlobalDiscard
```

写全局并弹出值（后缀更新用）。

#### `GetLocal`（枚举值）

```cpp
GetLocal
```

读局部槽（A 为槽号）。

#### `GetCapture`（枚举值）

```cpp
GetCapture
```

读闭包捕获槽（A 为闭包环境槽号）。

#### `GetLocalCapture`（枚举值）

```cpp
GetLocalCapture
```

读当前调用的逃逸局部槽（A 为局部环境槽号）。

#### `SetCapture`（枚举值）

```cpp
SetCapture
```

写闭包捕获槽（A 为闭包环境槽号，保留值）。

#### `SetLocalCapture`（枚举值）

```cpp
SetLocalCapture
```

写当前调用的逃逸局部槽（A 为局部环境槽号，保留值）。

#### `SetCaptureDiscard`（枚举值）

```cpp
SetCaptureDiscard
```

写闭包捕获槽并弹出值。

#### `SetLocalCaptureDiscard`（枚举值）

```cpp
SetLocalCaptureDiscard
```

写当前调用的逃逸局部槽并弹出值。

#### `SetLocal`（枚举值）

```cpp
SetLocal
```

写局部槽（A 为槽号，保留值）。

#### `SetLocalDiscard`（枚举值）

```cpp
SetLocalDiscard
```

写局部槽并弹出值（后缀更新用）。

#### `IncLocal`（枚举值）

```cpp
IncLocal
```

局部槽自增/自减（A 为槽号，B 为增量，负值表示减），不改变操作数栈。

- 说明：由优化器把 `GetLocal a; Constant 1; Add|Sub; SetLocalDiscard a` 这段四连融合而来，是循环增量最常见的形态。B>0 走 Add 语义 （字符串左值按拼接处理），B<0 走减法语义，与原地字节码完全等价。
#### `IncField`（枚举值）

```cpp
IncField
```

属性自增/自减（A 为名字 ID，B 低位为方向、次低位为前后缀）。

- 说明：栈上只需要 target：`o.x++` 编译成 GetLocal o; IncField，读取、加减、 写回合并成一条。B 的 bit0 为 1 表示自减，bit1 为 1 表示后缀 （返回旧值）。语义按 JS：先 ToNumber 再加一，结果写回属性。
#### `IncFieldDiscard`（枚举值）

```cpp
IncFieldDiscard
```

属性自增并丢弃结果（语句级 `o.x++`）。

#### `IncIndex`（枚举值）

```cpp
IncIndex
```

下标自增/自减（B 低位为方向、次低位为前后缀）。

- 说明：栈上需要 target 与 index：`a[i]++` 编译成 GetLocal a; GetLocal i; IncIndex。 编码与语义同 IncField，且 target / index 只求值一次。
#### `IncIndexDiscard`（枚举值）

```cpp
IncIndexDiscard
```

下标自增并丢弃结果（语句级 `a[i]++`）。

#### `AddLocalLocal`（枚举值）

```cpp
AddLocalLocal
```

局部槽算术写回：dst = lhs + rhs（A 为目标槽，B 打包两个源槽）。

- 说明：B 的低 16 位是 rhs、高 16 位是 lhs，因此要求三个槽号都小于 65536。 由优化器把 `GetLocal lhs; GetLocal rhs; Add; SetLocalDiscard dst` 融合而来，覆盖 `s += i` / `c = a + b` 这类循环累加，不改变操作数栈。
#### `SubLocalLocal`（枚举值）

```cpp
SubLocalLocal
```

局部槽算术写回：dst = lhs - rhs。

#### `MulLocalLocal`（枚举值）

```cpp
MulLocalLocal
```

局部槽算术写回：dst = lhs * rhs。

#### `CompareLocalConst`（枚举值）

```cpp
CompareLocalConst
```

局部槽与常量比较并压入布尔结果。

- 说明：A 为槽号，B 的 bit4..31 为常量下标、bit0..3 为比较种类 （0 Less / 1 LessEqual / 2 Greater / 3 GreaterEqual / 4 Equal / 5 NotEqual / 6 StrictEqual / 7 StrictNotEqual）。 由优化器把 `GetLocal a; Constant c; Less` 三连融合而来， 循环条件因此从四条指令降到两条。
#### `ModLocalConst`（枚举值）

```cpp
ModLocalConst
```

局部槽与常量取模（A 为槽号，B 为常量下标），栈净效果为压入结果。

- 说明：由优化器把 `GetLocal a; Constant c; Mod` 三连融合而来，是 `a[i % 4]` 这类下标计算的常见形态；语义复用 VM 的 ModuloValues。
#### `SwitchJump`（枚举值）

```cpp
SwitchJump
```

常量 case 跳转表分派（A 为 chunk.SwitchTables 的下标）。

- 说明：所有 case 都是编译期常量时，用一次表查找替代顺序比较链； 目标 IP 存在表里，压缩指令时必须一并重映射。
#### `JumpIfIndexBeyondLength`（枚举值）

```cpp
JumpIfIndexBeyondLength
```

for...of 循环边界检查（A 为退出跳转目标，B 高 16 位为索引槽、低 16 位为数组槽）。

- 说明：把 `GetLocal index; GetLocal array; GetField length; Less; JumpIfFalse` 五连合成一条；仍然**每轮读取 length**，因此循环体内修改数组时 语义不变，只是少 4 次 dispatch 与 4 次栈操作。
#### `GetField`（枚举值）

```cpp
GetField
```

读属性（A 为名字常量下标）。

#### `GetFieldKeep`（枚举值）

```cpp
GetFieldKeep
```

读属性但保留 target（复合赋值写回时还要用）。

#### `SetField`（枚举值）

```cpp
SetField
```

写属性（A 为名字常量下标，栈为 target,value）。

#### `SetFieldDiscard`（枚举值）

```cpp
SetFieldDiscard
```

写属性并丢弃赋值结果（语句级 `o.x = v`）。

#### `GetIndex`（枚举值）

```cpp
GetIndex
```

读下标（栈为 target,index）。

#### `GetIndexKeep`（枚举值）

```cpp
GetIndexKeep
```

读下标但保留 target 与 index（复合赋值写回时还要用）。

#### `GetIndexLocalLocal`（枚举值）

```cpp
GetIndexLocalLocal
```

局部槽下标取值：dst = array[index]。

- 说明：A 为目标槽，B 高 16 位为数组槽、低 16 位为索引槽。由优化器把 `GetLocal array; GetLocal index; GetIndex; SetLocalDiscard dst` 四连 融合而来：直接读写局部窗口，不经过操作数栈。for...of 的每轮取值 因此少 3 次 dispatch 与 3 次栈操作；取值语义完全复用 runtime.GetIndex。
#### `SetIndex`（枚举值）

```cpp
SetIndex
```

写下标（栈为 target,index,value）。

#### `SetIndexDiscard`（枚举值）

```cpp
SetIndexDiscard
```

写下标并丢弃赋值结果（语句级 `a[i] = v`）。

#### `DeleteField`（枚举值）

```cpp
DeleteField
```

删除属性（A 为名字常量下标，栈为 target，结果压入布尔）。

#### `DeleteIndex`（枚举值）

```cpp
DeleteIndex
```

删除下标（栈为 target,index，结果压入布尔；数组置为 undefined）。

#### `HasProperty`（枚举值）

```cpp
HasProperty
```

属性存在判定（栈为 target,key，结果压入布尔）。

#### `Add`（枚举值）

```cpp
Add
```

加法 / 字符串连接。

#### `Sub`（枚举值）

```cpp
Sub
```

减法。

#### `Mul`（枚举值）

```cpp
Mul
```

乘法。

#### `Div`（枚举值）

```cpp
Div
```

除法。

#### `Mod`（枚举值）

```cpp
Mod
```

取余。

#### `FloorDiv`（枚举值）

```cpp
FloorDiv
```

Lua 向下取整除法。

#### `Pow`（枚举值）

```cpp
Pow
```

幂运算（右操作数为指数）。

#### `BitAnd`（枚举值）

```cpp
BitAnd
```

按位与（两侧先按 ToInt32 截断）。

#### `BitOr`（枚举值）

```cpp
BitOr
```

按位或。

#### `BitXor`（枚举值）

```cpp
BitXor
```

按位异或。

#### `ShiftLeft`（枚举值）

```cpp
ShiftLeft
```

左移（移位量按 32 取模）。

#### `ShiftRight`（枚举值）

```cpp
ShiftRight
```

算术右移（保留符号位）。

#### `ShiftRightUnsigned`（枚举值）

```cpp
ShiftRightUnsigned
```

无符号右移（按 ToUint32 处理左侧）。

#### `BitNot`（枚举值）

```cpp
BitNot
```

按位取反（ToInt32 后 ~）。

#### `Neg`（枚举值）

```cpp
Neg
```

数值取负。

#### `Not`（枚举值）

```cpp
Not
```

逻辑非。

#### `Concat`（枚举值）

```cpp
Concat
```

字符串连接（Lua 的 ..）。

#### `Length`（枚举值）

```cpp
Length
```

取长度（Lua 的 # / JS 的 length）。

#### `Typeof`（枚举值）

```cpp
Typeof
```

typeof。

#### `Equal`（枚举值）

```cpp
Equal
```

宽松相等（==）。

#### `NotEqual`（枚举值）

```cpp
NotEqual
```

宽松不等（!=）。

#### `StrictEqual`（枚举值）

```cpp
StrictEqual
```

严格相等（=== / Lua ==）。

#### `StrictNotEqual`（枚举值）

```cpp
StrictNotEqual
```

严格不等（!== / Lua ~=）。

#### `Less`（枚举值）

```cpp
Less
```

小于。

#### `LessEqual`（枚举值）

```cpp
LessEqual
```

小于等于。

#### `Greater`（枚举值）

```cpp
Greater
```

大于。

#### `GreaterEqual`（枚举值）

```cpp
GreaterEqual
```

大于等于。

#### `Jump`（枚举值）

```cpp
Jump
```

无条件跳转（A 为目标指令下标）。

#### `JumpIfFalse`（枚举值）

```cpp
JumpIfFalse
```

弹栈判假则跳转。

#### `JumpIfFalseKeep`（枚举值）

```cpp
JumpIfFalseKeep
```

保栈判假则跳转（&& 短路用）。

#### `JumpIfTrueKeep`（枚举值）

```cpp
JumpIfTrueKeep
```

保栈判真则跳转（|| 短路用）。

#### `JumpIfNotNullishKeep`（枚举值）

```cpp
JumpIfNotNullishKeep
```

栈顶非 null / undefined 时跳转并保留值（?? 与 ?. 用）。

#### `MakeArray`（枚举值）

```cpp
MakeArray
```

构造数组（A 为元素个数）。

#### `MakeObject`（枚举值）

```cpp
MakeObject
```

构造对象（A 为键值对个数，栈上按 key,value 排列）。

#### `MakeObjectNamed`（枚举值）

```cpp
MakeObjectNamed
```

构造具名对象（A 为键值对个数，B 为名字 ID 表在常量池的下标）。

- 说明：对象字面量 `{a: 1, b: 2}` 的键在编译期就已知，因此可以把键驻留成 名字 ID 一并放进常量池（每个 ID 用一个数值常量承载），运行时按 整数比较建字段，既不用构造临时 String 键，也不用做字符串比较。 键 ID 在栈上的布局是 value0, value1, ...（不再压 key）。
#### `MakeFunction`（枚举值）

```cpp
MakeFunction
```

按 chunk 下标注册并压入函数值（A 为下标）。

#### `Call`（枚举值）

```cpp
Call
```

调用（A 为实参个数）。

#### `CallMethod`（枚举值）

```cpp
CallMethod
```

方法调用（A 为显式实参个数）。 栈布局为 receiver, callee, arg0..argN-1；执行时把 receiver 插到 实参列表首位后按 Call(A+1) 调用，用于 Lua 的 obj:method(args)。

#### `Return`（枚举值）

```cpp
Return
```

返回当前帧。

#### `ObjectKeys`（枚举值）

```cpp
ObjectKeys
```

枚举键：弹出值，压入键名数组（对象字段名 / 数组下标文本）。

#### `Throw`（枚举值）

```cpp
Throw
```

抛出异常（弹出栈顶值）。

#### `PushHandler`（枚举值）

```cpp
PushHandler
```

压入异常处理器（A 为 catch 入口指令下标）。

#### `PopHandler`（枚举值）

```cpp
PopHandler
```

弹出最近压入的异常处理器。

#### `AddLocalConst`（枚举值）

```cpp
AddLocalConst
```

局部槽加常量：A 为槽号（同时是目标与左值），B 为常量下标。

- 说明：由优化器把 `GetLocal a; Constant c; Add; SetLocalDiscard a` 融合而来， 保留 Add 的字符串左值拼接语义；字符串缓冲唯一持有时原地追加。
#### `AddGlobalLocal`（枚举值）

```cpp
AddGlobalLocal
```

全局槽加局部槽：A 为全局槽（目标与左值），B 为局部槽号。

#### `AddGlobalGlobal`（枚举值）

```cpp
AddGlobalGlobal
```

全局槽加全局槽：A 为目标/左值全局槽，B 为右值全局槽。

#### `AddGlobalConst`（枚举值）

```cpp
AddGlobalConst
```

全局槽加常量：A 为全局槽（目标与左值），B 为常量下标。

#### `GetIndexLocalToGlobal`（枚举值）

```cpp
GetIndexLocalToGlobal
```

局部槽下标取值写入全局槽：A 为目标全局槽，B 高 16 位为数组槽、低 16 位为索引槽。

#### `ModLocalToLocal`（枚举值）

```cpp
ModLocalToLocal
```

局部槽取模后写入局部槽：A 为目标槽，B 为源槽，C 为常量下标。

#### `AddFieldGlobalConst`（枚举值）

```cpp
AddFieldGlobalConst
```

对象字段加常量写回：A 为对象所在全局槽，B 为字段名 ID，C 为常量下标。

#### `JumpIfLocalCompareFalse`（枚举值）

```cpp
JumpIfLocalCompareFalse
```

局部槽与常量比较为假时跳转：A 为跳转目标，B 为局部槽，C 为打包的常量下标与比较种类。

#### `JumpIfGlobalCompareFalse`（枚举值）

```cpp
JumpIfGlobalCompareFalse
```

全局槽与常量比较为假时跳转：A 为跳转目标，B 为全局槽，C 为打包的常量下标与比较种类。

#### `JumpIfCompareFalse`（枚举值）

```cpp
JumpIfCompareFalse
```

栈顶两个值比较为假时跳转：A 为跳转目标，B 为比较操作码。

#### `IncLocalJump`（枚举值）

```cpp
IncLocalJump
```

局部槽自增后无条件跳转：A 为跳转目标，B 为局部槽，C 为增量。

#### `CalcLocalConst`（枚举值）

```cpp
CalcLocalConst
```

局部槽与常量算术运算并压入结果：A 为局部槽，B 为常量下标，C 为运算操作码。

#### `Dup2`（枚举值）

```cpp
Dup2
```

复制栈顶两个值：... x y → ... x y x y。

#### `AddIndexConst`（枚举值）

```cpp
AddIndexConst
```

下标元素加常量写回：栈为 target,index,value；A 为常量下标。

#### `AddLocalConstJump`（枚举值）

```cpp
AddLocalConstJump
```

局部槽加常量后无条件跳转：A 为跳转目标，B 为局部槽，C 为常量下标。

#### `AddGlobalConstJump`（枚举值）

```cpp
AddGlobalConstJump
```

全局槽加常量后无条件跳转：A 为跳转目标，B 为全局槽，C 为常量下标。

#### `CallGlobalZero`（枚举值）

```cpp
CallGlobalZero
```

零参全局函数调用并把结果写入全局槽：A 为被调全局槽，B 为目标全局槽。

#### `CallLocalZero`（枚举值）

```cpp
CallLocalZero
```

零参局部函数调用并把结果写入局部槽：A 为被调局部槽，B 为目标局部槽（调用者窗口）。

#### `CalcLocalLocal`（枚举值）

```cpp
CalcLocalLocal
```

两局部槽算术并压入结果：A 为左槽，B 为右槽，C 为运算操作码。

#### `LocalBinaryStore`（枚举值）

```cpp
LocalBinaryStore
```

算术结果写入局部槽：A 为局部槽，B 为运算操作码；栈顶两值出栈。

#### `GlobalBinaryStore`（枚举值）

```cpp
GlobalBinaryStore
```

算术结果写入全局槽：A 为全局槽，B 为运算操作码；栈顶两值出栈。

#### `IndexUpdateAdd`（枚举值）

```cpp
IndexUpdateAdd
```

复合下标更新：栈为 t1,i1,t2,i2；A 为常量下标；t1[i1] = t2[i2] + const。

#### `Halt`（枚举值）

```cpp
Halt
```

停机。

#### `Instruction`（类型）

```cpp
struct Instruction final {
```

一条定长指令。

#### `Instruction::Op`（字段）

```cpp
OpCode Op = OpCode::Halt
```

操作码。

#### `Instruction::A`（字段）

```cpp
Int32 A
```

主操作数（常量下标 / 跳转目标 / 槽号 / 个数）。

#### `Instruction::B`（字段）

```cpp
Int32 B
```

备用操作数。

#### `Instruction::C`（字段）

```cpp
Int32 C
```

第三操作数（融合指令的常量下标 / 比较种类 / 增量等）。

#### `ScriptSwitchTable`（类型）

```cpp
struct ScriptSwitchTable final {
```

常量 case 的跳转表。

#### `ScriptSwitchTable::SubjectSlot`（字段）

```cpp
UInt32 SubjectSlot
```

判别值所在的局部槽。

#### `ScriptSwitchTable::Keys`（字段）

```cpp
std::vector<ScriptValue> Keys
```

case 常量（与 Targets 一一对应）。

#### `ScriptSwitchTable::Targets`（字段）

```cpp
std::vector<Int32> Targets
```

命中后跳转的指令下标。

#### `ScriptSwitchTable::DefaultTarget`（字段）

```cpp
Int32 DefaultTarget = -1
```

无命中时的跳转目标。

#### `ScriptSwitchTable::SortedByNumber`（字段）

```cpp
bool SortedByNumber = false
```

Keys 是否全为数值且已按升序排序（可用二分查找）。

#### `ScriptChunk`（类型）

```cpp
struct ScriptChunk final {
```

一段字节码（顶层脚本或一个函数体）。

#### `ScriptChunk::Name`（字段）

```cpp
String Name
```

名字（顶层为 <main>）。

#### `ScriptChunk::Constants`（字段）

```cpp
Collections::List<ScriptValue> Constants
```

常量池。

#### `ScriptChunk::Code`（字段）

```cpp
Collections::List<Instruction> Code
```

指令流。

#### `ScriptChunk::ParameterCount`（字段）

```cpp
UInt32 ParameterCount
```

形参个数。

#### `ScriptChunk::LocalCount`（字段）

```cpp
UInt32 LocalCount
```

局部槽总数。

#### `ScriptChunk::CaptureCount`（字段）

```cpp
UInt32 CaptureCount
```

闭包环境中捕获变量的数量。

#### `ScriptChunk::LocalEnvironmentCount`（字段）

```cpp
UInt32 LocalEnvironmentCount
```

字段 `LocalEnvironmentCount`：保存所属类型的状态。

#### `ScriptChunk::LocalCaptureSlots`（字段）

```cpp
std::vector<Int32> LocalCaptureSlots
```

被闭包捕获的局部槽到环境槽的映射，-1 表示未提升。

#### `ScriptChunk::ObjectKeys`（字段）

```cpp
std::vector<UInt32> ObjectKeys
```

对象字面量的键 ID 表集合。

- 说明：每个对象字面量占一段连续的 ID，`MakeObjectNamed` 的 B 操作数是 段起点。键在编译期就确定，运行时不构造字符串也不做名字比较。
#### `ScriptChunk::Captures`（字段）

```cpp
std::vector<ScriptCapture> Captures
```

字段 `Captures`：保存所属类型的状态。

#### `ScriptChunk::SwitchTables`（字段）

```cpp
std::vector<ScriptSwitchTable> SwitchTables
```

switch 跳转表（下标由 SwitchJump 的 A 引用）。

#### `ScriptDiagnostic`（类型）

```cpp
struct ScriptDiagnostic final {
```

编译 / 运行诊断。

#### `ScriptDiagnostic::Line`（字段）

```cpp
Int32 Line = 1
```

行号（1 基）。

#### `ScriptDiagnostic::Column`（字段）

```cpp
Int32 Column = 1
```

列号（1 基）。

#### `ScriptDiagnostic::Message`（字段）

```cpp
String Message
```

消息。

#### `ScriptModule`（类型）

```cpp
struct ScriptModule final {
```

编译产物：可缓存、可重复执行。

#### `ScriptModule::Chunks`（字段）

```cpp
Collections::List<ScriptChunk> Chunks
```

字节码块（下标 0 为顶层）。

#### `ScriptModule::Success`（字段）

```cpp
bool Success = false
```

是否编译成功。

#### `ScriptModule::LuaSemantics`（字段）

```cpp
bool LuaSemantics = false
```

是否使用 Lua 运行时语义（真值、取模、整除）。

#### `ScriptModule::Diagnostics`（字段）

```cpp
Collections::List<ScriptDiagnostic> Diagnostics
```

诊断列表。

#### `ScriptModule::Names`（字段）

```cpp
ScriptNameTable Names
```

模块级名字驻留表（指令里的名字 ID 指向这里）。

#### `ChunkBuilder`（类型）

```cpp
class ChunkBuilder final {
```

Chunk 构造器：常量池、跳转回填、局部变量作用域。

#### `ChunkBuilder::ChunkBuilder`（方法）

```cpp
explicit ChunkBuilder(ScriptChunk& target, ScriptNameTable* moduleNames) : chunk(target), names(moduleNames)
```

绑定到目标 chunk。

- 参数 `target`：目标字节码块。
#### `ChunkBuilder::Chunk`（方法）

```cpp
ScriptChunk& Chunk() const noexcept
```

目标 chunk。

- 返回：字节码块引用。
#### `ChunkBuilder::Emit`（方法）

```cpp
SizeType Emit(OpCode op, Int32 a = 0, Int32 b = 0)
```

追加一条指令。

- 参数 `op`：操作码。
- 参数 `a`：主操作数。
- 参数 `b`：备用操作数。
- 返回：指令下标。
#### `ChunkBuilder::AddConstant`（方法）

```cpp
Int32 AddConstant(const ScriptValue& value)
```

加入常量（相同类型与值复用已有下标）。

- 参数 `value`：常量值。
- 返回：常量下标。
- 说明：去重有两个作用：常量池不会因为同一个字面量反复出现而膨胀； 更重要的是让「相同的常量」在字节码里具有相同操作数，优化器才能 判定两段子序列完全一致（例如 `a[i % 4] = a[i % 4] + 1` 里的两处 i%4）。 数组 / 对象 / 函数常量带句柄，不参与去重。
#### `ChunkBuilder::SameConstant`（方法）

```cpp
static bool SameConstant(const ScriptValue& left, const ScriptValue& right) noexcept
```

两个常量是否可视为同一项。

- 参数 `left`：左常量。
- 参数 `right`：右常量。
- 返回：类型与值都相同时 true。
#### `ChunkBuilder::AddName`（方法）

```cpp
Int32 AddName(const std::string& name)
```

加入名字字符串常量。

- 参数 `name`：名字。
- 返回：常量下标。
#### `ChunkBuilder::InternName`（方法）

```cpp
UInt32 InternName(const std::string& name)
```

把名字驻留成 ID（供对象字面量的键使用）。

- 参数 `name`：键名。
- 返回：名字 ID。
#### `ChunkBuilder::AppendObjectKeys`（方法）

```cpp
Int32 AppendObjectKeys(const std::vector<UInt32>& keys)
```

把一组键 ID 追加到 chunk 的键表，返回起始下标。

- 参数 `keys`：键 ID 列表。
- 返回：起始下标；空列表返回 0。
#### `ChunkBuilder::Offset`（方法）

```cpp
Int32 Offset() const noexcept
```

当前指令数（回填目标用）。

- 返回：下一条指令的下标。
#### `ChunkBuilder::EmitJump`（方法）

```cpp
Int32 EmitJump(OpCode op)
```

发射占位跳转指令。

- 参数 `op`：跳转操作码。
- 返回：待回填的指令下标。
#### `ChunkBuilder::Patch`（方法）

```cpp
void Patch(Int32 instruction, Int32 target = -1)
```

回填跳转目标。

- 参数 `instruction`：占位指令下标。
- 参数 `target`：目标指令下标，默认当前位置。
#### `ChunkBuilder::ScopeDepth`（方法）

```cpp
SizeType ScopeDepth() const noexcept
```

进入作用域。

#### `ChunkBuilder::BeginScope`（方法）

```cpp
void BeginScope()
```

函数 `BeginScope`：按参数完成对应操作。

- 返回：操作结果。
#### `ChunkBuilder::EndScope`（方法）

```cpp
void EndScope()
```

退出作用域（槽不复用，保证调试期下标稳定）。

#### `ChunkBuilder::DeclareLocal`（方法）

```cpp
Int32 DeclareLocal(const std::string& name)
```

声明局部变量。

- 参数 `name`：变量名。
- 返回：局部槽号。
#### `ChunkBuilder::ResolveLocal`（方法）

```cpp
Int32 ResolveLocal(const std::string& name) const noexcept
```

解析局部变量。

- 参数 `name`：变量名。
- 返回：局部槽号；未声明返回 -1。
#### `ChunkBuilder::ReserveLocals`（方法）

```cpp
void ReserveLocals(UInt32 count)
```

预留局部槽（函数参数）。

- 参数 `count`：槽数。
#### `ChunkBuilder::ApproxLog2`（方法）

```cpp
static double ApproxLog2(double x) noexcept
```

以 2 为底的对数近似（位提取 + 3 项 atanh 级数，相对误差约 1e-6）。

- 参数 `x`：正实数。
- 返回：log2(x)；x 非正返回 -1e300。
#### `ChunkBuilder::ApproxExp2`（方法）

```cpp
static double ApproxExp2(double x) noexcept
```

2 的 x 次幂近似（就近指数归约 + 3 阶多项式，相对误差约 1e-5）。

- 参数 `x`：指数。
- 返回：2^x；溢出返回极大值，下溢返回 0。
#### `ChunkBuilder::ApproxInvSqrt`（方法）

```cpp
static double ApproxInvSqrt(double x) noexcept
```

魔数初值 + 一次牛顿迭代的倒数平方根近似（相对误差约 1e-3）。

- 参数 `x`：正实数。
- 返回：1/sqrt(x)；x 非正返回 0。
#### `ChunkBuilder::ApproxSqrt`（方法）

```cpp
static double ApproxSqrt(double x) noexcept
```

基于倒数平方根的平方根近似（相对误差约 2e-3）。

- 参数 `x`：非负数。
- 返回：sqrt(x)；x 非正返回 0。
#### `ChunkBuilder::ApproxHypot`（方法）

```cpp
static double ApproxHypot(double a, double b) noexcept
```

无开方的二维欧氏范数近似（较大分量乘二次多项式，误差约 2%）。

- 参数 `a`：第一分量。
- 参数 `b`：第二分量。
- 返回：近似 sqrt(a*a + b*b)。
#### `ShareChunk`（方法）

```cpp
inline Memory::SharedPointer<const ScriptChunk> ShareChunk( const ScriptChunk& body)
```

把函数体 chunk 包成共享所有权（供 FunctionInfo::Body 使用）。

- 参数 `body`：函数体。
- 返回：共享指针；拷贝一次 chunk，之后多次调用共享同一份。
## ASL/Scripting/BytecodeDiff.h

#### `BytecodeDiff`（类型）

```cpp
class BytecodeDiff final {
```

两个字节码模块的结构差异比较器。

#### `BytecodeDiff::OpcodeChange`（类型）

```cpp
struct OpcodeChange final {
```

单个操作码的数量变化。

#### `BytecodeDiff::OpcodeChange::Name`（字段）

```cpp
String Name
```

操作码名称。

#### `BytecodeDiff::OpcodeChange::Left`（字段）

```cpp
Int64 Left
```

左侧模块出现次数。

#### `BytecodeDiff::OpcodeChange::Right`（字段）

```cpp
Int64 Right
```

右侧模块出现次数。

#### `BytecodeDiff::OpcodeChange::Delta`（字段）

```cpp
Int64 Delta
```

右侧减左侧的差值。

#### `BytecodeDiff::ChunkDiff`（类型）

```cpp
struct ChunkDiff final {
```

单个字节码块的差异摘要。

#### `BytecodeDiff::ChunkDiff::Index`（字段）

```cpp
SizeType Index
```

块下标。

#### `BytecodeDiff::ChunkDiff::Name`（字段）

```cpp
String Name
```

块名称（优先取右侧，缺失时取左侧）。

#### `BytecodeDiff::ChunkDiff::SameCode`（字段）

```cpp
bool SameCode = true
```

指令序列（操作码 + 两个操作数）是否完全一致。

#### `BytecodeDiff::ChunkDiff::SameConstants`（字段）

```cpp
bool SameConstants = true
```

常量池内容与数量是否一致。

#### `BytecodeDiff::ChunkDiff::LeftInstructions`（字段）

```cpp
SizeType LeftInstructions
```

左侧指令数。

#### `BytecodeDiff::ChunkDiff::RightInstructions`（字段）

```cpp
SizeType RightInstructions
```

右侧指令数。

#### `BytecodeDiff::ChunkDiff::LeftConstants`（字段）

```cpp
SizeType LeftConstants
```

左侧常量数。

#### `BytecodeDiff::ChunkDiff::RightConstants`（字段）

```cpp
SizeType RightConstants
```

右侧常量数。

#### `BytecodeDiff::DiffResult`（类型）

```cpp
struct DiffResult final {
```

两个模块的比较结果。

#### `BytecodeDiff::DiffResult::SameSuccess`（字段）

```cpp
bool SameSuccess = true
```

成功标志是否一致。

#### `BytecodeDiff::DiffResult::SameLuaSemantics`（字段）

```cpp
bool SameLuaSemantics = true
```

Lua 语义标志是否一致。

#### `BytecodeDiff::DiffResult::SameChunkCount`（字段）

```cpp
bool SameChunkCount = true
```

块数量是否一致。

#### `BytecodeDiff::DiffResult::LeftChunks`（字段）

```cpp
SizeType LeftChunks
```

左侧块数。

#### `BytecodeDiff::DiffResult::RightChunks`（字段）

```cpp
SizeType RightChunks
```

右侧块数。

#### `BytecodeDiff::DiffResult::LeftInstructions`（字段）

```cpp
SizeType LeftInstructions
```

左侧指令总数。

#### `BytecodeDiff::DiffResult::RightInstructions`（字段）

```cpp
SizeType RightInstructions
```

右侧指令总数。

#### `BytecodeDiff::DiffResult::LeftConstants`（字段）

```cpp
SizeType LeftConstants
```

左侧常量总数。

#### `BytecodeDiff::DiffResult::RightConstants`（字段）

```cpp
SizeType RightConstants
```

右侧常量总数。

#### `BytecodeDiff::DiffResult::LeftNames`（字段）

```cpp
SizeType LeftNames
```

左侧名字表条目数。

#### `BytecodeDiff::DiffResult::RightNames`（字段）

```cpp
SizeType RightNames
```

右侧名字表条目数。

#### `BytecodeDiff::DiffResult::OpcodeChanges`（字段）

```cpp
Collections::List<OpcodeChange> OpcodeChanges
```

非零增量的操作码统计（按 OpCode 枚举顺序）。

#### `BytecodeDiff::DiffResult::ChunkChanges`（字段）

```cpp
Collections::List<ChunkDiff> ChunkChanges
```

存在差异的公共块（代码或常量不同）。

#### `BytecodeDiff::DiffResult::Identical`（方法）

```cpp
bool Identical() const noexcept
```

两个模块是否在比较维度上完全一致。

- 返回：所有标志与差异列表均一致时返回 true。
#### `BytecodeDiff::Compare`（方法）

```cpp
static DiffResult Compare(const ScriptModule& left, const ScriptModule& right)
```

比较两个脚本模块。

- 参数 `left`：左侧模块（基线）。
- 参数 `right`：右侧模块（对比对象）。
- 返回：差异结果。
#### `BytecodeDiff::Format`（方法）

```cpp
static String Format(const DiffResult& result)
```

把比较结果格式化为多行文本。

- 参数 `result`：比较结果。
- 返回：摘要与差异清单。
#### `BytecodeDiff::Crc32Bitwise`（方法）

```cpp
static UInt32 Crc32Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-32（反射多项式 0xEDB88320，无查表内存）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-32 校验值。
#### `BytecodeDiff::Crc16Bitwise`（方法）

```cpp
static UInt16 Crc16Bitwise(const UInt8* data, SizeType length) noexcept
```

逐位 CRC-16/IBM（反射多项式 0xA001）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：CRC-16 校验值。
#### `BytecodeDiff::Adler32Lite`（方法）

```cpp
static UInt32 Adler32Lite(const UInt8* data, SizeType length) noexcept
```

Adler-32 滚动校验（模 65521）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Adler-32 校验值。
#### `BytecodeDiff::Fletcher16Lite`（方法）

```cpp
static UInt16 Fletcher16Lite(const UInt8* data, SizeType length) noexcept
```

Fletcher-16 校验（模 255）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：Fletcher-16 校验值。
#### `BytecodeDiff::Xor8Lite`（方法）

```cpp
static UInt8 Xor8Lite(const UInt8* data, SizeType length) noexcept
```

8 位异或折叠校验（极简完整性检测）。

- 参数 `data`：输入字节。
- 参数 `length`：字节数。
- 返回：异或校验字节。
## ASL/Scripting/BytecodeMetrics.h

#### `BytecodeMetricsReport`（类型）

```cpp
struct BytecodeMetricsReport final {
```

字节码度量结果。

#### `BytecodeMetricsReport::InstructionCount`（字段）

```cpp
SizeType InstructionCount
```

指令总数。

#### `BytecodeMetricsReport::BasicBlockCount`（字段）

```cpp
SizeType BasicBlockCount
```

基本块数（入口数）。

#### `BytecodeMetricsReport::BranchCount`（字段）

```cpp
SizeType BranchCount
```

分支指令数（含 switch 分派）。

#### `BytecodeMetricsReport::BackEdgeCount`（字段）

```cpp
SizeType BackEdgeCount
```

带回边的分支指令数。

#### `BytecodeMetricsReport::UnreachableCount`（字段）

```cpp
SizeType UnreachableCount
```

不可达指令数。

#### `BytecodeMetricsReport::Histogram`（字段）

```cpp
UInt32 Histogram[256] = {}
```

按操作码统计的指令数（下标为 OpCode 值）。

#### `BytecodeMetrics`（类型）

```cpp
class BytecodeMetrics final {
```

字节码静态度量器。

#### `BytecodeMetrics::BytecodeMetrics`（方法）

```cpp
BytecodeMetrics()
```

构造 `BytecodeMetrics`：按参数初始化实例。

#### `BytecodeMetrics::IsJump`（方法）

```cpp
static bool IsJump(OpCode op) noexcept
```

是否为带 A 目标的条件/无条件跳转。

#### `BytecodeMetrics::IsUnconditionalJump`（方法）

```cpp
static bool IsUnconditionalJump(OpCode op) noexcept
```

是否为不落空的无条件跳转。

#### `BytecodeMetrics::Analyze`（方法）

```cpp
static bool Analyze(const ScriptChunk& chunk, BytecodeMetricsReport& report)
```

分析一个字节码块。

- 参数 `chunk`：字节码块。
- 参数 `report`：输出度量。
- 返回：结构合法返回 true。
#### `BytecodeMetrics::Analyze`（方法）

```cpp
static bool Analyze(const ScriptModule& module, BytecodeMetricsReport& report)
```

分析整个模块并把各 chunk 的度量累加到一份报告。

- 参数 `module`：编译产物。
- 参数 `report`：输出度量。
- 返回：至少一个 chunk 且全部结构合法返回 true。
#### `BytecodeMetrics::Count`（方法）

```cpp
static UInt32 Count(const BytecodeMetricsReport& report, OpCode op) noexcept
```

某操作码在直方图中的出现次数。

- 参数 `report`：度量报告。
- 参数 `op`：操作码。
- 返回：出现次数。
#### `BytecodeMetrics::Hottest`（方法）

```cpp
static OpCode Hottest(const BytecodeMetricsReport& report) noexcept
```

出现次数最多的操作码（并列取枚举值较小者）。

- 参数 `report`：度量报告。
- 返回：最常见的操作码；直方图为空时返回 Halt。
#### `BytecodeMetrics::Quantize4`（方法）

```cpp
static UInt8 Quantize4(UInt8 value) noexcept
```

将 8 位通道量化到 16 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `BytecodeMetrics::Quantize5`（方法）

```cpp
static UInt8 Quantize5(UInt8 value) noexcept
```

将 8 位通道量化到 32 级近似色阶（损失色深）。

- 参数 `value`：输入通道值。
- 返回：量化后的通道值。
#### `BytecodeMetrics::ApproxSrgbLuma`（方法）

```cpp
static UInt8 ApproxSrgbLuma(UInt8 red, UInt8 green, UInt8 blue) noexcept
```

定点近似感知亮度（77R + 150G + 29B 右移 8 位）。

- 参数 `red`：红通道。
- 参数 `green`：绿通道。
- 参数 `blue`：蓝通道。
- 返回：近似亮度（0 到 255）。
#### `BytecodeMetrics::BlendHalf`（方法）

```cpp
static UInt16 BlendHalf(UInt16 left, UInt16 right) noexcept
```

无溢出取平均（适合 16 位通道或深度值）。

- 参数 `left`：左侧值。
- 参数 `right`：右侧值。
- 返回：平均值。
#### `BytecodeMetrics::ApproxDecibel`（方法）

```cpp
static double ApproxDecibel(double ratio) noexcept
```

基于 2 的对数近似分贝值（20*log10(ratio)，约 1e-3 误差）。

- 参数 `ratio`：正幅值比。
- 返回：近似分贝值；非正数返回 -300。
## ASL/Scripting/BytecodePerfKernels.h

#### `BytecodePerfKernels`（类型）

```cpp
class BytecodePerfKernels final {
```

字节码扫描与操作数内核。

#### `BytecodePerfKernels::BytecodePerfKernels`（方法）

```cpp
BytecodePerfKernels()
```

静态类，禁止实例化。

#### `BytecodePerfKernels::BytecodePerfKernelsFindFirstInSet`（方法）

```cpp
static SizeType BytecodePerfKernelsFindFirstInSet(const UInt8* data, SizeType length, const UInt8* candidates, SizeType count) noexcept
```

在字节流中定位首个属于候选集合的位置（AVX2 双半字节查表 / SSE2 多候选 / 位图兜底）。

- 参数 `data`：输入字节缓冲区。
- 参数 `length`：缓冲区长度。
- 参数 `candidates`：候选字节集合。
- 参数 `count`：候选个数。
- 返回：首个命中下标；未命中返回 length。
#### `BytecodePerfKernels::BytecodePerfKernelsHash64`（方法）

```cpp
static UInt64 BytecodePerfKernelsHash64(const UInt8* data, SizeType length, UInt64 seed) noexcept
```

64 位块哈希（AVX2 4 路 64 位混合 + 88 位雪崩尾部，对比逐字节 FNV-1a）。

- 参数 `data`：输入字节序列。
- 参数 `length`：字节个数。
- 参数 `seed`：初始种子。
- 返回：64 位哈希值。
#### `BytecodePerfKernels::BytecodePerfKernelsTrailingZeros64`（方法）

```cpp
static int BytecodePerfKernelsTrailingZeros64(UInt64 value) noexcept
```

64 位尾部零计数（De Bruijn 乘法查表，O(1) 无循环）。

- 参数 `value`：输入 64 位字。
- 返回：尾部连续零位个数；输入 0 返回 64。
## ASL/Scripting/BytecodeVerifier.h

#### `BytecodeVerifier`（类型）

```cpp
class BytecodeVerifier final {
```

类型 `BytecodeVerifier`：职责与用法见下列公开成员。

#### `BytecodeVerifier::BytecodeVerifier`（方法）

```cpp
BytecodeVerifier()
```

构造 `BytecodeVerifier`：按参数初始化实例。

#### `BytecodeVerifier::Verify`（方法）

```cpp
static bool Verify(const ScriptModule& module, std::string& error)
```

函数 `Verify`：按参数完成对应操作。

- 参数 `module`：输入参数 `module`。
- 参数 `error`：输入参数 `error`。
- 返回：操作结果。
#### `BytecodeVerifier::SwrBroadcastByte`（方法）

```cpp
static UInt64 SwrBroadcastByte(UInt8 value) noexcept
```

把单字节广播到 64 位字（SWAR 乘法，无循环）。

- 参数 `value`：源字节。
- 返回：8 个相同字节组成的 64 位字。
#### `BytecodeVerifier::SwrPopCount`（方法）

```cpp
static SizeType SwrPopCount(UInt64 value) noexcept
```

SWAR 并行位计数（无 popcnt 指令依赖，可移植）。

- 参数 `value`：输入 64 位字。
- 返回：置位个数（0 到 64）。
#### `BytecodeVerifier::SwrTrailingZeros`（方法）

```cpp
static SizeType SwrTrailingZeros(UInt64 value) noexcept
```

统计最低位连续零的个数；输入为 0 时返回 64。

- 参数 `value`：输入 64 位字。
- 返回：尾部零位个数。
#### `BytecodeVerifier::SwrSwapBytes`（方法）

```cpp
static UInt64 SwrSwapBytes(UInt64 value) noexcept
```

SWAR 三阶段字节序反转（无内置 bswap 依赖）。

- 参数 `value`：输入 64 位字。
- 返回：字节序反转后的字。
#### `BytecodeVerifier::SwrMaskLowBits`（方法）

```cpp
static UInt64 SwrMaskLowBits(UInt32 bits) noexcept
```

无分支生成低 bits 位全 1 掩码（bits 不小于 64 时返回全 1）。

- 参数 `bits`：掩码位数。
- 返回：低位连续置位掩码。
## ASL/Scripting/BytecodeWord.h

#### `BytecodeWord`（类型）

```cpp
class BytecodeWord final {
```

字节码指令字编解码工具。

#### `BytecodeWord::BytecodeWord`（方法）

```cpp
BytecodeWord()
```

静态类，禁止实例化。

#### `BytecodeWord::IsValidOperand`（方法）

```cpp
static bool IsValidOperand(UInt32 operand) noexcept
```

判断操作数是否在 24 位范围内。

- 参数 `operand`：操作数。
- 返回：合法返回 true。
#### `BytecodeWord::Encode`（方法）

```cpp
static bool Encode(UInt8 opcode, UInt32 operand, UInt32& word) noexcept
```

把操作码与操作数打包为 32 位指令字。

- 参数 `opcode`：8 位操作码。
- 参数 `operand`：24 位操作数。
- 参数 `word`：输出指令字。
- 返回：操作数合法返回 true。
#### `BytecodeWord::Opcode`（方法）

```cpp
static UInt8 Opcode(UInt32 word) noexcept
```

提取指令字中的操作码。

- 参数 `word`：指令字。
- 返回：操作码。
#### `BytecodeWord::Operand`（方法）

```cpp
static UInt32 Operand(UInt32 word) noexcept
```

提取指令字中的操作数。

- 参数 `word`：指令字。
- 返回：24 位操作数。
#### `BytecodeWord::SetOperand`（方法）

```cpp
static bool SetOperand(UInt32 word, UInt32 operand, UInt32& output) noexcept
```

替换指令字中的操作数，保留操作码。

- 参数 `word`：原指令字。
- 参数 `operand`：新操作数。
- 参数 `output`：输出指令字。
- 返回：操作数合法返回 true。
## ASL/Scripting/ChunkCompactor.h

#### `ChunkCompactionReport`（类型）

```cpp
struct ChunkCompactionReport final {
```

单次压缩报告。

#### `ChunkCompactionReport::Before`（字段）

```cpp
SizeType Before
```

压缩前指令数。

#### `ChunkCompactionReport::After`（字段）

```cpp
SizeType After
```

压缩后指令数。

#### `ChunkCompactionReport::Removed`（字段）

```cpp
SizeType Removed
```

移除的不可达指令数。

#### `ChunkCompactor`（类型）

```cpp
class ChunkCompactor final {
```

字节码压缩器。

#### `ChunkCompactor::ChunkCompactor`（方法）

```cpp
ChunkCompactor()
```

构造 `ChunkCompactor`：按参数初始化实例。

#### `ChunkCompactor::Compact`（方法）

```cpp
static bool Compact(ScriptChunk& chunk, ChunkCompactionReport& report)
```

压缩一个字节码块。

- 参数 `chunk`：目标字节码块。
- 参数 `report`：输出报告。
- 返回：结构合法返回 true；失败时 chunk 不被修改。
#### `ChunkCompactor::CompactModule`（方法）

```cpp
static bool CompactModule(ScriptModule& module, SizeType& removedTotal)
```

压缩模块内所有字节码块。

- 参数 `module`：编译产物。
- 参数 `removedTotal`：输出总移除数。
- 返回：全部 chunk 合法返回 true。
## ASL/Scripting/CronBridge.h

#### `ScriptCronBridge`（类型）

```cpp
class ScriptCronBridge final {
```

Cron → 脚本回调桥接器。

#### `ScriptCronBridge::ScriptCronBridge`（方法）

```cpp
explicit ScriptCronBridge(ScriptEventLoop& loop) : loop_(loop)
```

构造桥接器。

- 参数 `loop`：微任务入队目标（派发/错误统计复用它；回调经 loop 绑定的引擎派发）。
#### `ScriptCronBridge::ScriptCronBridge`（方法）

```cpp
ScriptCronBridge(const ScriptCronBridge&)
```

构造 `ScriptCronBridge`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ScriptCronBridge&`。
#### `ScriptCronBridge::operator`（方法）

```cpp
ScriptCronBridge& operator=(const ScriptCronBridge&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ScriptCronBridge&`。
- 返回：操作结果。
#### `ScriptCronBridge::AddJob`（方法）

```cpp
SizeType AddJob(StringView cronText, ScriptValue callback, const Time::DateTime& startFrom, StringView name = StringView())
```

注册定时规则。

- 参数 `cronText`：5 或 6 段 Cron 表达式（非法抛异常）。
- 参数 `callback`：到期时调用的脚本回调（必须可调用）。
- 参数 `startFrom`：游标起点：只触发**严格晚于**它的时刻。
- 参数 `name`：规则名（可为空）。
- 返回：规则编号（CancelJob / LastFiredAt 用）。
#### `ScriptCronBridge::CancelJob`（方法）

```cpp
bool CancelJob(SizeType index)
```

取消规则（不再产生新触发；编号保持不变）。

- 参数 `index`：AddJob 返回的编号。
- 返回：是否取消了活跃规则。
#### `ScriptCronBridge::JobCount`（方法）

```cpp
SizeType JobCount() const noexcept
```

活跃规则数。

#### `ScriptCronBridge::NameAt`（方法）

```cpp
const String& NameAt(SizeType index) const noexcept
```

规则名。

#### `ScriptCronBridge::LastFiredAt`（方法）

```cpp
const Time::DateTime& LastFiredAt(SizeType index) const noexcept
```

规则的游标时刻（最后实际触发；未触发过 = startFrom）。

#### `ScriptCronBridge::PumpUntil`（方法）

```cpp
SizeType PumpUntil(const Time::DateTime& now)
```

推进到 now：把每条规则 (LastFired, now] 内的全部到期时刻入队。

- 参数 `now`：当前时刻（含）。
- 返回：入队的微任务数量（即触发次数）。
- 说明：入队顺序 = 按 (触发时刻, 规则编号) 升序；入队后调用方用 ScriptEventLoop::Pump 实际派发（本方法只入队不派发，便于与其他 任务源合并推进）。单条规则单次调用最多补跑 1024 个时刻。
## ASL/Scripting/Disassembler.h

#### `ScriptModuleSummary`（类型）

```cpp
struct ScriptModuleSummary final {
```

编译产物的规模汇总。

#### `ScriptModuleSummary::ChunkCount`（字段）

```cpp
SizeType ChunkCount
```

字节码块数。

#### `ScriptModuleSummary::InstructionCount`（字段）

```cpp
SizeType InstructionCount
```

指令总数。

#### `ScriptModuleSummary::ConstantCount`（字段）

```cpp
SizeType ConstantCount
```

常量总数。

#### `ScriptModuleSummary::NameCount`（字段）

```cpp
SizeType NameCount
```

驻留名字数。

#### `ScriptModuleSummary::MaxLocalCount`（字段）

```cpp
SizeType MaxLocalCount
```

最大局部槽数。

#### `Disassembler`（类型）

```cpp
class Disassembler final {
```

字节码反汇编器与静态统计。

#### `Disassembler::Disassembler`（方法）

```cpp
Disassembler()
```

禁用实例化。

#### `Disassembler::OpName`（方法）

```cpp
static const char* OpName(OpCode op) noexcept
```

取操作码名字。

- 参数 `op`：操作码。
- 返回：名字。
#### `Disassembler::Histogram`（方法）

```cpp
static std::vector<UInt64> Histogram(const ScriptModule& module)
```

按操作码统计指令频次。

- 参数 `module`：编译产物。
- 返回：直方图，下标为 OpCode 枚举值。
#### `Disassembler::Summarize`（方法）

```cpp
static ScriptModuleSummary Summarize(const ScriptModule& module)
```

汇总模块规模。

- 参数 `module`：编译产物。
- 返回：汇总数字。
#### `Disassembler::Disassemble`（方法）

```cpp
static std::string Disassemble(const ScriptModule& module)
```

把模块反汇编成可读文本。

- 参数 `module`：编译产物。
- 返回：反汇编文本。
#### `Disassembler::SimdCountByte`（方法）

```cpp
static SizeType SimdCountByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

统计字节流中目标字节的个数（SSE2 psadbw 并行累加，标量收尾）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：命中字节数。
#### `Disassembler::SimdIndexOfByte`（方法）

```cpp
static SizeType SimdIndexOfByte(const UInt8* data, SizeType length, UInt8 target) noexcept
```

查找目标字节首次出现位置（SSE2 movemask + 尾零计数）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 参数 `target`：目标字节。
- 返回：首次下标；未找到返回 InvalidIndex。
#### `Disassembler::SimdCountEq`（方法）

```cpp
static SizeType SimdCountEq(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

统计两个字节数组相同位置相等的个数（SSE2 并行比较）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：相等位置的个数。
#### `Disassembler::SimdEqual`（方法）

```cpp
static bool SimdEqual(const UInt8* first, const UInt8* second, SizeType length) noexcept
```

字节数组逐位相等判定（SSE2 块比较 + 标量收尾）。

- 参数 `first`：左侧数组。
- 参数 `second`：右侧数组。
- 参数 `length`：字节数。
- 返回：全部相等返回 true。
#### `Disassembler::SimdXorFold`（方法）

```cpp
static UInt64 SimdXorFold(const UInt8* data, SizeType length) noexcept
```

按 8 字节字折叠异或（硬件友好的块状摘要，不用于密码学）。

- 参数 `data`：输入字节数组。
- 参数 `length`：字节数。
- 返回：折叠得到的 64 位摘要。
## ASL/Scripting/EventLoop.h

#### `ScriptEventLoop`（类型）

```cpp
class ScriptEventLoop final {
```

脚本事件循环：微任务（立即）与定时器（到期）两类任务源。

#### `ScriptEventLoop::ClockFunction`（别名）

```cpp
using ClockFunction = std::function<Float64()>
```

时钟函数：返回单调递增的秒数（测试可注入虚拟时钟）。

#### `ScriptEventLoop::ScriptEventLoop`（方法）

```cpp
explicit ScriptEventLoop(ScriptEngine& engine) : engine_(engine)
```

构造事件循环并绑定引擎。

- 参数 `engine`：回调经此引擎派发。
#### `ScriptEventLoop::ScriptEventLoop`（方法）

```cpp
ScriptEventLoop(const ScriptEventLoop&)
```

构造 `ScriptEventLoop`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const ScriptEventLoop&`。
#### `ScriptEventLoop::operator`（方法）

```cpp
ScriptEventLoop& operator=(const ScriptEventLoop&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ScriptEventLoop&`。
- 返回：操作结果。
#### `ScriptEventLoop::Engine`（方法）

```cpp
ScriptEngine& Engine() noexcept
```

回调派发所用引擎（Promise 等宿主设施借此创建 Native 回调）。

- 返回：引擎引用。
#### `ScriptEventLoop::SetClock`（方法）

```cpp
void SetClock(ClockFunction clock)
```

注入时钟（默认 steady_clock）。

- 参数 `clock`：时钟函数。
#### `ScriptEventLoop::NowSeconds`（方法）

```cpp
Float64 NowSeconds() const
```

当前时钟秒数。

#### `ScriptEventLoop::SetMaxWorkPerPump`（方法）

```cpp
void SetMaxWorkPerPump(SizeType maxTimers, SizeType maxMicrotasks)
```

设置每次 Pump 的工作上限。

- 参数 `maxTimers`：单次 Pump 派发的定时器上限（0 = 无上限）。
- 参数 `maxMicrotasks`：单次 Pump 清空的微任务上限（0 = 无上限）。
#### `ScriptEventLoop::SetTimeout`（方法）

```cpp
UInt64 SetTimeout(ScriptValue callback, Float64 delayMilliseconds, std::vector<ScriptValue> arguments = std::vector<ScriptValue>())
```

安排一次性回调（JS setTimeout 语义）。

- 参数 `callback`：可调用值。
- 参数 `delayMilliseconds`：延迟毫秒（负数按 0 处理，对齐 JS）。
- 参数 `arguments`：派发时传给回调的实参。
- 返回：定时器 id（可传给 CancelTimer）。
#### `ScriptEventLoop::SetInterval`（方法）

```cpp
UInt64 SetInterval(ScriptValue callback, Float64 intervalMilliseconds, std::vector<ScriptValue> arguments = std::vector<ScriptValue>())
```

安排周期回调（JS setInterval 语义）。

- 参数 `callback`：可调用值。
- 参数 `intervalMilliseconds`：间隔毫秒（必须为正）。
- 参数 `arguments`：派发时传给回调的实参。
- 返回：定时器 id。
#### `ScriptEventLoop::CancelTimer`（方法）

```cpp
bool CancelTimer(UInt64 timerId)
```

取消定时器（setTimeout/setInterval 通用）。

- 参数 `timerId`：SetTimeout/SetInterval 返回的 id。
- 返回：是否取消了活跃定时器。
#### `ScriptEventLoop::QueueMicrotask`（方法）

```cpp
void QueueMicrotask(ScriptValue callback, std::vector<ScriptValue> arguments = std::vector<ScriptValue>())
```

入队微任务（JS queueMicrotask 语义：先于宏任务执行）。

- 参数 `callback`：可调用值。
- 参数 `arguments`：派发实参。
#### `ScriptEventLoop::Pump`（方法）

```cpp
SizeType Pump()
```

推进一次：清空微任务，再派发所有到期定时器。

- 返回：本次派发的回调总数（含失败的）。
- 说明：顺序语义对齐 JS：微任务先于宏任务；到期定时器按到期时间升序派发。 回调中新增的微任务/定时器会在同一 Pump 内按上述规则继续处理 （受上限约束）。Pump 不可重入（回调里不应再 Pump）。
#### `ScriptEventLoop::RunFor`（方法）

```cpp
SizeType RunFor(Float64 maxSeconds)
```

持续推进直到没有到期工作或超时（宿主驱动的主循环节拍）。

- 参数 `maxSeconds`：最长推进的墙钟秒数（0 表示不限时）。
- 返回：派发的回调总数。
- 说明：定时器在未来到期时本方法不会忙等——没有到期工作即返回； 宿主应在返回后自行等待（如消息循环 GetMessage / 网络事件）。 **注意**：maxSeconds=0 时若脚本持续自哺（微任务里再入队微任务）， 本方法会一直推进到队列耗尽为止——自哺队列永不耗尽，调用会被 卡住；对不可信脚本请传入有限的 maxSeconds 或用 Pump 手动节拍。
#### `ScriptEventLoop::HasDueWork`（方法）

```cpp
bool HasDueWork() const
```

是否有到期（或可立即执行）的工作。

- 返回：微任务非空或存在到期定时器。
#### `ScriptEventLoop::HasTimers`（方法）

```cpp
bool HasTimers() const
```

是否有未取消的定时器（含未来到期）。

#### `ScriptEventLoop::PendingTimerCount`（方法）

```cpp
SizeType PendingTimerCount() const
```

活跃定时器数（含未来到期，不含已取消）。

#### `ScriptEventLoop::PendingMicrotaskCount`（方法）

```cpp
SizeType PendingMicrotaskCount() const noexcept
```

待执行微任务数。

#### `ScriptEventLoop::ErrorCount`（方法）

```cpp
SizeType ErrorCount() const noexcept
```

累计失败的回调次数。

#### `ScriptEventLoop::LastError`（方法）

```cpp
const String& LastError() const noexcept
```

最近一次回调失败的错误文本。

#### `ScriptEventLoop::Clear`（方法）

```cpp
void Clear()
```

清空全部任务（不清错误统计）。

#### `ScriptEventLoop::InstallNatives`（方法）

```cpp
void InstallNatives()
```

安装脚本原语：setTimeout / setInterval / clearTimeout / clearInterval / queueMicrotask（绑定本循环实例）。

## ASL/Scripting/ExecutionBudget.h

#### `ExecutionBudget`（类型）

```cpp
class ExecutionBudget final {
```

执行步数预算计数器。

#### `ExecutionBudget::ExecutionBudget`（方法）

```cpp
ExecutionBudget()
```

构造零预算

#### `ExecutionBudget::Reset`（方法）

```cpp
void Reset(SizeType limit) noexcept
```

重置预算总额与剩余。

- 参数 `limit`：总步数上限。
#### `ExecutionBudget::Consume`（方法）

```cpp
bool Consume(SizeType cost) noexcept
```

消耗步数。

- 参数 `cost`：本次消耗步数。
- 返回：预算足够并扣除返回 true；不足不扣除。
#### `ExecutionBudget::Remaining`（方法）

```cpp
SizeType Remaining() const noexcept
```

剩余步数。

- 返回：剩余额度。
#### `ExecutionBudget::Limit`（方法）

```cpp
SizeType Limit() const noexcept
```

总步数上限。

- 返回：初始额度。
#### `ExecutionBudget::Exhausted`（方法）

```cpp
bool Exhausted() const noexcept
```

是否已耗尽。

- 返回：剩余为 0 返回 true。
## ASL/Scripting/ForthInterpreter.h

#### `ForthTokenKind`（类型）

```cpp
enum class ForthTokenKind : UInt8 {
```

Forth 指令种类。

#### `Literal`（枚举值）

```cpp
Literal = 0
```

压入立即数。

#### `Call`（枚举值）

```cpp
Call = 1
```

调用字典中的词。

#### `JumpIfZero`（枚举值）

```cpp
JumpIfZero = 2
```

栈顶为 0 时跳转。

#### `Jump`（枚举值）

```cpp
Jump = 3
```

无条件跳转。

#### `ForthToken`（类型）

```cpp
struct ForthToken {
```

一条线程化指令。

#### `ForthToken::Kind`（字段）

```cpp
ForthTokenKind Kind = ForthTokenKind::Literal
```

种类。

#### `ForthToken::Value`（字段）

```cpp
Int64 Value
```

立即数（仅 Literal 有效）。

#### `ForthToken::Target`（字段）

```cpp
Int32 Target
```

跳转目标（仅 Jump/JumpIfZero 有效）。

#### `ForthToken::Word`（字段）

```cpp
Int32 Word
```

被调用的词下标（仅 Call 有效）。

#### `ForthInterpreter`（类型）

```cpp
class ForthInterpreter final {
```

Forth 解释器。

#### `ForthInterpreter::DefaultStepLimit`（字段）

```cpp
static constexpr SizeType DefaultStepLimit = 500000
```

默认步数上限。

#### `ForthInterpreter::MaxCallDepth`（字段）

```cpp
static constexpr Int32 MaxCallDepth = 500
```

默认调用深度上限。

#### `ForthInterpreter::ForthInterpreter`（方法）

```cpp
ForthInterpreter()
```

构造解释器（内建词已装好）。

#### `ForthInterpreter::Clear`（方法）

```cpp
void Clear()
```

清空字典、栈与输出（内建词重新安装）。

#### `ForthInterpreter::SetStepLimit`（方法）

```cpp
void SetStepLimit(SizeType limit) noexcept
```

设置步数上限。

- 参数 `limit`：上限。
#### `ForthInterpreter::Steps`（方法）

```cpp
SizeType Steps() const noexcept
```

已执行指令数。

- 返回：步数。
#### `ForthInterpreter::Output`（方法）

```cpp
const String& Output() const noexcept
```

输出缓冲（由 . / cr / emit 写入）。

- 返回：输出文本。
#### `ForthInterpreter::DataStack`（方法）

```cpp
const Collections::List<Int64>& DataStack() const noexcept
```

数据栈。

- 返回：数据栈只读引用。
#### `ForthInterpreter::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

数据栈深度。

- 返回：元素个数。
#### `ForthInterpreter::WordCount`（方法）

```cpp
SizeType WordCount() const noexcept
```

字典中的词数（含内建）。

- 返回：词数。
#### `ForthInterpreter::Evaluate`（方法）

```cpp
bool Evaluate(StringView source, String* error = nullptr)
```

编译并执行一段源码。

- 参数 `source`：源码。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `ForthInterpreter::Compile`（方法）

```cpp
bool Compile(StringView source, String* error = nullptr)
```

只编译不执行（用于检查语法）。

- 参数 `source`：源码。
- 参数 `error`：可选错误说明。
- 返回：编译成功返回 true。
#### `ForthInterpreter::HasWord`（方法）

```cpp
bool HasWord(StringView name) const
```

某个词是否存在。

- 参数 `name`：词名。
- 返回：存在返回 true。
## ASL/Scripting/GraphicsBinding.h

#### `RootEntry`（类型）

```cpp
struct RootEntry {
```

一个脚本创建的根（带目标尺寸）。

#### `RootEntry::Root`（字段）

```cpp
std::unique_ptr<Graphics::Ui::UiRoot> Root
```

字段 `Root`：保存所属类型的状态。

#### `RootEntry::Width`（字段）

```cpp
Float32 Width = 0.0f
```

字段 `Width`：保存所属类型的状态。

#### `RootEntry::Height`（字段）

```cpp
Float32 Height = 0.0f
```

字段 `Height`：保存所属类型的状态。

#### `DeviceHolder`（类型）

```cpp
struct DeviceHolder {
```

共享图形设备与纹理池。

- 说明：设备必须复用：GPU 资源不能跨设备使用，早先 ui.render 每次调用都新建 一个设备，脚本加载的图片纹理就无法在同一帧里采样。现在按需创建一次， 纹理放进 `Textures` 一并保活，`ui.reset` 时统一释放。
#### `DeviceHolder::Device`（字段）

```cpp
Graphics::Ref<Graphics::IGraphicsDevice> Device
```

字段 `Device`：保存所属类型的状态。

#### `DeviceHolder::Textures`（字段）

```cpp
std::vector<Graphics::Ref<Graphics::ITexture>> Textures
```

字段 `Textures`：保存所属类型的状态。

#### `DeviceHolder::ReleaseTextures`（方法）

```cpp
void ReleaseTextures() noexcept
```

释放纹理池（设备保留复用）。

- 说明：必须在 UI 元素销毁之后调用：Image 控件只借用纹理指针。
#### `Device`（方法）

```cpp
inline DeviceHolder& Device()
```

共享设备与纹理池的全局实例。

- 返回：引用。
#### `EnsureDevice`（方法）

```cpp
inline Graphics::IGraphicsDevice* EnsureDevice(String& error)
```

取（必要时创建）共享设备。

- 参数 `error`：失败原因。
- 返回：设备；失败返回 nullptr。
#### `UiEventKind`（类型）

```cpp
enum class UiEventKind : UInt8 {
```

事件类型。

#### `Click`（枚举值）

```cpp
Click = 0
```

枚举值 `Click`。

#### `Change`（枚举值）

```cpp
Change
```

枚举值 `Change`。

#### `Input`（枚举值）

```cpp
Input
```

枚举值 `Input`。

#### `Registry`（类型）

```cpp
struct Registry {
```

脚本 UI 的具柄表。

#### `Registry::Roots`（字段）

```cpp
std::vector<RootEntry> Roots
```

字段 `Roots`：保存所属类型的状态。

#### `Registry::ClickHandlers`（字段）

```cpp
std::vector<ScriptValue> ClickHandlers
```

各句柄注册的闭包（下标与 Elements 对齐；空值表示未注册）。

#### `Registry::ChangeHandlers`（字段）

```cpp
std::vector<ScriptValue> ChangeHandlers
```

字段 `ChangeHandlers`：保存所属类型的状态。

#### `Registry::InputHandlers`（字段）

```cpp
std::vector<ScriptValue> InputHandlers
```

字段 `InputHandlers`：保存所属类型的状态。

#### `Registry::ClickBound`（字段）

```cpp
std::vector<bool> ClickBound
```

各句柄是否已经把原生回调挂到控件事件上。

- 说明：Event::operator+= 不去重。重复 onClick(h, fn) 若每次都 += 一个 lambda， 点击一次会 Dispatch 多次、脚本回调执行多次。native 回调本身只做 Dispatch(handle, kind) 并按当前闭包分派，所以每个句柄挂一次即可； 重新绑定时只替换 ClickHandlers 里的闭包。
#### `Registry::ChangeBound`（字段）

```cpp
std::vector<bool> ChangeBound
```

字段 `ChangeBound`：保存所属类型的状态。

#### `Registry::InputBound`（字段）

```cpp
std::vector<bool> InputBound
```

字段 `InputBound`：保存所属类型的状态。

#### `Registry::PendingEvents`（字段）

```cpp
std::vector<std::pair<int, UiEventKind>> PendingEvents
```

未安装派发器时的事件队列（元素句柄 + 类型）。

#### `Registry::Add`（方法）

```cpp
int Add(Graphics::Ui::UiElement* element, int rootIndex = -1)
```

登记元素并返回句柄。

- 参数 `element`：元素。
- 返回：句柄（≥1）。
#### `Registry::RootIndexOf`（方法）

```cpp
int RootIndexOf(double handle) const
```

按元素句柄取所属根的序号。

- 参数 `handle`：元素句柄。
- 返回：根序号；无效返回 -1。
#### `Registry::Get`（方法）

```cpp
Graphics::Ui::UiElement* Get(double handle) const
```

按下标取元素。

- 参数 `handle`：句柄。
- 返回：元素；无效返回 nullptr。
#### `Registry::Clear`（方法）

```cpp
void Clear()
```

清空。

#### `Store`（方法）

```cpp
inline Registry& Store()
```

全局（每线程一份）具柄表。

- 返回：表引用。
#### `CallbackDispatcher`（别名）

```cpp
using CallbackDispatcher = std::function<bool(const ScriptValue&, String&)>
```

闭包派发器：把脚本函数送回脚本执行。

#### `Dispatcher`（方法）

```cpp
inline CallbackDispatcher& Dispatcher()
```

全局派发器（未安装时事件走队列）。

- 返回：派发器引用。
#### `SetDispatcher`（方法）

```cpp
inline void SetDispatcher(CallbackDispatcher dispatcher)
```

安装派发器（通常包一层 ScriptEngine::Invoke）。

- 参数 `dispatcher`：派发器；传空表示恢复轮询模式。
#### `Element`（方法）

```cpp
inline Graphics::Ui::UiElement* Element(int handle)
```

取句柄对应的元素（宿主集成用）。

- 参数 `handle`：句柄。
- 返回：元素；无效返回 nullptr。
#### `Dispatch`（方法）

```cpp
inline void Dispatch(int handle, UiEventKind kind)
```

派发一个事件：有派发器就直接调用闭包，否则入队等待 ui.nextEvent()。

- 参数 `handle`：元素句柄。
- 参数 `kind`：事件类型。
#### `Number`（方法）

```cpp
inline Float64 Number(const ScriptValue* args, SizeType count, SizeType index, Float64 fallback = 0.0)
```

取数值参数。

- 参数 `args`：参数数组。
- 参数 `count`：个数。
- 参数 `index`：下标。
- 参数 `fallback`：缺省值。
- 返回：数值。
#### `Text`（方法）

```cpp
inline String Text(ScriptRuntime& runtime, const ScriptValue* args, SizeType count, SizeType index, const char* fallback = "")
```

取字符串参数。

- 参数 `runtime`：运行时。
- 参数 `args`：参数数组。
- 参数 `count`：个数。
- 参数 `index`：下标。
- 参数 `fallback`：缺省值。
- 返回：字符串。
#### `ToColor`（方法）

```cpp
inline Graphics::Color ToColor(Float64 value)
```

把颜色整数（0xAARRGGBB）转成 Color。

- 参数 `value`：打包颜色。
- 返回：颜色。
#### `InstallUiModule`（方法）

```cpp
inline void InstallUiModule(ScriptRuntime& runtime)
```

把 ui 对象安装到运行时（重复调用会重置旧状态）。

- 参数 `runtime`：运行时。
## ASL/Scripting/HostBindings.h

#### `HostBindings`（类型）

```cpp
class HostBindings final {
```

宿主函数登记表（SBO 存储，零额外间接层）。

#### `HostBindings::Function`（别名）

```cpp
using Function = Delegate<ScriptValue(ScriptRuntime&, const ScriptValue*, SizeType)>
```

宿主函数签名：参数视图由调用方直接提供，不复制。

#### `HostBindings::HostBindings`（方法）

```cpp
HostBindings()
```

构造 `HostBindings`：按参数初始化实例。

#### `HostBindings::Register`（方法）

```cpp
bool Register(StringView name, Function function)
```

注册宿主函数；名字重复返回 false。

#### `HostBindings::Unregister`（方法）

```cpp
bool Unregister(StringView name)
```

注销；不存在返回 false。

#### `HostBindings::Contains`（方法）

```cpp
bool Contains(StringView name) const noexcept
```

是否注册。

#### `HostBindings::Count`（方法）

```cpp
SizeType Count() const noexcept
```

注册数。

#### `HostBindings::Invoke`（方法）

```cpp
bool Invoke(StringView name, ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count, ScriptValue& out) const
```

按名字调用；失败返回 false 且不写 out。

#### `HostBindings::IsInline`（方法）

```cpp
bool IsInline(StringView name) const noexcept
```

该函数的闭包是否内联存储（无堆分配）。

#### `HostBindings::Clear`（方法）

```cpp
void Clear() noexcept
```

清空表。

#### `HostBindings::BindFunction`（方法）

```cpp
static Function BindFunction(R (*native)(Args...))
```

把 C++ 函数包装成宿主函数（小函数指针必然内联）。

## ASL/Scripting/HotPath.h

#### `ScriptBasicBlock`（类型）

```cpp
struct ScriptBasicBlock final {
```

类型 `ScriptBasicBlock`：职责与用法见下列公开成员。

#### `ScriptBasicBlock::Begin`（字段）

```cpp
SizeType Begin
```

字段 `Begin`：保存所属类型的状态。

#### `ScriptBasicBlock::End`（字段）

```cpp
SizeType End
```

字段 `End`：保存所属类型的状态。

#### `ScriptBasicBlock::HasBackEdge`（字段）

```cpp
bool HasBackEdge = false
```

字段 `HasBackEdge`：保存所属类型的状态。

#### `ScriptHotPathPlanner`（类型）

```cpp
class ScriptHotPathPlanner final {
```

生成只读基本块计划，作为后续预解码/局部 JIT 的稳定输入。 不改变模块字节码，也不承担执行语义。

#### `ScriptHotPathPlanner::ScriptHotPathPlanner`（方法）

```cpp
ScriptHotPathPlanner()
```

构造 `ScriptHotPathPlanner`：按参数初始化实例。

#### `ScriptHotPathPlanner::Build`（方法）

```cpp
static std::vector<ScriptBasicBlock> Build( const ScriptChunk& chunk)
```

函数 `Build`：按参数完成对应操作。

- 参数 `chunk`：输入参数 `chunk`。
- 返回：操作结果。
#### `ScriptHotPathOptions`（类型）

```cpp
struct ScriptHotPathOptions final {
```

类型 `ScriptHotPathOptions`：职责与用法见下列公开成员。

#### `ScriptHotPathOptions::Enabled`（字段）

```cpp
bool Enabled = false
```

字段 `Enabled`：保存所属类型的状态。

#### `ScriptHotPathOptions::Threshold`（字段）

```cpp
UInt32 Threshold = 1024
```

字段 `Threshold`：保存所属类型的状态。

#### `ScriptHotPathReport`（类型）

```cpp
struct ScriptHotPathReport final {
```

类型 `ScriptHotPathReport`：职责与用法见下列公开成员。

#### `ScriptHotPathReport::Executed`（字段）

```cpp
std::vector<UInt64> Executed
```

字段 `Executed`：保存所属类型的状态。

#### `ScriptHotPathReport::BackEdges`（字段）

```cpp
std::vector<UInt64> BackEdges
```

字段 `BackEdges`：保存所属类型的状态。

#### `ScriptHotPathReport::Blocks`（字段）

```cpp
std::vector<ScriptBasicBlock> Blocks
```

全局基本块描述（按 chunk 顺序拼接）。

#### `ScriptHotPathReport::BlockChunk`（字段）

```cpp
std::vector<UInt32> BlockChunk
```

基本块所属 chunk 下标。

#### `ScriptHotPathReport::TotalInstructions`（方法）

```cpp
UInt64 TotalInstructions() const noexcept
```

函数 `TotalInstructions`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptHotPathReport::HottestBlock`（方法）

```cpp
SizeType HottestBlock() const noexcept
```

取执行次数最多的基本块下标；无数据返回 Executed.size()。

- 返回：全局基本块下标。
#### `ScriptHotPathReport::HotBlockCount`（方法）

```cpp
SizeType HotBlockCount(UInt64 threshold) const noexcept
```

统计达到阈值的块数量（本地 JIT 的候选规模）。

- 参数 `threshold`：执行次数阈值。
- 返回：达标块数。
## ASL/Scripting/ImmediateDecode.h

#### `ImmediateDecode`（类型）

```cpp
class ImmediateDecode final {
```

立即数解码。

#### `ImmediateDecode::ImmediateDecode`（方法）

```cpp
ImmediateDecode()
```

静态类，禁止实例化。

#### `ImmediateDecode::Width`（方法）

```cpp
static SizeType Width(UInt8 opcode) noexcept
```

返回指定操作码的指令字节宽度（本主题基准宽度为 2）。

- 参数 `opcode`：操作码。
- 返回：指令宽度（字节）。
#### `ImmediateDecode::Count`（方法）

```cpp
static SizeType Count(const UInt8* code, SizeType length) noexcept
```

按宽度顺序遍历统计完整指令数。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 返回：完整指令数。
#### `ImmediateDecode::Immediate`（方法）

```cpp
static UInt32 Immediate(const UInt8* code, SizeType length, SizeType pos) noexcept
```

读取指令后面的小端立即数（最多 3 字节）。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 参数 `pos`：指令起始位置。
- 返回：立即数值；越界返回 0。
#### `ImmediateDecode::IsValidWidth`（方法）

```cpp
static bool IsValidWidth(UInt8 opcode, SizeType available) noexcept
```

判定剩余字节是否足够容纳该指令。

- 参数 `opcode`：操作码。
- 参数 `available`：剩余字节数。
- 返回：足够返回 true。
## ASL/Scripting/IntLiteralParse.h

#### `IntLiteralParse`（类型）

```cpp
class IntLiteralParse final {
```

整数字面量解析工具。

#### `IntLiteralParse::IntLiteralParse`（方法）

```cpp
IntLiteralParse()
```

静态类，禁止实例化。

#### `IntLiteralParse::Parse`（方法）

```cpp
static bool Parse(StringView text, Int64& value)
```

解析带可选符号与 0x/0b/0o 前缀的整数字面量。

- 参数 `text`：字面量文本。
- 参数 `value`：输出 64 位有符号整数。
- 返回：解析成功返回 true。
## ASL/Scripting/JavaScriptCompiler.h

#### `StaticType`（类型）

```cpp
enum class StaticType : UInt8 {
```

TypeScript 静态类型标签（编译期推断用）。

#### `Any`（枚举值）

```cpp
Any = 0
```

未知 / any。

#### `Number`（枚举值）

```cpp
Number = 1
```

number。

#### `String`（枚举值）

```cpp
String = 2
```

string。

#### `Boolean`（枚举值）

```cpp
Boolean = 3
```

boolean。

#### `Null`（枚举值）

```cpp
Null = 4
```

null。

#### `Undefined`（枚举值）

```cpp
Undefined = 5
```

undefined。

#### `Array`（枚举值）

```cpp
Array = 6
```

数组。

#### `Object`（枚举值）

```cpp
Object = 7
```

对象。

#### `Function`（枚举值）

```cpp
Function = 8
```

函数。

#### `Void`（枚举值）

```cpp
Void = 9
```

void。

#### `JavaScriptCompiler`（类型）

```cpp
class JavaScriptCompiler final {
```

JavaScript / TypeScript 编译器。

#### `JavaScriptCompiler::JavaScriptCompiler`（方法）

```cpp
JavaScriptCompiler()
```

禁用实例化。

#### `JavaScriptCompiler::Compile`（方法）

```cpp
static ScriptModule Compile(const std::string& source, bool typeScript, bool typeChecking)
```

把源码编译为字节码模块。

- 参数 `source`：源码文本。
- 参数 `typeScript`：是否按 TypeScript 解析（类型注解）。
- 参数 `typeChecking`：是否执行编译期类型检查。
- 返回：编译产物；失败时 Success 为 false 且带诊断。
## ASL/Scripting/JitCode.h

#### `JitCode`（类型）

```cpp
class JitCode final {
```

已定型的可执行代码对象：持有 W^X 代码页，提供入口指针与函数指针转换。

- 说明：不可拷贝、可移动。析构自动释放代码页；对象销毁后此前取得的函数指针 立即失效。适合作为局部 JIT 编译产物的最终形态，或缓存在代码表中。
#### `JitCode::JitCode`（方法）

```cpp
JitCode() noexcept
```

构造空对象（无效状态）。

#### `JitCode::JitCode`（方法）

```cpp
JitCode(const JitCode&)
```

禁止拷贝构造（代码页所有权唯一）。

#### `JitCode::operator`（方法）

```cpp
JitCode& operator=(const JitCode&)
```

禁止拷贝赋值。

#### `JitCode::JitCode`（方法）

```cpp
JitCode(JitCode&& other) noexcept
```

移动构造：接管代码页，源对象变为无效。

- 参数 `other`：源对象。
#### `JitCode::operator`（方法）

```cpp
JitCode& operator=(JitCode&& other) noexcept
```

移动赋值：释放自身代码页后接管源对象。

- 参数 `other`：源对象。
- 返回：自身引用。
#### `JitCode::~JitCode`（方法）

```cpp
~JitCode()
```

析构：释放代码页。

#### `JitCode::FromAssembler`（方法）

```cpp
static JitCode FromAssembler(const X64Assembler& assembler)
```

把发射器的输出复制进可执行内存并定型。

- 参数 `assembler`：已完成的机器码发射器。
- 返回：有效代码对象；发射失败、存在未绑定标签、代码为空或平台不支持时返回无效对象。
#### `JitCode::FromBytes`（方法）

```cpp
static JitCode FromBytes(const UInt8* bytes, SizeType size)
```

把一段原始机器码复制进可执行内存并定型。

- 参数 `bytes`：机器码字节。
- 参数 `size`：字节数。
- 返回：有效代码对象；空指针、零长度、分配/保护失败或平台不支持时返回无效对象。
#### `JitCode::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

对象是否持有有效可执行代码。

- 返回：有效时为 true。
#### `JitCode::bool`（方法）

```cpp
explicit operator bool() const noexcept
```

是否持有有效可执行代码（布尔转换）。

- 返回：有效时为 true。
#### `JitCode::Code`（方法）

```cpp
const UInt8* Code() const noexcept
```

代码起始地址。

- 返回：只读字节指针；无效时返回 nullptr。
#### `JitCode::Size`（方法）

```cpp
SizeType Size() const noexcept
```

有效代码的字节数。

- 返回：字节数；无效时返回 0。
#### `JitCode::EntryPoint`（方法）

```cpp
const void* EntryPoint() const noexcept
```

可执行入口地址（代码起始处）。

- 返回：入口地址；无效时返回 nullptr。
#### `JitCode::Contains`（方法）

```cpp
bool Contains(const void* address) const noexcept
```

判断某个地址是否落在本代码对象的页范围内。

- 参数 `address`：待判断地址。
- 返回：落在代码页内时为 true。
#### `JitCode::Entry`（方法）

```cpp
FunctionPointer Entry() const noexcept
```

把入口地址转成指定签名的函数指针。

- 类型参数 `FunctionPointer`：函数指针类型，例如 `Int64 (*)(Int64)`。
- 返回：函数指针；对象无效时返回 nullptr。
## ASL/Scripting/JumpResolve.h

#### `JumpResolve`（类型）

```cpp
class JumpResolve final {
```

跳转目标解析。

#### `JumpResolve::JumpResolve`（方法）

```cpp
JumpResolve()
```

静态类，禁止实例化。

#### `JumpResolve::Width`（方法）

```cpp
static SizeType Width(UInt8 opcode) noexcept
```

返回指定操作码的指令字节宽度（本主题基准宽度为 4）。

- 参数 `opcode`：操作码。
- 返回：指令宽度（字节）。
#### `JumpResolve::Count`（方法）

```cpp
static SizeType Count(const UInt8* code, SizeType length) noexcept
```

按宽度顺序遍历统计完整指令数。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 返回：完整指令数。
#### `JumpResolve::Immediate`（方法）

```cpp
static UInt32 Immediate(const UInt8* code, SizeType length, SizeType pos) noexcept
```

读取指令后面的小端立即数（最多 3 字节）。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 参数 `pos`：指令起始位置。
- 返回：立即数值；越界返回 0。
#### `JumpResolve::IsValidWidth`（方法）

```cpp
static bool IsValidWidth(UInt8 opcode, SizeType available) noexcept
```

判定剩余字节是否足够容纳该指令。

- 参数 `opcode`：操作码。
- 参数 `available`：剩余字节数。
- 返回：足够返回 true。
## ASL/Scripting/LuaCompiler.h

#### `LuaCompiler`（类型）

```cpp
class LuaCompiler final {
```

Lua 语法前端编译器。

#### `LuaCompiler::LuaCompiler`（方法）

```cpp
LuaCompiler()
```

禁用实例化。

#### `LuaCompiler::Compile`（方法）

```cpp
static ScriptModule Compile(const std::string& source)
```

把 Lua 源码编译为字节码模块。

- 参数 `source`：源码文本。
- 返回：编译产物。
## ASL/Scripting/NativeBinding.h

#### `IsSequence`（类型）

```cpp
struct IsSequence : std::false_type {}
```

识别序列容器（ASL::Collections::List 与 std::vector）。

#### `IsSequence::IsSequence`（类型）

```cpp
struct IsSequence<Collections::List<T, Allocator>> : std::true_type {}
```

类型 `IsSequence`：职责与用法见下列公开成员。

#### `IsSequence::IsSequence::IsSequence`（类型）

```cpp
struct IsSequence<std::vector<T, Allocator>> : std::true_type {}
```

类型 `IsSequence`：职责与用法见下列公开成员。

#### `IsSequence::IsSequence::IsSequence::SequenceElement`（类型）

```cpp
struct SequenceElement<Collections::List<T, Allocator>> {
```

类型 `SequenceElement`：职责与用法见下列公开成员。

#### `IsSequence::IsSequence::IsSequence::SequenceElement::Type`（别名）

```cpp
using Type = T
```

别名 `Type`：等价于声明中的目标类型。

#### `IsSequence::IsSequence::IsSequence::SequenceElement`（类型）

```cpp
struct SequenceElement<std::vector<T, Allocator>> {
```

类型 `SequenceElement`：职责与用法见下列公开成员。

#### `IsSequence::IsSequence::IsSequence::SequenceElement::Type`（别名）

```cpp
using Type = T
```

别名 `Type`：等价于声明中的目标类型。

#### `IsSequence::IsSequence::IsSequence::AppendSequence`（方法）

```cpp
void AppendSequence(Container& container, Value&& value)
```

序列追加一个元素（List 用 PushBack，vector 用 push_back）。

#### `IsSequence::IsSequence::IsSequence::ClearSequence`（方法）

```cpp
void ClearSequence(Container& container)
```

清空序列。

#### `IsSequence::IsSequence::IsSequence::ReserveSequence`（方法）

```cpp
void ReserveSequence(Container& container, SizeType count)
```

预分配序列容量。

#### `IsSequence::IsSequence::IsSequence::SequenceSize`（方法）

```cpp
SizeType SequenceSize(const Container& container)
```

序列长度。

#### `IsSequence::IsSequence::IsSequence::ReadArgument`（方法）

```cpp
bool ReadArgument(const ScriptRuntime& runtime, const ScriptValue& value, T& out, String& error)
```

从脚本值读出一个 C++ 参数。

- 参数 `runtime`：运行时（数组参数需要读长度与元素）。
- 参数 `value`：脚本值。
- 参数 `out`：输出参数。
- 参数 `error`：失败原因。
- 返回：成功时 true。
#### `IsSequence::IsSequence::IsSequence::ReadAllArguments`（方法）

```cpp
bool ReadAllArguments(const ScriptRuntime& runtime, const ScriptValue* arguments, Tuple& values, String& error, std::index_sequence<Index...>)
```

逐个读取参数；任一失败即短路，错误里带上参数序号。

- 参数 `runtime`：运行时。
- 参数 `arguments`：参数数组。
- 参数 `values`：输出元组。
- 参数 `error`：失败原因。
- 返回：全部成功时 true。
#### `IsSequence::IsSequence::IsSequence::WrapResult`（方法）

```cpp
ScriptValue WrapResult(ScriptRuntime& runtime, const T& value)
```

把 C++ 返回值包装成脚本值。

- 参数 `runtime`：运行时（数组返回值需要构造脚本数组）。
- 参数 `value`：返回值。
- 返回：脚本值。
#### `IsSequence::IsSequence::IsSequence::CallWithValues`（方法）

```cpp
ScriptValue CallWithValues(ScriptRuntime& runtime, const Function& function, Tuple& values)
```

用元组调用并包装结果（void 返回 undefined）。

- 参数 `runtime`：运行时。
- 参数 `function`：目标函数。
- 参数 `values`：已转换的参数。
- 类型参数 `R`：返回类型。
- 返回：脚本值。
#### `IsSequence::IsSequence::MakeNativeFunction`（方法）

```cpp
HostFunction MakeNativeFunction(Delegate<R(Args...)> function)
```

把类型安全的 C++ 可调用对象包装成 HostFunction。

- 参数 `function`：目标函数。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
- 返回：宿主函数；参数错误或异常会写入 runtime 的宿主错误。
#### `IsSequence::IsSequence::MakeNativeFunction`（方法）

```cpp
HostFunction MakeNativeFunction(R (*function)(Args...))
```

把函数指针包装成 HostFunction。

- 参数 `function`：函数指针。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
- 返回：宿主函数。
#### `IsSequence::IsSequence::BindFunction`（方法）

```cpp
void BindFunction(Engine& engine, const StringView& name, R (*function)(Args...))
```

注册全局宿主函数。

- 参数 `engine`：引擎。
- 参数 `name`：脚本可见的名字。
- 参数 `function`：函数指针。
- 类型参数 `Engine`：引擎类型（ScriptEngine 或其兼容实现）。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
#### `IsSequence::IsSequence::BindFunction`（方法）

```cpp
void BindFunction(Engine& engine, const StringView& name, Delegate<R(Args...)> function)
```

注册全局宿主函数（可捕获 lambda）。

- 参数 `engine`：引擎。
- 参数 `name`：脚本可见的名字。
- 参数 `function`：可调用对象。
- 类型参数 `Engine`：引擎类型。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
#### `IsSequence::IsSequence::BindValue`（方法）

```cpp
void BindValue(Engine& engine, const StringView& name, const T& value)
```

注册全局值（标量 / 字符串）。

- 参数 `engine`：引擎。
- 参数 `name`：脚本可见的名字。
- 参数 `value`：值。
- 类型参数 `Engine`：引擎类型。
- 类型参数 `T`：值类型。
#### `IsSequence::IsSequence::NativeNamespaceBinder`（类型）

```cpp
class NativeNamespaceBinder final {
```

把一组宿主函数与常量挂到一个脚本对象上（避免污染全局）。

- 说明：对象是句柄语义，因此先注册到全局、之后继续 `Function` / `Value` 也能立即可见，不需要重新赋值： auto math = BindNamespace(engine, "math"); math.Function("add", +[](double a, double b) { return a + b; }); math.Value("pi", 3.141592653589793);
#### `IsSequence::IsSequence::NativeNamespaceBinder::NativeNamespaceBinder`（方法）

```cpp
explicit NativeNamespaceBinder(ScriptRuntime& runtime) : runtime(runtime)
```

构造绑定器（自动创建一个空对象）。

- 参数 `runtime`：脚本运行时。
#### `IsSequence::IsSequence::NativeNamespaceBinder::Function`（方法）

```cpp
NativeNamespaceBinder& Function(const char* name, R (*function)(Args...))
```

挂一个函数。

- 参数 `name`：脚本可见的名字。
- 参数 `function`：函数指针。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
- 返回：绑定器自身。
#### `IsSequence::IsSequence::NativeNamespaceBinder::Function`（方法）

```cpp
NativeNamespaceBinder& Function(const char* name, Delegate<R(Args...)> function)
```

挂一个可捕获 lambda。

- 参数 `name`：脚本可见的名字。
- 参数 `function`：可调用对象。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
- 返回：绑定器自身。
#### `IsSequence::IsSequence::NativeNamespaceBinder::Value`（方法）

```cpp
NativeNamespaceBinder& Value(const char* name, const T& value)
```

挂一个常量。

- 参数 `name`：脚本可见的名字。
- 参数 `value`：值。
- 类型参数 `T`：值类型。
- 返回：绑定器自身。
#### `IsSequence::IsSequence::NativeNamespaceBinder::Build`（方法）

```cpp
ScriptValue Build() const
```

取脚本对象。

- 返回：对象值。
#### `IsSequence::IsSequence::BindNamespace`（方法）

```cpp
NativeNamespaceBinder BindNamespace(Engine& engine, const StringView& name)
```

创建命名空间绑定器，并立即挂到全局。

- 参数 `engine`：引擎。
- 参数 `name`：脚本可见的对象名。
- 类型参数 `Engine`：引擎类型。
- 返回：绑定器；后续 Function / Value 立即可见。
#### `IsSequence::IsSequence::NativeObjectBinder`（类型）

```cpp
class NativeObjectBinder final {
```

把 C++ 对象的方法绑定成脚本对象。

- 类型参数 `T`：对象类型。
#### `IsSequence::IsSequence::NativeObjectBinder::NativeObjectBinder`（方法）

```cpp
NativeObjectBinder(ScriptRuntime& runtime, Delegate<T*()> accessor) : runtime(runtime), accessor(std::move(accessor))
```

构造绑定器。

- 参数 `runtime`：脚本运行时（用于创建对象与宿主函数）。
- 参数 `object`：被绑定的实例。
#### `IsSequence::IsSequence::NativeObjectBinder::Method`（方法）

```cpp
NativeObjectBinder& Method(const char* name, R (T::*method)(Args...))
```

绑定普通成员函数。

- 参数 `name`：脚本可见的方法名。
- 参数 `method`：成员函数指针。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
- 返回：绑定器自身，便于链式调用。
#### `IsSequence::IsSequence::NativeObjectBinder::ConstMethod`（方法）

```cpp
NativeObjectBinder& ConstMethod(const char* name, R (T::*method)(Args...) const)
```

绑定 const 成员函数。

- 参数 `name`：脚本可见的方法名。
- 参数 `method`：const 成员函数指针。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：参数类型。
- 返回：绑定器自身。
#### `IsSequence::IsSequence::NativeObjectBinder::Function`（方法）

```cpp
NativeObjectBinder& Function(const char* name, R (*function)(T&, Args...))
```

绑定「以对象为第一个参数」的自由函数。

- 参数 `name`：脚本可见的方法名。
- 参数 `function`：自由函数。
- 类型参数 `R`：返回类型。
- 类型参数 `Args`：其余参数类型。
- 返回：绑定器自身。
#### `IsSequence::IsSequence::NativeObjectBinder::Build`（方法）

```cpp
ScriptValue Build() const
```

生成脚本对象。

- 返回：已挂好方法的对象值。
#### `IsSequence::IsSequence::BindObject`（方法）

```cpp
NativeObjectBinder<T> BindObject(Engine& engine, Memory::SharedPointer<T> object)
```

创建对象绑定器。

- 参数 `engine`：引擎。
- 参数 `object`：被绑定的实例。
- 类型参数 `Engine`：引擎类型。
- 类型参数 `T`：对象类型。
- 返回：绑定器；用 Method/ConstMethod 挂方法后 Build 取对象。
#### `IsSequence::IsSequence::BindObject`（方法）

```cpp
NativeObjectBinder<T> BindObject(Engine& engine, std::shared_ptr<T> object)
```

绑定 STL shared_ptr 持有的对象（兼容重载）。

- 参数 `engine`：引擎。
- 参数 `object`：被绑定的实例。
- 类型参数 `Engine`：引擎类型。
- 类型参数 `T`：对象类型。
- 返回：绑定器。
#### `IsSequence::IsSequence::BindObject`（方法）

```cpp
NativeObjectBinder<T> BindObject(Engine& engine, T& object)
```

绑定由调用方保证生命周期的对象引用。

- 参数 `engine`：引擎。
- 参数 `object`：被绑定的实例（必须比引擎活得久）。
- 类型参数 `Engine`：引擎类型。
- 类型参数 `T`：对象类型。
- 返回：绑定器。
## ASL/Scripting/NativeInterop.h

#### `Interop`（类型）

```cpp
class Interop final {
```

值转换工具。

#### `Interop::Interop`（方法）

```cpp
Interop()
```

构造 `Interop`：按参数初始化实例。

#### `Interop::ToInt`（方法）

```cpp
static Int64 ToInt(const ScriptValue& value) noexcept
```

取整数（非数值按 0）。

#### `Interop::ToFloat`（方法）

```cpp
static Float64 ToFloat(const ScriptValue& value) noexcept
```

取浮点。

#### `Interop::ToBool`（方法）

```cpp
static bool ToBool(const ScriptValue& value) noexcept
```

取布尔（非零为真）。

#### `Interop::ToText`（方法）

```cpp
static String ToText(const ScriptValue& value)
```

取字符串（非字符串按空串）。

#### `Interop::FromNumber`（方法）

```cpp
static ScriptValue FromNumber(Float64 value) noexcept
```

构造数值。

#### `Interop::FromText`（方法）

```cpp
static ScriptValue FromText(const String& text)
```

构造字符串。

#### `Interop::FromBool`（方法）

```cpp
static ScriptValue FromBool(bool value) noexcept
```

构造布尔。

#### `Interop::ToValue`（方法）

```cpp
static ScriptValue ToValue(const T& value)
```

任意 C++ 值 → 脚本值。

#### `Interop::FromValue`（方法）

```cpp
static T FromValue(const ScriptValue& value)
```

脚本值 → 任意 C++ 值。

#### `Interop::IsCallable`（方法）

```cpp
static bool IsCallable(const ScriptValue& value) noexcept
```

值是否可调用（脚本函数或宿主函数）。

- 参数 `value`：脚本值。
- 返回：可调用返回 true。
#### `Interop::CallableArity`（方法）

```cpp
static Int32 CallableArity(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本函数的形参个数；宿主函数或非函数返回 -1。

- 参数 `runtime`：运行时。
- 参数 `value`：脚本值。
- 返回：形参个数，未知为 -1。
#### `Interop::ToNumbers`（方法）

```cpp
static std::vector<Float64> ToNumbers(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本数组 → 数值向量（非数组返回空）。

- 参数 `runtime`：运行时。
- 参数 `value`：数组值。
- 返回：数值列表。
#### `Interop::FromNumbers`（方法）

```cpp
static ScriptValue FromNumbers(ScriptRuntime& runtime, const std::vector<Float64>& numbers)
```

数值向量 → 脚本数组。

- 参数 `runtime`：运行时。
- 参数 `numbers`：数值列表。
- 返回：脚本数组。
#### `Interop::ToInts`（方法）

```cpp
static std::vector<Int32> ToInts(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本数组 → 32 位整数向量（非数组返回空，元素截断取整）。

- 参数 `runtime`：运行时。
- 参数 `value`：数组值。
- 返回：整数列表。
#### `Interop::FromInts`（方法）

```cpp
static ScriptValue FromInts(ScriptRuntime& runtime, const std::vector<Int32>& numbers)
```

32 位整数向量 → 脚本数组。

- 参数 `runtime`：运行时。
- 参数 `numbers`：整数列表。
- 返回：脚本数组。
#### `Interop::ToInt64s`（方法）

```cpp
static std::vector<Int64> ToInt64s(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本数组 → 64 位整数向量（非数组返回空）。

- 参数 `runtime`：运行时。
- 参数 `value`：数组值。
- 返回：整数列表。
#### `Interop::FromInt64s`（方法）

```cpp
static ScriptValue FromInt64s(ScriptRuntime& runtime, const std::vector<Int64>& numbers)
```

64 位整数向量 → 脚本数组。

- 参数 `runtime`：运行时。
- 参数 `numbers`：整数列表。
- 返回：脚本数组。
#### `Interop::ToBools`（方法）

```cpp
static std::vector<bool> ToBools(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本数组 → 布尔向量（非数组返回空，按真值转换）。

- 参数 `runtime`：运行时。
- 参数 `value`：数组值。
- 返回：布尔列表。
#### `Interop::FromBools`（方法）

```cpp
static ScriptValue FromBools(ScriptRuntime& runtime, const std::vector<bool>& flags)
```

布尔向量 → 脚本数组。

- 参数 `runtime`：运行时。
- 参数 `flags`：布尔列表。
- 返回：脚本数组。
#### `Interop::ToTexts`（方法）

```cpp
static std::vector<String> ToTexts(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本数组 → 文本向量（非字符串元素转空串）。

- 参数 `runtime`：运行时。
- 参数 `value`：数组值。
- 返回：文本列表。
#### `Interop::FieldCount`（方法）

```cpp
static SizeType FieldCount(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本对象字段数（非对象返回 0）。

- 参数 `runtime`：运行时。
- 参数 `value`：对象值。
- 返回：字段个数。
#### `Interop::RenameField`（方法）

```cpp
static bool RenameField(ScriptRuntime& runtime, const ScriptValue& object, const String& from, const String& to)
```

重命名字段（保持插入位置）；缺失或新名为空返回 false。

- 参数 `runtime`：运行时。
- 参数 `object`：目标对象。
- 参数 `from`：旧字段名。
- 参数 `to`：新字段名。
- 返回：改名成功返回 true。
#### `Interop::RemoveField`（方法）

```cpp
static bool RemoveField(ScriptRuntime& runtime, const ScriptValue& object, const String& name)
```

删除字段；字段不存在或目标非对象返回 false。

- 参数 `runtime`：运行时。
- 参数 `object`：目标对象。
- 参数 `name`：字段名。
- 返回：删除成功返回 true。
#### `Interop::ToFields`（方法）

```cpp
static std::vector<std::pair<String, ScriptValue>> ToFields( const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本对象 → 字段列表（非对象返回空）。

- 参数 `runtime`：运行时。
- 参数 `value`：对象值。
- 返回：键值对列表。
#### `Interop::FromFields`（方法）

```cpp
static ScriptValue FromFields( ScriptRuntime& runtime, const std::vector<std::pair<String, ScriptValue>>& fields)
```

字段列表 → 脚本对象。

- 参数 `runtime`：运行时。
- 参数 `fields`：键值对列表。
- 返回：脚本对象。
#### `Interop::FromNumberFields`（方法）

```cpp
static ScriptValue FromNumberFields( ScriptRuntime& runtime, const std::vector<std::pair<String, Float64>>& fields)
```

数值字段列表 → 脚本对象。

- 参数 `runtime`：运行时。
- 参数 `fields`：键与数值。
- 返回：脚本对象。
#### `Interop::FromTexts`（方法）

```cpp
static ScriptValue FromTexts(ScriptRuntime& runtime, const std::vector<String>& texts)
```

文本向量 → 脚本数组。

- 参数 `runtime`：运行时。
- 参数 `texts`：文本列表。
- 返回：脚本数组。
#### `Interop::CloneValue`（方法）

```cpp
static ScriptValue CloneValue(ScriptRuntime& runtime, const ScriptValue& value, SizeType depthLimit = 64)
```

深拷贝脚本值：数组与对象逐层复制，标量原样返回。 循环引用靠 截断（到达上限时返回原引用）， 因此不会无限递归。

- 参数 `runtime`：运行时。
- 参数 `value`：源值。
- 参数 `depthLimit`：剩余可复制层数。
- 返回：拷贝后的值。
#### `Interop::MergeFields`（方法）

```cpp
static SizeType MergeFields(ScriptRuntime& runtime, const ScriptValue& target, const ScriptValue& source, bool overwrite = true)
```

把源对象的字段合并进目标对象（浅合并；值是共享引用，需要隔离请先 用 `CloneValue`）。目标与源相同时先快照字段，避免边写边读。

- 参数 `runtime`：运行时。
- 参数 `target`：目标对象。
- 参数 `source`：源对象。
- 参数 `overwrite`：同名键是否覆盖。
- 返回：实际写入的字段数。
#### `Interop::KeysOf`（方法）

```cpp
static std::vector<String> KeysOf(const ScriptRuntime& runtime, const ScriptValue& value)
```

脚本对象的字段名列表（非对象返回空）。

- 参数 `runtime`：运行时。
- 参数 `value`：对象值。
- 返回：字段名列表。
#### `Interop::TryGetField`（方法）

```cpp
static bool TryGetField(const ScriptRuntime& runtime, const ScriptValue& object, const String& name, ScriptValue& value)
```

按字段名取脚本值；字段缺失或目标非对象返回 false。

- 参数 `runtime`：运行时。
- 参数 `object`：对象值。
- 参数 `name`：字段名。
- 参数 `value`：输出字段值。
- 返回：字段存在且值非 undefined 时 true。
#### `Interop::GetNumberField`（方法）

```cpp
static Float64 GetNumberField(const ScriptRuntime& runtime, const ScriptValue& object, const String& name, Float64 fallback = 0.0)
```

取数值字段（缺失或非数值用回退值）。

- 参数 `runtime`：运行时。
- 参数 `object`：对象值。
- 参数 `name`：字段名。
- 参数 `fallback`：回退值。
- 返回：字段数值或回退值。
#### `Interop::GetTextField`（方法）

```cpp
static String GetTextField(const ScriptRuntime& runtime, const ScriptValue& object, const String& name, const String& fallback = String())
```

取文本字段（缺失或非字符串用回退值）。

- 参数 `runtime`：运行时。
- 参数 `object`：对象值。
- 参数 `name`：字段名。
- 参数 `fallback`：回退值。
- 返回：字段文本或回退值。
#### `Interop::GetBoolField`（方法）

```cpp
static bool GetBoolField(const ScriptRuntime& runtime, const ScriptValue& object, const String& name, bool fallback = false)
```

取布尔字段（按真值转换；缺失用回退值）。

- 参数 `runtime`：运行时。
- 参数 `object`：对象值。
- 参数 `name`：字段名。
- 参数 `fallback`：回退值。
- 返回：字段真值或回退值。
#### `Interop::SetNumberField`（方法）

```cpp
static bool SetNumberField(ScriptRuntime& runtime, const ScriptValue& object, const String& name, Float64 value)
```

写数值字段（目标不是对象返回 false）。

- 参数 `runtime`：运行时。
- 参数 `object`：对象值。
- 参数 `name`：字段名。
- 参数 `value`：数值。
- 返回：写入返回 true。
#### `Interop::SetTextField`（方法）

```cpp
static bool SetTextField(ScriptRuntime& runtime, const ScriptValue& object, const String& name, const String& text)
```

写文本字段（目标不是对象返回 false）。

- 参数 `runtime`：运行时。
- 参数 `object`：对象值。
- 参数 `name`：字段名。
- 参数 `text`：文本。
- 返回：写入返回 true。
#### `Interop::SetBoolField`（方法）

```cpp
static bool SetBoolField(ScriptRuntime& runtime, const ScriptValue& object, const String& name, bool flag)
```

写布尔字段（目标不是对象返回 false）。

- 参数 `runtime`：运行时。
- 参数 `object`：对象值。
- 参数 `name`：字段名。
- 参数 `flag`：真值。
- 返回：写入返回 true。
#### `Interop::DeepEquals`（方法）

```cpp
static bool DeepEquals(const ScriptRuntime& runtime, const ScriptValue& left, const ScriptValue& right)
```

结构深比较：数组逐元素、对象逐字段（字段顺序无关）。

- 参数 `runtime`：运行时。
- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：类型与内容都相同返回 true；NaN 与自身不相等。
#### `Interop::GetPath`（方法）

```cpp
static ScriptValue GetPath(const ScriptRuntime& runtime, const ScriptValue& root, StringView path)
```

按点分路径读取属性（数组段用数字下标）。

- 参数 `runtime`：运行时。
- 参数 `root`：根值。
- 参数 `path`：形如 `user.tags.0.name` 的路径；空路径返回根值。
- 返回：路径末端值；任一段缺失返回 undefined。
#### `Interop::SetPath`（方法）

```cpp
static bool SetPath(ScriptRuntime& runtime, const ScriptValue& root, StringView path, const ScriptValue& value)
```

按点分路径写属性（末端写入对象字段或数组下标）。

- 参数 `runtime`：运行时。
- 参数 `root`：根值。
- 参数 `path`：点分路径。
- 参数 `value`：新值。
- 返回：父节点可写返回 true；中间段缺失或父节点非容器返回 false。
#### `Interop::HasPath`（方法）

```cpp
static bool HasPath(const ScriptRuntime& runtime, const ScriptValue& root, StringView path)
```

路径是否存在且末端不是 undefined。

- 参数 `runtime`：运行时。
- 参数 `root`：根值。
- 参数 `path`：点分路径。
- 返回：存在返回 true。
#### `Interop::ToJsonText`（方法）

```cpp
static String ToJsonText(ScriptRuntime& runtime, const ScriptValue& value, bool pretty = false)
```

脚本值 → JSON 文本（函数与 undefined 落成 null）。

- 参数 `runtime`：运行时。
- 参数 `value`：脚本值。
- 参数 `pretty`：是否缩进输出。
- 返回：JSON 文本。
#### `Interop::FromJsonText`（方法）

```cpp
static bool FromJsonText(ScriptRuntime& runtime, const String& text, ScriptValue& value, String& error)
```

JSON 文本 → 脚本值。

- 参数 `runtime`：运行时。
- 参数 `text`：JSON 文本。
- 参数 `value`：输出脚本值；失败时保持原值。
- 参数 `error`：失败原因。
- 返回：解析成功返回 true。
#### `CallableTraits`（类型）

```cpp
struct CallableTraits<R(*)(Args...)>
```

类型 `CallableTraits`：职责与用法见下列公开成员。

#### `CallableTraits::Return`（别名）

```cpp
using Return = R
```

返回类型。

#### `CallableTraits::Arguments`（别名）

```cpp
using Arguments = std::tuple<Args...>
```

参数元组。

#### `CallableTraits`（类型）

```cpp
struct CallableTraits<R(C::*)(Args...) const>
```

类型 `CallableTraits`：职责与用法见下列公开成员。

#### `CallableTraits::Return`（别名）

```cpp
using Return = R
```

返回类型。

#### `CallableTraits::Arguments`（别名）

```cpp
using Arguments = std::tuple<Args...>
```

参数元组。

#### `CallableTraits`（类型）

```cpp
struct CallableTraits<R(C::*)(Args...)>
```

类型 `CallableTraits`：职责与用法见下列公开成员。

#### `CallableTraits::Return`（别名）

```cpp
using Return = R
```

返回类型。

#### `CallableTraits::Arguments`（别名）

```cpp
using Arguments = std::tuple<Args...>
```

参数元组。

#### `MakeHostFunctionImpl`（方法）

```cpp
HostFunction MakeHostFunctionImpl(Callable callable, std::tuple<Args...>*, std::index_sequence<Index...>)
```

把 lambda 包成带类型转换的宿主函数。

#### `RegisterTyped`（方法）

```cpp
void RegisterTyped(ScriptEngine& engine, StringView name, Callable callable)
```

注册类型化宿主函数（参数/返回值自动转换）。

#### `ScriptCallable`（类型）

```cpp
class ScriptCallable final {
```

可被宿主重复调用的脚本函数（模块 + 函数值）。

#### `ScriptCallable::ScriptCallable`（方法）

```cpp
ScriptCallable()
```

构造 `ScriptCallable`：按参数初始化实例。

#### `ScriptCallable::ScriptCallable`（方法）

```cpp
ScriptCallable(std::shared_ptr<const ScriptModule> module, ScriptValue function) : module_(std::move(module)), function_(std::move(function))
```

构造。

#### `ScriptCallable::IsValid`（方法）

```cpp
bool IsValid() const noexcept
```

是否持有可调用值。

#### `ScriptCallable::Call`（方法）

```cpp
bool Call(ScriptEngine& engine, const std::vector<ScriptValue>& arguments, ScriptResult& result) const
```

带实参调用。

#### `ScriptCallable::Call`（方法）

```cpp
bool Call(ScriptEngine& engine, ScriptResult& result, Args&&... args) const
```

类型化调用（实参自动转脚本值）。

## ASL/Scripting/OpcodeDispatchTable.h

#### `OpcodeDispatchTable`（类型）

```cpp
class OpcodeDispatchTable final {
```

定容操作码分派表工具内核。

#### `OpcodeDispatchTable::OpcodeDispatchTable`（方法）

```cpp
OpcodeDispatchTable()
```

静态类，禁止实例化。

#### `OpcodeDispatchTable::Register`（方法）

```cpp
static bool Register(UInt32* table, SizeType size, UInt32 opcode, UInt32 target)
```

注册操作码对应目标地址。

- 参数 `table`：分派表。
- 参数 `size`：表大小。
- 参数 `opcode`：操作码。
- 参数 `target`：目标地址。
- 返回：下标合法返回 true。
#### `OpcodeDispatchTable::Dispatch`（方法）

```cpp
static bool Dispatch(const UInt32* table, SizeType size, UInt32 opcode, UInt32& target) noexcept
```

查找操作码目标地址。

- 参数 `table`：分派表。
- 参数 `size`：表大小。
- 参数 `opcode`：操作码。
- 参数 `target`：输出目标地址。
- 返回：存在且已注册返回 true。
#### `OpcodeDispatchTable::Unregister`（方法）

```cpp
static bool Unregister(UInt32* table, SizeType size, UInt32 opcode) noexcept
```

注销操作码。

- 参数 `table`：分派表。
- 参数 `size`：表大小。
- 参数 `opcode`：操作码。
- 返回：下标合法返回 true。
## ASL/Scripting/OpcodeFoldLite.h

#### `OpcodeFoldLite`（类型）

```cpp
class OpcodeFoldLite final {
```

字节码指令打包与常量折叠工具。

#### `OpcodeFoldLite::OpcodeFoldLite`（方法）

```cpp
OpcodeFoldLite()
```

静态类，禁止实例化。

#### `OpcodeFoldLite::Pack`（方法）

```cpp
static UInt32 Pack(UInt32 op, UInt32 a, UInt32 b) noexcept
```

把 8 位操作码与两个 12 位操作数打包为 32 位指令。

- 参数 `op`：操作码。
- 参数 `a`：操作数 a。
- 参数 `b`：操作数 b。
- 返回：打包结果。
#### `OpcodeFoldLite::OpcodeOf`（方法）

```cpp
static UInt32 OpcodeOf(UInt32 instruction) noexcept
```

取操作码。

- 参数 `instruction`：指令字。
- 返回：8 位操作码。
#### `OpcodeFoldLite::OperandOf`（方法）

```cpp
static UInt32 OperandOf(UInt32 instruction, bool second) noexcept
```

取操作数 a 或 b。

- 参数 `instruction`：指令字。
- 参数 `second`：true 取 b，false 取 a。
- 返回：12 位操作数。
#### `OpcodeFoldLite::FoldAdd`（方法）

```cpp
static bool FoldAdd(UInt32 instruction, UInt32& folded) noexcept
```

若为两常量加法指令（op=1）则折叠为常量装入（op=0）。

- 参数 `instruction`：输入指令。
- 参数 `folded`：输出折叠结果。
- 返回：可折叠返回 true。
## ASL/Scripting/OpcodeWidth.h

#### `OpcodeWidth`（类型）

```cpp
class OpcodeWidth final {
```

操作码宽度查询。

#### `OpcodeWidth::OpcodeWidth`（方法）

```cpp
OpcodeWidth()
```

静态类，禁止实例化。

#### `OpcodeWidth::Width`（方法）

```cpp
static SizeType Width(UInt8 opcode) noexcept
```

返回指定操作码的指令字节宽度（本主题基准宽度为 1）。

- 参数 `opcode`：操作码。
- 返回：指令宽度（字节）。
#### `OpcodeWidth::Count`（方法）

```cpp
static SizeType Count(const UInt8* code, SizeType length) noexcept
```

按宽度顺序遍历统计完整指令数。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 返回：完整指令数。
#### `OpcodeWidth::Immediate`（方法）

```cpp
static UInt32 Immediate(const UInt8* code, SizeType length, SizeType pos) noexcept
```

读取指令后面的小端立即数（最多 3 字节）。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 参数 `pos`：指令起始位置。
- 返回：立即数值；越界返回 0。
#### `OpcodeWidth::IsValidWidth`（方法）

```cpp
static bool IsValidWidth(UInt8 opcode, SizeType available) noexcept
```

判定剩余字节是否足够容纳该指令。

- 参数 `opcode`：操作码。
- 参数 `available`：剩余字节数。
- 返回：足够返回 true。
## ASL/Scripting/Optimizer.h

#### `ScriptOptimizer`（类型）

```cpp
class ScriptOptimizer final {
```

字节码后处理优化器。

#### `ScriptOptimizer::ScriptOptimizer`（方法）

```cpp
ScriptOptimizer()
```

构造 `ScriptOptimizer`：按参数初始化实例。

#### `ScriptOptimizer::Optimize`（方法）

```cpp
static void Optimize(ScriptModule& module)
```

优化整个模块的所有 chunk。

- 参数 `module`：编译产物（就地修改）。
## ASL/Scripting/Promise.h

#### `PromiseState`（类型）

```cpp
enum class PromiseState : UInt8 {
```

Promise 状态。

#### `Pending`（枚举值）

```cpp
Pending = 0
```

等待 settle。

#### `Fulfilled`（枚举值）

```cpp
Fulfilled = 1
```

已成功（Result() 是兑现值）。

#### `Rejected`（枚举值）

```cpp
Rejected = 2
```

已拒绝（Result() 是拒绝原因）。

#### `Promise`（类型）

```cpp
class Promise final {
```

一次性 Promise：settle → 微任务派发回调 → 派生 Promise 传递结果。

- 说明：回调是宿主侧 `std::function`（入参为兑现值/拒绝原因，返回值 resolve 派生链）——**不是**脚本函数值：脚本回调需要经 VM 调用， 而在微任务的宿主回调里再入 VM 属于嵌套 Invoke，本头不做。需要脚本 参与时，让宿主把脚本侧结果写成值再喂给 Promise。
#### `Promise::Handler`（别名）

```cpp
using Handler = std::function<ScriptValue(const ScriptValue&)>
```

回调类型：入参为兑现值/拒绝原因，返回值 resolve 派生链。

#### `Promise::Promise`（方法）

```cpp
explicit Promise(ScriptEventLoop& loop) : loop_(loop)
```

构造一个 Pending 的 Promise。

- 参数 `loop`：事件循环（回调经其微任务派发；引用须活得比 本 Promise 及其派生链长）。
#### `Promise::Resolved`（方法）

```cpp
static Promise Resolved(ScriptEventLoop& loop, ScriptValue value)
```

构造一个已兑现的 Promise。

- 参数 `loop`：事件循环。
- 参数 `value`：兑现值。
- 返回：状态为 Fulfilled 的 Promise。
#### `Promise::Rejected`（方法）

```cpp
static Promise Rejected(ScriptEventLoop& loop, ScriptValue reason)
```

构造一个已拒绝的 Promise。

- 参数 `loop`：事件循环。
- 参数 `reason`：拒绝原因。
- 返回：状态为 Rejected 的 Promise。
#### `Promise::Promise`（方法）

```cpp
Promise(const Promise&)
```

构造 `Promise`：按参数初始化实例。

- 参数 `arg1`：输入参数 `const Promise&`。
#### `Promise::operator`（方法）

```cpp
Promise& operator=(const Promise&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const Promise&`。
- 返回：操作结果。
#### `Promise::Promise`（方法）

```cpp
Promise(Promise&&)
```

构造 `Promise`：按参数初始化实例。

- 参数 `arg1`：输入参数 `Promise&&`。
#### `Promise::operator`（方法）

```cpp
Promise& operator=(Promise&&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `Promise&&`。
- 返回：操作结果。
#### `Promise::Resolve`（方法）

```cpp
void Resolve(ScriptValue value)
```

兑现（Pending → Fulfilled；已 settle 时为 no-op）。

- 参数 `value`：兑现值。
#### `Promise::Reject`（方法）

```cpp
void Reject(ScriptValue reason)
```

拒绝（Pending → Rejected；已 settle 时为 no-op）。

- 参数 `reason`：拒绝原因。
#### `Promise::Then`（方法）

```cpp
Promise& Then(Handler onFulfilled, Handler onRejected)
```

注册回调并返回派生 Promise（链式传递结果）。

- 参数 `onFulfilled`：兑现回调（空 = 穿透兑现值）。
- 参数 `onRejected`：拒绝回调（空 = 穿透拒绝原因）。
- 返回：派生 Promise 的引用（由本 Promise 持有，随本链销毁）。
- 说明：无论当时是否已 settle，回调都经**微任务**异步调用（A+ 2.2.4）。 回调内再 Resolve/Reject 其它 Promise、入队微任务都合法（同一 Pump 内按序处理，受事件循环上限约束）。
#### `Promise::Catch`（方法）

```cpp
Promise& Catch(Handler onRejected)
```

只处理拒绝的便捷形态（等价 Then(nullptr, onRejected)）。

- 参数 `onRejected`：拒绝回调。
- 返回：派生 Promise 的引用。
#### `Promise::GetState`（方法）

```cpp
PromiseState GetState() const noexcept
```

当前状态。

#### `Promise::Result`（方法）

```cpp
const ScriptValue& Result() const noexcept
```

兑现值（Fulfilled）或拒绝原因（Rejected）；Pending 时为 Undefined。

## ASL/Scripting/PythonCompiler.h

#### `PythonCompiler`（类型）

```cpp
class PythonCompiler final {
```

Python 3 子集语法前端编译器。

#### `PythonCompiler::PythonCompiler`（方法）

```cpp
PythonCompiler()
```

禁用实例化。

#### `PythonCompiler::Compile`（方法）

```cpp
static ScriptModule Compile(const std::string& source)
```

把 Python 源码编译为字节码模块。

- 参数 `source`：源码文本。
- 返回：编译产物；失败时 Success 为 false 且带诊断。
## ASL/Scripting/RegisterAllocator.h

#### `LiveInterval`（类型）

```cpp
struct LiveInterval final {
```

一个虚拟寄存器的活跃区间（闭区间，单位：指令下标）。

#### `LiveInterval::VirtualRegister`（字段）

```cpp
SizeType VirtualRegister
```

虚拟寄存器编号。

#### `LiveInterval::Start`（字段）

```cpp
SizeType Start
```

区间起点（包含）。

#### `LiveInterval::End`（字段）

```cpp
SizeType End
```

区间终点（包含）。

#### `InterferenceGraph`（类型）

```cpp
struct InterferenceGraph final {
```

冲突图（邻接表，按虚拟寄存器编号索引）。

#### `InterferenceGraph::NodeCount`（字段）

```cpp
SizeType NodeCount
```

节点数（= 最大虚拟寄存器编号 + 1）。

#### `InterferenceGraph::Neighbors`（字段）

```cpp
std::vector<std::vector<SizeType>> Neighbors
```

每个节点的邻居列表（升序、无重复）。

#### `InterferenceGraph::EdgeCount`（字段）

```cpp
SizeType EdgeCount
```

无向边数。

#### `InterferenceGraph::Adjacent`（方法）

```cpp
bool Adjacent(SizeType left, SizeType right) const noexcept
```

两个节点之间是否存在冲突边。

#### `InterferenceGraph::Degree`（方法）

```cpp
SizeType Degree(SizeType node) const noexcept
```

节点的度数；越界返回 0。

#### `RegisterAllocation`（类型）

```cpp
struct RegisterAllocation final {
```

一次寄存器分配的结果。

#### `RegisterAllocation::Registers`（字段）

```cpp
std::vector<Int32> Registers
```

按虚拟寄存器编号索引的物理寄存器编号；-1 表示溢出。

#### `RegisterAllocation::Spilled`（字段）

```cpp
std::vector<SizeType> Spilled
```

被溢出的虚拟寄存器（升序）。

#### `RegisterAllocation::RegisterCount`（字段）

```cpp
SizeType RegisterCount
```

实际使用的物理寄存器个数（编号恒为 0..RegisterCount-1）。

#### `RegisterAllocation::RegisterOf`（方法）

```cpp
Int32 RegisterOf(SizeType virtualRegister) const noexcept
```

取虚拟寄存器对应的物理寄存器；未出现或溢出返回 -1。

#### `RegisterAllocation::IsSpilled`（方法）

```cpp
bool IsSpilled(SizeType virtualRegister) const noexcept
```

虚拟寄存器是否被溢出。

#### `RegisterAllocator`（类型）

```cpp
class RegisterAllocator final {
```

寄存器分配器。

#### `RegisterAllocator::RegisterAllocator`（方法）

```cpp
RegisterAllocator()
```

构造 `RegisterAllocator`：按参数初始化实例。

#### `RegisterAllocator::BuildInterference`（方法）

```cpp
static InterferenceGraph BuildInterference( const std::vector<LiveInterval>& intervals)
```

由活跃区间建立冲突图。

#### `RegisterAllocator::LinearScan`（方法）

```cpp
static bool LinearScan(const std::vector<LiveInterval>& intervals, SizeType registerCount, RegisterAllocation& result)
```

线性扫描分配（Poletto–Sarkar）：按开始点排序；活动表满时溢出 结束最晚者。区间图上溢出数最优。

#### `RegisterAllocator::GraphColoring`（方法）

```cpp
static bool GraphColoring( const std::vector<LiveInterval>& intervals, SizeType registerCount, RegisterAllocation& result)
```

图着色分配（Chaitin–Briggs）：按当前度数与寄存器数的关系反复 化简（度 < R 的节点先入栈），必要时选择度最大的节点作为 潜在溢出者，最后逆序着色。

#### `RegisterAllocator::Validate`（方法）

```cpp
static bool Validate(const std::vector<LiveInterval>& intervals, const RegisterAllocation& allocation)
```

校验分配：区间不重叠或寄存器不同、溢出列表与 -1 一致、 寄存器编号落在 RegisterCount 内且首尾连续。

#### `RegisterAllocator::MinimumRegisters`（方法）

```cpp
static SizeType MinimumRegisters( const std::vector<LiveInterval>& intervals)
```

区间图的最少寄存器数（= 最大重叠数 = 团数）。也用作任意分配 的溢出下界：R 个寄存器对大小为 M 的团至少溢出 M-R 个区间。

## ASL/Scripting/RegisterMachine.h

#### `RegisterOpcode`（类型）

```cpp
enum class RegisterOpcode : UInt8 {
```

寄存器虚拟机的操作码。

#### `Nop`（枚举值）

```cpp
Nop = 0
```

空操作。

#### `LoadImm`（枚举值）

```cpp
LoadImm = 1
```

装入立即数。

#### `Move`（枚举值）

```cpp
Move = 2
```

寄存器复制。

#### `Add`（枚举值）

```cpp
Add = 3
```

加法。

#### `Sub`（枚举值）

```cpp
Sub = 4
```

减法。

#### `Mul`（枚举值）

```cpp
Mul = 5
```

乘法。

#### `Div`（枚举值）

```cpp
Div = 6
```

除法（整除）。

#### `Mod`（枚举值）

```cpp
Mod = 7
```

取余。

#### `Neg`（枚举值）

```cpp
Neg = 8
```

取负。

#### `Load`（枚举值）

```cpp
Load = 9
```

内存读取。

#### `Store`（枚举值）

```cpp
Store = 10
```

内存写入。

#### `Jump`（枚举值）

```cpp
Jump = 11
```

无条件跳转。

#### `JumpIfZero`（枚举值）

```cpp
JumpIfZero = 12
```

为零跳转。

#### `JumpIfNotZero`（枚举值）

```cpp
JumpIfNotZero = 13
```

非零跳转。

#### `JumpIfLess`（枚举值）

```cpp
JumpIfLess = 14
```

小于跳转。

#### `Halt`（枚举值）

```cpp
Halt = 15
```

停机。

#### `RegisterInstruction`（类型）

```cpp
struct RegisterInstruction {
```

一条寄存器指令。

#### `RegisterInstruction::Op`（字段）

```cpp
RegisterOpcode Op = RegisterOpcode::Nop
```

操作码。

#### `RegisterInstruction::Destination`（字段）

```cpp
UInt8 Destination
```

目标/第一个源寄存器。

#### `RegisterInstruction::SourceA`（字段）

```cpp
UInt8 SourceA
```

第二个源寄存器。

#### `RegisterInstruction::SourceB`（字段）

```cpp
UInt8 SourceB
```

第三个源寄存器。

#### `RegisterInstruction::Immediate`（字段）

```cpp
Int64 Immediate
```

立即数（含跳转目标序号）。

#### `RegisterMachine`（类型）

```cpp
class RegisterMachine final {
```

寄存器式虚拟机。

#### `RegisterMachine::RegisterCount`（字段）

```cpp
static constexpr Int32 RegisterCount = 32
```

寄存器数量。

#### `RegisterMachine::MemorySize`（字段）

```cpp
static constexpr SizeType MemorySize = 1u << 16
```

内存单元数量。

#### `RegisterMachine::Code`（字段）

```cpp
Collections::List<RegisterInstruction> Code
```

程序指令。

#### `RegisterMachine::Registers`（字段）

```cpp
Int64 Registers[RegisterCount] = {}
```

寄存器堆。

#### `RegisterMachine::Memory`（字段）

```cpp
Collections::List<Int64> Memory
```

内存（64 位单元）。

#### `RegisterMachine::ProgramCounter`（字段）

```cpp
Int32 ProgramCounter
```

程序计数器。

#### `RegisterMachine::Halted`（字段）

```cpp
bool Halted = false
```

是否已停机。

#### `RegisterMachine::Cycles`（字段）

```cpp
Int64 Cycles
```

已执行指令数。

#### `RegisterMachine::RegisterMachine`（方法）

```cpp
RegisterMachine()
```

构造：初始化内存。

#### `RegisterMachine::Reset`（方法）

```cpp
void Reset()
```

清除寄存器、内存与运行状态（保留程序）。

#### `RegisterMachine::RegisterValue`（方法）

```cpp
Int64 RegisterValue(Int32 index) const noexcept
```

取寄存器值（越界返回 0）。

- 参数 `index`：寄存器下标。
- 返回：值。
#### `RegisterMachine::Assemble`（方法）

```cpp
static bool Assemble(StringView text, Collections::List<RegisterInstruction>& code, String* error = nullptr)
```

汇编加载程序（支持 `标签:` 与 `;`/`#` 注释）。

- 参数 `text`：汇编文本。
- 参数 `error`：可选错误说明（含行号）。
- 返回：成功返回 true。
#### `RegisterMachine::LoadAssembly`（方法）

```cpp
bool LoadAssembly(StringView text, String* error = nullptr)
```

汇编加载到本虚拟机（替换现有程序并重置状态）。

- 参数 `text`：汇编文本。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `RegisterMachine::Run`（方法）

```cpp
bool Run(SizeType maxSteps = 1000000, String* error = nullptr)
```

执行程序。

- 参数 `maxSteps`：最大执行步数（防止死循环）。
- 参数 `error`：可选错误说明。
- 返回：正常停机或到达程序末尾返回 true。
#### `RegisterMachine::Disassemble`（方法）

```cpp
String Disassemble() const
```

反汇编为文本（每行一条）。

- 返回：汇编文本。
#### `RegisterMachine::OpcodeName`（方法）

```cpp
static String OpcodeName(RegisterOpcode op)
```

操作码转小写名称。

- 参数 `op`：操作码。
- 返回：名称。
#### `RegisterMachine::TryParseOpcode`（方法）

```cpp
static bool TryParseOpcode(StringView text, RegisterOpcode& op)
```

解析操作码。

- 参数 `text`：名称（大小写不敏感）。
- 参数 `op`：输出操作码。
- 返回：成功返回 true。
## ASL/Scripting/RegisterNameFormat.h

#### `RegisterNameFormat`（类型）

```cpp
class RegisterNameFormat final {
```

寄存器名格式化与解析工具。

#### `RegisterNameFormat::RegisterNameFormat`（方法）

```cpp
RegisterNameFormat()
```

静态类，禁止实例化。

#### `RegisterNameFormat::Format`（方法）

```cpp
static SizeType Format(UInt32 index, String& output)
```

把寄存器下标格式化为 rN 形式。

- 参数 `index`：寄存器下标。
- 参数 `output`：输出字符串（先清空）。
- 返回：输出字节数。
#### `RegisterNameFormat::Parse`（方法）

```cpp
static bool Parse(StringView name, UInt32& index)
```

解析 rN 或 RN 形式的寄存器名。

- 参数 `name`：寄存器名。
- 参数 `index`：输出寄存器下标。
- 返回：格式合法返回 true。
## ASL/Scripting/RegisterOptimizer.h

#### `RegisterOptimizer`（类型）

```cpp
class RegisterOptimizer final {
```

寄存器程序分析与窥孔优化工具。

#### `RegisterOptimizer::Stats`（类型）

```cpp
struct Stats final {
```

优化前后的变换计数。

#### `RegisterOptimizer::Stats::RemovedNops`（字段）

```cpp
SizeType RemovedNops
```

删除的 Nop 条数。

#### `RegisterOptimizer::Stats::RemovedMoves`（字段）

```cpp
SizeType RemovedMoves
```

删除的自拷贝 Move 条数。

#### `RegisterOptimizer::Stats::RemovedJumps`（字段）

```cpp
SizeType RemovedJumps
```

删除的跳转到下一条指令的跳转条数。

#### `RegisterOptimizer::Stats::ThreadedJumps`（字段）

```cpp
SizeType ThreadedJumps
```

发生目标重定向的 Jump 条数。

#### `RegisterOptimizer::Stats::Passes`（字段）

```cpp
SizeType Passes
```

执行的不动点迭代轮数（至少 1）。

#### `RegisterOptimizer::Stats::Unchanged`（方法）

```cpp
bool Unchanged() const noexcept
```

是否没有发生任何变换。

- 返回：全部删除与穿透计数为 0 时返回 true。
#### `RegisterOptimizer::Analysis`（类型）

```cpp
struct Analysis final {
```

寄存器程序静态分析结果。

#### `RegisterOptimizer::Analysis::Valid`（字段）

```cpp
bool Valid = true
```

程序是否通过合法性校验。

#### `RegisterOptimizer::Analysis::Errors`（字段）

```cpp
Collections::List<String> Errors
```

非法项错误消息。

#### `RegisterOptimizer::Analysis::Warnings`（字段）

```cpp
Collections::List<String> Warnings
```

非致命提示（空程序、不可达指令等）。

#### `RegisterOptimizer::Analysis::InstructionCount`（字段）

```cpp
SizeType InstructionCount
```

指令总数。

#### `RegisterOptimizer::Analysis::ReachableCount`（字段）

```cpp
SizeType ReachableCount
```

从入口可达的指令数。

#### `RegisterOptimizer::Analysis::UnreachableCount`（字段）

```cpp
SizeType UnreachableCount
```

不可达指令数。

#### `RegisterOptimizer::Analysis::JumpCount`（字段）

```cpp
SizeType JumpCount
```

跳转类指令数（含条件跳转）。

#### `RegisterOptimizer::Analysis::BasicBlockCount`（字段）

```cpp
SizeType BasicBlockCount
```

基本块数量。

#### `RegisterOptimizer::Analysis::MaxRegister`（字段）

```cpp
SizeType MaxRegister
```

使用到的最大寄存器编号；未使用任何寄存器时为 0。

#### `RegisterOptimizer::Analyze`（方法）

```cpp
static Analysis Analyze( const Collections::List<RegisterInstruction>& code)
```

静态分析寄存器程序。

- 参数 `code`：指令序列。
- 返回：分析结果。
#### `RegisterOptimizer::Optimize`（方法）

```cpp
static Stats Optimize(Collections::List<RegisterInstruction>& code)
```

对寄存器程序执行语义保持的窥孔优化。

- 参数 `code`：输入输出：指令序列，原地更新。
- 返回：变换统计。
#### `RegisterOptimizer::Format`（方法）

```cpp
static String Format( const Collections::List<RegisterInstruction>& code, bool addresses)
```

格式化指令序列为汇编文本。

- 参数 `code`：指令序列。
- 参数 `addresses`：是否在每行前输出 "序号: "。
- 返回：每行一条指令的文本（末尾换行）。
## ASL/Scripting/SchemeInterpreter.h

#### `SchemeKind`（类型）

```cpp
enum class SchemeKind : UInt8 {
```

Scheme 值的种类。

#### `Nil`（枚举值）

```cpp
Nil = 0
```

空表 ()。

#### `Boolean`（枚举值）

```cpp
Boolean = 1
```

布尔值 #t / #f。

#### `Number`（枚举值）

```cpp
Number = 2
```

数值（统一用双精度表示）。

#### `String`（枚举值）

```cpp
String = 3
```

字符串。

#### `Symbol`（枚举值）

```cpp
Symbol = 4
```

符号（未求值的名字）。

#### `Pair`（枚举值）

```cpp
Pair = 5
```

序对（表的基本单元）。

#### `Builtin`（枚举值）

```cpp
Builtin = 6
```

内建函数。

#### `Lambda`（枚举值）

```cpp
Lambda = 7
```

用户闭包。

#### `SchemeValue`（类型）

```cpp
struct SchemeValue {
```

一个 Scheme 值（arena 节点）。

#### `SchemeValue::Kind`（字段）

```cpp
SchemeKind Kind = SchemeKind::Nil
```

种类。

#### `SchemeValue::Boolean`（字段）

```cpp
bool Boolean = false
```

布尔值（仅 Boolean 有效）。

#### `SchemeValue::Number`（字段）

```cpp
double Number = 0.0
```

数值（仅 Number 有效）。

#### `SchemeValue::Text`（字段）

```cpp
String Text
```

符号名或字符串内容。

#### `SchemeValue::PairIndex`（字段）

```cpp
Int32 PairIndex = -1
```

序对下标（仅 Pair 有效）。

#### `SchemeValue::BuiltinIndex`（字段）

```cpp
Int32 BuiltinIndex = -1
```

内建函数编号（仅 Builtin 有效）。

#### `SchemeValue::LambdaIndex`（字段）

```cpp
Int32 LambdaIndex = -1
```

闭包下标（仅 Lambda 有效）。

#### `SchemeInterpreter`（类型）

```cpp
class SchemeInterpreter final {
```

Scheme 解释器。

#### `SchemeInterpreter::DefaultStepLimit`（字段）

```cpp
static constexpr SizeType DefaultStepLimit = 200000
```

默认步数上限。

#### `SchemeInterpreter::MaxDepth`（字段）

```cpp
static constexpr Int32 MaxDepth = 400
```

默认递归深度上限。

#### `SchemeInterpreter::SchemeInterpreter`（方法）

```cpp
SchemeInterpreter()
```

构造空解释器（全局环境与内建函数已就绪）。

#### `SchemeInterpreter::Clear`（方法）

```cpp
void Clear()
```

重置 arena、全局环境与输出。

#### `SchemeInterpreter::SetStepLimit`（方法）

```cpp
void SetStepLimit(SizeType limit) noexcept
```

设置步数上限。

- 参数 `limit`：上限；0 表示立即失败。
#### `SchemeInterpreter::Steps`（方法）

```cpp
SizeType Steps() const noexcept
```

已执行步数。

- 返回：步数。
#### `SchemeInterpreter::Output`（方法）

```cpp
const String& Output() const noexcept
```

被 display / newline 写入的输出。

- 返回：输出文本。
#### `SchemeInterpreter::MakeNil`（方法）

```cpp
Int32 MakeNil()
```

构造空表值。

- 返回：值句柄。
#### `SchemeInterpreter::MakeBoolean`（方法）

```cpp
Int32 MakeBoolean(bool value)
```

构造布尔值。

- 参数 `value`：取值。
- 返回：值句柄。
#### `SchemeInterpreter::MakeNumber`（方法）

```cpp
Int32 MakeNumber(double value)
```

构造数值。

- 参数 `value`：数值。
- 返回：值句柄。
#### `SchemeInterpreter::MakeString`（方法）

```cpp
Int32 MakeString(const String& text)
```

构造字符串。

- 参数 `text`：内容。
- 返回：值句柄。
#### `SchemeInterpreter::Intern`（方法）

```cpp
Int32 Intern(StringView name)
```

构造/复用符号（同名字符串返回同一句柄，保证 eq? 语义）。

- 参数 `name`：符号名。
- 返回：值句柄。
#### `SchemeInterpreter::Cons`（方法）

```cpp
Int32 Cons(Int32 head, Int32 tail)
```

构造序对。

- 参数 `head`：head 值句柄。
- 参数 `tail`：tail 值句柄。
- 返回：值句柄。
#### `SchemeInterpreter::KindOf`（方法）

```cpp
SchemeKind KindOf(Int32 value) const
```

查询值种类。

- 参数 `value`：值句柄。
- 返回：种类；句柄非法时返回 Nil。
#### `SchemeInterpreter::NumberValue`（方法）

```cpp
double NumberValue(Int32 value) const
```

读数值。

- 参数 `value`：值句柄。
- 返回：数值；类型不符返回 0。
#### `SchemeInterpreter::Evaluate`（方法）

```cpp
bool Evaluate(StringView source, String* error = nullptr)
```

求值一段源码（可含多个顶层表达式，按顺序求值，返回最后一个）。

- 参数 `source`：源码。
- 参数 `error`：可选错误说明（含行号）。
- 返回：成功返回 true；失败时 给出原因。
#### `SchemeInterpreter::EvaluateValue`（方法）

```cpp
Int32 EvaluateValue(StringView source, String* error = nullptr)
```

求值源码并返回最后一个表达式的值句柄。

- 参数 `source`：源码。
- 参数 `error`：可选错误说明。
- 返回：值句柄；失败返回 -1。
#### `SchemeInterpreter::EvaluateNumber`（方法）

```cpp
bool EvaluateNumber(StringView source, double& value, String* error = nullptr)
```

求值源码并要求结果为数值。

- 参数 `source`：源码。
- 参数 `value`：输出数值。
- 参数 `error`：可选错误说明。
- 返回：成功返回 true。
#### `SchemeInterpreter::ToText`（方法）

```cpp
String ToText(Int32 value) const
```

把值打印成 Scheme 文本形式。

- 参数 `value`：值句柄。
- 返回：文本；句柄非法时返回占位文本 #invalid。
## ASL/Scripting/ScriptAssert.h

#### `ScriptAssert`（类型）

```cpp
class ScriptAssert final {
```

脚本断言运行器：注册断言宿主函数并汇总结果。

#### `ScriptAssert::Report`（类型）

```cpp
struct Report final {
```

一次脚本运行的断言报告。

#### `ScriptAssert::Report::Success`（字段）

```cpp
bool Success = true
```

是否全部通过（无断言失败且无脚本错误）。

#### `ScriptAssert::Report::Assertions`（字段）

```cpp
SizeType Assertions
```

执行的断言总数（assert / assertEq / fail 均计数）。

#### `ScriptAssert::Report::Failures`（字段）

```cpp
Collections::List<String> Failures
```

失败消息列表（按发生顺序）。

#### `ScriptAssert::Report::Output`（字段）

```cpp
String Output
```

脚本打印输出。

#### `ScriptAssert::Report::ScriptError`（字段）

```cpp
String ScriptError
```

脚本编译或运行错误；无错误时为空。

#### `ScriptAssert::Report::FailureCount`（方法）

```cpp
SizeType FailureCount() const noexcept
```

失败断言条数。

- 返回：Failures 列表长度。
#### `ScriptAssert::ScriptAssert`（方法）

```cpp
ScriptAssert()
```

构造运行器并在内部引擎注册断言宿主函数。

#### `ScriptAssert::Engine`（方法）

```cpp
ScriptEngine& Engine() noexcept
```

取底层脚本引擎（可预设全局变量）。

- 返回：脚本引擎引用。
#### `ScriptAssert::Engine`（方法）

```cpp
const ScriptEngine& Engine() const noexcept
```

取底层脚本引擎（只读）。

- 返回：脚本引擎常量引用。
#### `ScriptAssert::Run`（方法）

```cpp
Report Run(StringView source, ScriptLanguage language = ScriptLanguage::JavaScript)
```

运行一段脚本并返回断言报告。

- 参数 `source`：脚本源码。
- 参数 `language`：语言前端，默认 JavaScript。
- 返回：本次运行的报告。
#### `ScriptAssert::ResetSession`（方法）

```cpp
void ResetSession()
```

重建空白会话（重新注册断言函数，清空报告与全局状态）。

#### `ScriptAssert::FormatReport`（方法）

```cpp
static String FormatReport(const Report& report)
```

格式化报告为多行文本。

- 参数 `report`：断言报告。
- 返回："assertions: A, failures: F" 汇总行 + 每条失败 + 可选脚本错误。
#### `ScriptAssert::LastReport`（方法）

```cpp
Report LastReport() const
```

取最近一次运行的状态（不含历史）。

- 返回：内部报告副本。
## ASL/Scripting/ScriptBatchRunner.h

#### `ScriptBatchRunner`（类型）

```cpp
class ScriptBatchRunner final {
```

脚本批处理运行器。

#### `ScriptBatchRunner::Item`（类型）

```cpp
struct Item final {
```

一条待执行脚本。

#### `ScriptBatchRunner::Item::Name`（字段）

```cpp
String Name
```

条目名称（用于结果标识）。

#### `ScriptBatchRunner::Item::Source`（字段）

```cpp
String Source
```

脚本源码。

#### `ScriptBatchRunner::Item::Language`（字段）

```cpp
ScriptLanguage Language = ScriptLanguage::JavaScript
```

语言前端。

#### `ScriptBatchRunner::ItemResult`（类型）

```cpp
struct ItemResult final {
```

单条脚本的执行结果。

#### `ScriptBatchRunner::ItemResult::Name`（字段）

```cpp
String Name
```

条目名称。

#### `ScriptBatchRunner::ItemResult::Success`（字段）

```cpp
bool Success = false
```

是否成功。

#### `ScriptBatchRunner::ItemResult::Output`（字段）

```cpp
String Output
```

脚本 print 输出。

#### `ScriptBatchRunner::ItemResult::Value`（字段）

```cpp
String Value
```

返回值文本；undefined 或失败时为空。

#### `ScriptBatchRunner::ItemResult::Error`（字段）

```cpp
String Error
```

编译或运行错误消息。

#### `ScriptBatchRunner::Options`（类型）

```cpp
struct Options final {
```

批处理运行选项。

#### `ScriptBatchRunner::Options::StopOnError`（字段）

```cpp
bool StopOnError = false
```

遇失败是否立即停止后续条目。

#### `ScriptBatchRunner::Options::Isolated`（字段）

```cpp
bool Isolated = false
```

每条脚本是否在独立的新引擎中运行。

#### `ScriptBatchRunner::Summary`（类型）

```cpp
struct Summary final {
```

批处理汇总统计。

#### `ScriptBatchRunner::Summary::Total`（字段）

```cpp
SizeType Total
```

实际尝试执行的条目数（含失败条目）。

#### `ScriptBatchRunner::Summary::Passed`（字段）

```cpp
SizeType Passed
```

成功条目数。

#### `ScriptBatchRunner::Summary::Failed`（字段）

```cpp
SizeType Failed
```

失败条目数。

#### `ScriptBatchRunner::Summary::Skipped`（字段）

```cpp
SizeType Skipped
```

因 StopOnError 未执行的条目数。

#### `ScriptBatchRunner::Summary::AllPassed`（方法）

```cpp
bool AllPassed() const noexcept
```

是否全部尝试条目均成功。

- 返回：Failed == 0 返回 true。
#### `ScriptBatchRunner::Engine`（方法）

```cpp
ScriptEngine& Engine() noexcept
```

取可用的脚本引擎（非隔离模式下用于预设全局或宿主函数）。

- 返回：脚本引擎引用。
#### `ScriptBatchRunner::Engine`（方法）

```cpp
const ScriptEngine& Engine() const noexcept
```

取脚本引擎（只读）。

- 返回：脚本引擎常量引用。
#### `ScriptBatchRunner::RunItem`（方法）

```cpp
ItemResult RunItem(const Item& item, bool isolated)
```

执行单条脚本。

- 参数 `item`：脚本条目。
- 参数 `isolated`：是否在全新引擎中执行且不保留其状态。
- 返回：执行结果。
#### `ScriptBatchRunner::RunAll`（方法）

```cpp
Summary RunAll(const Collections::List<Item>& items, const Options& options, Collections::List<ItemResult>& results)
```

顺序执行一组脚本。

- 参数 `items`：脚本列表。
- 参数 `options`：运行选项。
- 参数 `results`：输出：按执行顺序写入各条目结果。
- 返回：汇总统计。
#### `ScriptBatchRunner::Format`（方法）

```cpp
static String Format(const Summary& summary, const Collections::List<ItemResult>& results)
```

格式化批处理报告为多行文本。

- 参数 `summary`：汇总统计。
- 参数 `results`：各条目结果。
- 返回：逐条结论 + 汇总行。
## ASL/Scripting/ScriptBenchmark.h

#### `ScriptBenchmark`（类型）

```cpp
class ScriptBenchmark final {
```

脚本微基准运行器。

#### `ScriptBenchmark::Options`（类型）

```cpp
struct Options final {
```

基准运行选项。

#### `ScriptBenchmark::Options::Warmup`（字段）

```cpp
SizeType Warmup = 1
```

预热迭代次数（不计入统计）。

#### `ScriptBenchmark::Options::Iterations`（字段）

```cpp
SizeType Iterations = 5
```

计时迭代次数。

#### `ScriptBenchmark::Options::MaxSteps`（字段）

```cpp
SizeType MaxSteps = 1000000
```

每次迭代的最大 VM 步数。

#### `ScriptBenchmark::RunResult`（类型）

```cpp
struct RunResult final {
```

单条用例的计时结果。

#### `ScriptBenchmark::RunResult::Name`（字段）

```cpp
String Name
```

用例名称。

#### `ScriptBenchmark::RunResult::Success`（字段）

```cpp
bool Success = false
```

全部迭代是否成功。

#### `ScriptBenchmark::RunResult::Error`（字段）

```cpp
String Error
```

失败原因（编译 / 运行错误）。

#### `ScriptBenchmark::RunResult::Iterations`（字段）

```cpp
SizeType Iterations
```

实际完成的计时迭代次数。

#### `ScriptBenchmark::RunResult::TotalMs`（字段）

```cpp
Float64 TotalMs = 0.0
```

计时迭代总耗时（毫秒）。

#### `ScriptBenchmark::RunResult::MinMs`（字段）

```cpp
Float64 MinMs = 0.0
```

单次最短耗时（毫秒）。

#### `ScriptBenchmark::RunResult::MeanMs`（字段）

```cpp
Float64 MeanMs = 0.0
```

单次平均耗时（毫秒）。

#### `ScriptBenchmark::RunResult::MedianMs`（字段）

```cpp
Float64 MedianMs = 0.0
```

单次中位耗时（毫秒）。

#### `ScriptBenchmark::RunResult::MaxMs`（字段）

```cpp
Float64 MaxMs = 0.0
```

单次最长耗时（毫秒）。

#### `ScriptBenchmark::RunResult::Output`（字段）

```cpp
String Output
```

最后一次迭代的脚本 print 输出。

#### `ScriptBenchmark::Case`（类型）

```cpp
struct Case final {
```

一条基准用例定义。

#### `ScriptBenchmark::Case::Name`（字段）

```cpp
String Name
```

用例名称。

#### `ScriptBenchmark::Case::Source`（字段）

```cpp
String Source
```

脚本源码。

#### `ScriptBenchmark::Case::Language`（字段）

```cpp
ScriptLanguage Language = ScriptLanguage::JavaScript
```

语言前端。

#### `ScriptBenchmark::SuiteResult`（类型）

```cpp
struct SuiteResult final {
```

一组用例的执行结果。

#### `ScriptBenchmark::SuiteResult::AllSuccess`（字段）

```cpp
bool AllSuccess = true
```

是否全部用例成功。

#### `ScriptBenchmark::SuiteResult::Results`（字段）

```cpp
Collections::List<RunResult> Results
```

各用例结果（与输入顺序一致）。

#### `ScriptBenchmark::SuiteResult::TotalMs`（字段）

```cpp
Float64 TotalMs = 0.0
```

全部用例累计计时耗时（毫秒）。

#### `ScriptBenchmark::Engine`（方法）

```cpp
ScriptEngine& Engine() noexcept
```

取内部脚本引擎（用于预设全局变量或宿主函数）。

- 返回：脚本引擎引用。
#### `ScriptBenchmark::Engine`（方法）

```cpp
const ScriptEngine& Engine() const noexcept
```

取内部脚本引擎（只读）。

- 返回：脚本引擎常量引用。
#### `ScriptBenchmark::Run`（方法）

```cpp
RunResult Run(const String& name, StringView source, const Options& options, ScriptLanguage language = ScriptLanguage::JavaScript)
```

运行单条基准用例。

- 参数 `name`：用例名称。
- 参数 `source`：脚本源码。
- 参数 `options`：运行选项。
- 参数 `language`：语言前端。
- 返回：计时结果。
#### `ScriptBenchmark::RunAll`（方法）

```cpp
SuiteResult RunAll(const Collections::List<Case>& cases, const Options& options)
```

按顺序运行一组用例。

- 参数 `cases`：用例列表。
- 参数 `options`：运行选项。
- 返回：汇总结果。
#### `ScriptBenchmark::Format`（方法）

```cpp
static String Format(const RunResult& result)
```

格式化单条结果（一行）。

- 参数 `result`：计时结果。
- 返回：描述文本。
#### `ScriptBenchmark::FormatSuite`（方法）

```cpp
static String FormatSuite(const SuiteResult& suite)
```

格式化整组结果（逐行）。

- 参数 `suite`：汇总结果。
- 返回：多行描述文本。
## ASL/Scripting/ScriptConstantPool.h

#### `ScriptConstantPool`（类型）

```cpp
class ScriptConstantPool final {
```

脚本常量池去重注册工具。

#### `ScriptConstantPool::ScriptConstantPool`（方法）

```cpp
ScriptConstantPool()
```

静态类，禁止实例化。

#### `ScriptConstantPool::Register`（方法）

```cpp
static bool Register(String& pool, StringView value, UInt32& index)
```

在以换行分隔的常量池中查找或追加字符串常量。

- 参数 `pool`：常量池文本引用，新增时追加一行。
- 参数 `value`：待注册常量。
- 参数 `index`：输出常量下标（从 0 开始）。
- 返回：注册成功返回 true；常量包含换行时返回 false。
## ASL/Scripting/ScriptDiagnosticFormatter.h

#### `ScriptDiagnosticFormatter`（类型）

```cpp
class ScriptDiagnosticFormatter final {
```

脚本诊断文本格式化器。

#### `ScriptDiagnosticFormatter::FormatOptions`（类型）

```cpp
struct FormatOptions final {
```

格式化选项。

#### `ScriptDiagnosticFormatter::FormatOptions::IncludeSource`（字段）

```cpp
bool IncludeSource = true
```

是否附带源码摘录与脱字符指示行。

#### `ScriptDiagnosticFormatter::FormatOptions::IncludeSummary`（字段）

```cpp
bool IncludeSummary = true
```

是否在末尾追加总数/显示数摘要行。

#### `ScriptDiagnosticFormatter::FormatOptions::Context`（字段）

```cpp
SizeType Context = 40
```

摘录围绕目标列保留的最大字符数。

#### `ScriptDiagnosticFormatter::FormatOptions::MaxDiagnostics`（字段）

```cpp
SizeType MaxDiagnostics
```

最多显示的诊断条数；0 表示不限制。

#### `ScriptDiagnosticFormatter::Format`（方法）

```cpp
static String Format(StringView source, const Collections::List<ScriptDiagnostic>& diagnostics, const FormatOptions& options)
```

以默认格式渲染诊断列表。

- 参数 `source`：对应源码文本。
- 参数 `diagnostics`：诊断列表。
- 参数 `options`：格式化选项。
- 返回：格式化文本；无诊断时为空串。
#### `ScriptDiagnosticFormatter::FormatModule`（方法）

```cpp
static String FormatModule(const ScriptModule& module, StringView source, const FormatOptions& options)
```

渲染编译模块自带的诊断列表。

- 参数 `module`：编译产物。
- 参数 `source`：对应源码文本。
- 参数 `options`：格式化选项。
- 返回：格式化文本；无诊断时为空串。
#### `ScriptDiagnosticFormatter::Format`（方法）

```cpp
static String Format(StringView source, const Collections::List<ScriptDiagnostic>& diagnostics)
```

以默认选项渲染诊断列表。

- 参数 `source`：对应源码文本。
- 参数 `diagnostics`：诊断列表。
- 返回：格式化文本；无诊断时为空串。
#### `ScriptDiagnosticFormatter::FormatModule`（方法）

```cpp
static String FormatModule(const ScriptModule& module, StringView source)
```

以默认选项渲染编译模块诊断。

- 参数 `module`：编译产物。
- 参数 `source`：对应源码文本。
- 返回：格式化文本；无诊断时为空串。
#### `ScriptDiagnosticFormatter::Compact`（方法）

```cpp
static String Compact(const Collections::List<ScriptDiagnostic>& diagnostics, SizeType maxDiagnostics = 0)
```

紧凑单行格式："行:列: 消息"，逐行输出。

- 参数 `diagnostics`：诊断列表。
- 参数 `maxDiagnostics`：最多显示条数；0 表示不限制。
- 返回：每行一条诊断的文本；无诊断时为空串。
#### `ScriptDiagnosticFormatter::FirstLine`（方法）

```cpp
static String FirstLine( const Collections::List<ScriptDiagnostic>& diagnostics)
```

取首条诊断的紧凑文本（无诊断时返回空串）。

- 参数 `diagnostics`：诊断列表。
- 返回："行:列: 消息"；无诊断时为空串。
## ASL/Scripting/ScriptEngine.h

#### `ScriptLanguage`（类型）

```cpp
enum class ScriptLanguage : UInt8 {
```

脚本语言前端。

#### `JavaScript`（枚举值）

```cpp
JavaScript = 0
```

JavaScript 子集。

#### `TypeScript`（枚举值）

```cpp
TypeScript = 1
```

TypeScript 子集（类型注解擦除 + 可选静态类型检查）。

#### `Lua`（枚举值）

```cpp
Lua = 2
```

Lua 子集。

#### `Brainfuck`（枚举值）

```cpp
Brainfuck = 3
```

Brainfuck（解释执行；Run 直接产出输出文本）。

#### `Python`（枚举值）

```cpp
Python = 4
```

Python 3 子集（缩进块 + 共用字节码后端）。

#### `ScriptResult`（类型）

```cpp
struct ScriptResult final {
```

一次执行的结果。

#### `ScriptResult::Success`（字段）

```cpp
bool Success = false
```

编译与执行是否全部成功。

#### `ScriptResult::Value`（字段）

```cpp
ScriptValue Value
```

脚本最后一个表达式 / return 的值。

#### `ScriptResult::Error`（字段）

```cpp
String Error
```

失败原因（编译失败为诊断摘要，运行失败为 VM 错误）。

#### `ScriptResult::Output`（字段）

```cpp
String Output
```

脚本 print 产生的输出。

#### `ScriptResult::Diagnostics`（字段）

```cpp
Collections::List<ScriptDiagnostic> Diagnostics
```

编译诊断。

#### `ScriptEngine`（类型）

```cpp
class ScriptEngine final {
```

脚本引擎：持有运行时状态、宿主函数与编译选项。

#### `ScriptEngine::ScriptEngine`（方法）

```cpp
ScriptEngine()
```

构造引擎并安装内建函数。

#### `ScriptEngine::Runtime`（方法）

```cpp
ScriptRuntime& Runtime() noexcept
```

取运行时状态（用于构造数组 / 对象等复合值）。

- 返回：运行时引用。
#### `ScriptEngine::Runtime`（方法）

```cpp
const ScriptRuntime& Runtime() const noexcept
```

取运行时状态（只读）。

- 返回：运行时常量引用。
#### `ScriptEngine::SetGlobal`（方法）

```cpp
void SetGlobal(const StringView& name, const ScriptValue& value)
```

设置宿主全局变量。

- 参数 `name`：变量名。
- 参数 `value`：值。
#### `ScriptEngine::GetGlobal`（方法）

```cpp
ScriptValue GetGlobal(const StringView& name) const
```

读取全局变量。

- 参数 `name`：变量名。
- 返回：变量值。
#### `ScriptEngine::GlobalNames`（方法）

```cpp
std::vector<String> GlobalNames() const
```

枚举全部全局名（内建 + 脚本 + 宿主注册）。

- 返回：名字列表（创建顺序）。
#### `ScriptEngine::HasGlobal`（方法）

```cpp
bool HasGlobal(const StringView& name) const
```

是否存在指定全局。

- 参数 `name`：名字。
- 返回：存在返回 true。
#### `ScriptEngine::RemoveGlobal`（方法）

```cpp
bool RemoveGlobal(const StringView& name)
```

删除指定全局（内建函数同样可删）。

- 参数 `name`：名字。
- 返回：删除成功返回 true。
#### `ScriptEngine::RegisterFunction`（方法）

```cpp
void RegisterFunction(const StringView& name, HostFunction function)
```

注册宿主函数，脚本可直接调用。

- 参数 `name`：脚本可见的名字。
- 参数 `function`：C++ 回调。
#### `ScriptEngine::RegisterNative`（方法）

```cpp
void RegisterNative(const StringView& name, NativeCallback callback, void* context = nullptr)
```

注册零类型擦除的原生函数（避免 Delegate 的间接调用）。

- 参数 `name`：脚本可见的名字。
- 参数 `callback`：函数指针。
- 参数 `context`：宿主上下文，可为 nullptr。
#### `ScriptEngine::SetTypeChecking`（方法）

```cpp
void SetTypeChecking(bool enabled) noexcept
```

开关 TypeScript 静态类型检查。

- 参数 `enabled`：是否启用。
#### `ScriptEngine::SetExecutionMode`（方法）

```cpp
void SetExecutionMode(ScriptExecutionMode mode) noexcept
```

设置脚本执行模式（一般 / 优化）。

- 参数 `mode`：执行模式，默认 `General`。
- 说明：`General` 只做静态优化与解释执行，无运行期插装、不申请可执行页； `Optimized` 启用回边插装、热点循环 x86-64 机器码 JIT、数值类型守卫 与守卫失败回退。两种模式对受支持脚本产生完全相同的结果。
#### `ScriptEngine::ExecutionMode`（方法）

```cpp
ScriptExecutionMode ExecutionMode() const noexcept
```

读取当前脚本执行模式。

- 返回：执行模式。
#### `ScriptEngine::SetJitHotThreshold`（方法）

```cpp
void SetJitHotThreshold(UInt32 threshold) noexcept
```

设置优化模式下触发循环 JIT 的回边命中阈值。

- 参数 `threshold`：阈值，默认 256；0 按 1 处理。
#### `ScriptEngine::JitHotThreshold`（方法）

```cpp
UInt32 JitHotThreshold() const noexcept
```

读取循环 JIT 热点阈值。

- 返回：阈值。
#### `ScriptEngine::SetJitMaxDeopts`（方法）

```cpp
void SetJitMaxDeopts(UInt32 count) noexcept
```

设置入口类型守卫连续失败多少次后禁用该循环的 JIT。

- 参数 `count`：上限，默认 4。
#### `ScriptEngine::JitStatistics`（方法）

```cpp
const ScriptJitStatistics& JitStatistics() const noexcept
```

读取优化模式的 JIT / 插装统计。

- 返回：统计引用。
#### `ScriptEngine::ResetJitCache`（方法）

```cpp
void ResetJitCache() noexcept
```

清空 JIT 代码缓存与统计（下次执行重新插装、重新编译）。

#### `ScriptEngine::SetGarbageCollectorEnabled`（方法）

```cpp
void SetGarbageCollectorEnabled(bool enabled, UInt64 threshold = 65536) noexcept
```

启用或关闭脚本堆垃圾回收（标记-清除 + 空闲槽复用 + 压缩）。

- 参数 `enabled`：启用为 true；默认关闭（池只追加，行为与旧版一致）。
- 参数 `threshold`：自动回收阈值（累计分配次数，0 表示只允许显式回收）。
- 说明：启用后，数组 / 对象 / 函数 / 闭包环境里不可达的槽会被回收复用，池容量随之压缩。 宿主持有的句柄（回调、绑定对象等）必须先 `PinValue`，否则槽位被复用后 宿主会读到不相干的对象。
#### `ScriptEngine::GarbageCollectorEnabled`（方法）

```cpp
bool GarbageCollectorEnabled() const noexcept
```

垃圾回收是否启用。

- 返回：启用时返回 true。
#### `ScriptEngine::CollectGarbage`（方法）

```cpp
bool CollectGarbage()
```

立即执行一轮标记-清除（未启用 GC 时返回 false）。

- 返回：执行了回收返回 true。
#### `ScriptEngine::PinValue`（方法）

```cpp
void PinValue(const ScriptValue& value)
```

把值固定为 GC 根（宿主持有句柄时必须调用）。

- 参数 `value`：要固定的值。
#### `ScriptEngine::UnpinValue`（方法）

```cpp
void UnpinValue(const ScriptValue& value)
```

取消固定。

- 参数 `value`：要取消固定的值。
#### `ScriptEngine::GcStatistics`（方法）

```cpp
const ScriptRuntime::ScriptGcStatistics& GcStatistics() const noexcept
```

垃圾回收统计。

- 返回：统计引用。
#### `ScriptEngine::SetMaxSteps`（方法）

```cpp
void SetMaxSteps(SizeType limit) noexcept
```

设置单次执行的最大指令数。

- 参数 `limit`：步数上限。
#### `ScriptEngine::SetHotPathProfiling`（方法）

```cpp
void SetHotPathProfiling(bool enabled, UInt32 threshold = 1024) noexcept
```

开关执行期热点采样（基本块命中 / 回边）。

- 参数 `enabled`：是否启用。
- 参数 `threshold`：判定"热块"的执行次数阈值。
- 说明：默认关闭，关闭时 VM 主循环只有一次布尔判断，不分配任何采样表。 打开后每次 Execute 会给出按基本块聚合的执行次数与回边次数， 是后续局部 JIT / 预解码的输入，而不改变执行语义。
#### `ScriptEngine::HotPathReport`（方法）

```cpp
const ScriptHotPathReport& HotPathReport() const noexcept
```

最近一次执行的热点报告（未启用采样时为空）。

- 返回：热点报告。
#### `ScriptEngine::Output`（方法）

```cpp
const String& Output() const noexcept
```

取脚本输出。

- 返回：print 累积的文本。
#### `ScriptEngine::ClearOutput`（方法）

```cpp
void ClearOutput()
```

清空脚本输出。

#### `ScriptEngine::Compile`（方法）

```cpp
ScriptModule Compile(ScriptLanguage language, const StringView& source) const
```

把源码编译为可缓存的字节码模块。

- 参数 `language`：语言前端。
- 参数 `source`：源码文本。
- 返回：编译产物；Success 表示无诊断错误。
#### `ScriptEngine::Execute`（方法）

```cpp
bool Execute(const ScriptModule& module, ScriptResult& result)
```

执行已编译的模块。

- 参数 `module`：编译产物。
- 参数 `result`：执行结果。
- 返回：是否成功。
#### `ScriptEngine::Invoke`（方法）

```cpp
bool Invoke(const ScriptModule& module, const ScriptValue& function, const std::vector<ScriptValue>& arguments, ScriptResult& result)
```

调用脚本函数（宿主 → 脚本）。典型用途：把 GUI 事件、定时器、 网络回调送回脚本闭包。

- 参数 `module`：该函数所属的编译产物（闭包自带函数体时可传空模块）。
- 参数 `function`：函数值（由脚本返回或存入宿主变量）。
- 参数 `arguments`：实参数组。
- 参数 `result`：执行结果（Value 为返回值）。
- 返回：是否成功。
- 说明：允许在脚本执行期间嵌套调用（VM 会保存并恢复外层栈与调用帧）， 因此窗口消息循环里直接派发点击是安全的。
#### `ScriptEngine::Invoke`（方法）

```cpp
bool Invoke(const ScriptModule& module, const ScriptValue& function, ScriptResult& result)
```

调用脚本函数（无参便捷重载）。

- 参数 `module`：编译产物。
- 参数 `function`：函数值。
- 参数 `result`：执行结果。
- 返回：是否成功。
#### `ScriptEngine::InvokeByName`（方法）

```cpp
bool InvokeByName(const ScriptModule& module, const StringView& name, const std::vector<ScriptValue>& arguments, ScriptResult& result)
```

按全局名调用脚本函数（宿主事件 → 脚本入口的常用形式）。

- 参数 `module`：该函数所属的编译产物。
- 参数 `name`：全局函数名。
- 参数 `arguments`：实参数组。
- 参数 `result`：执行结果（Value 为返回值）。
- 返回：名字存在且可调用并执行成功时 true。
#### `ScriptEngine::InvokeByName`（方法）

```cpp
bool InvokeByName(const ScriptModule& module, const StringView& name, ScriptResult& result)
```

按全局名调用无参脚本函数。

- 参数 `module`：编译产物。
- 参数 `name`：全局函数名。
- 参数 `result`：执行结果。
- 返回：是否成功。
#### `ScriptEngine::Run`（方法）

```cpp
bool Run(ScriptLanguage language, const StringView& source, ScriptResult& result)
```

编译并立即执行（便捷入口）。

- 参数 `language`：语言前端。
- 参数 `source`：源码文本。
- 参数 `result`：执行结果。
- 返回：是否成功。
#### `ScriptEngine::RunBrainfuck`（方法）

```cpp
bool RunBrainfuck(const StringView& program, const StringView& input, ScriptResult& result)
```

直接解释一段 Brainfuck（附加语言入口，非字节码 VM 路径）。

- 参数 `program`：程序文本。
- 参数 `input`：输入文本（',' 读取）。
- 参数 `result`：执行结果；Output 为程序输出。
- 返回：成功返回 true。
## ASL/Scripting/ScriptJit.h

#### `AslScriptJitAppendRepeat`（方法）

```cpp
inline void AslScriptJitAppendRepeat(void* buffer, const char* data, UInt64 length, UInt64 repeat)
```

原生代码调用的字符串批量追加助手：把字面量重复追加 `repeat` 轮。

- 参数 `buffer`：唯一持有的字符串缓冲（虚拟机入口守卫负责写时复制）。
- 参数 `data`：字面量字节。
- 参数 `length`：单轮追加长度。
- 参数 `repeat`：重复轮数。
- 说明：由原生代码按绝对地址直接调用（与 C 调用约定一致）；函数不触碰任何脚本堆结构， 因此不需要 GC 安全点。
#### `ScriptExecutionMode`（类型）

```cpp
enum class ScriptExecutionMode : UInt8 {
```

脚本执行模式。

#### `General`（枚举值）

```cpp
General = 0
```

一般脚本：只做静态优化与解释执行，无运行期插装与 JIT。

#### `Optimized`（枚举值）

```cpp
Optimized = 1
```

优化脚本：回边插装 + 热点循环机器码 JIT + 类型守卫与回退。

#### `ScriptJitStatistics`（类型）

```cpp
struct ScriptJitStatistics final {
```

优化模式的 JIT / 插装运行统计。

#### `ScriptJitStatistics::InstrumentedBackEdges`（字段）

```cpp
UInt64 InstrumentedBackEdges
```

解释器在回边处记录的插装命中次数（每条回边一次）。

#### `ScriptJitStatistics::CompiledLoops`（字段）

```cpp
UInt64 CompiledLoops
```

成功编译并加入缓存的循环数量。

#### `ScriptJitStatistics::Avx2CompiledLoops`（字段）

```cpp
UInt64 Avx2CompiledLoops
```

其中使用 AVX2/VEX 路径编译的循环数量。

#### `ScriptJitStatistics::UnsupportedLoops`（字段）

```cpp
UInt64 UnsupportedLoops
```

因超出受支持指令集而放弃编译的循环尝试次数。

#### `ScriptJitStatistics::NativeInvocations`（字段）

```cpp
UInt64 NativeInvocations
```

成功进入原生机器码执行的次数。

#### `ScriptJitStatistics::NativeExits`（字段）

```cpp
UInt64 NativeExits
```

原生循环正常退出（条件不满足、break 等）的次数。

#### `ScriptJitStatistics::NativeYields`（字段）

```cpp
UInt64 NativeYields
```

原生循环因接近步数预算而让出回解释器的次数。

#### `ScriptJitStatistics::NativeDeopts`（字段）

```cpp
UInt64 NativeDeopts
```

入口数值守卫失败而回退解释器的次数。

#### `ScriptJitStatistics::CompiledBytes`（字段）

```cpp
UInt64 CompiledBytes
```

已缓存的原生代码总字节数。

#### `ScriptJitStatistics::CompiledFunctions`（字段）

```cpp
UInt64 CompiledFunctions
```

成功编译为原生代码的数值函数数量。

#### `ScriptJitStatistics::FunctionInvocations`（字段）

```cpp
UInt64 FunctionInvocations
```

数值函数被原生执行的次数。

#### `ScriptJitStatistics::Reset`（方法）

```cpp
void Reset() noexcept
```

把全部统计清零。

#### `ScriptJitCallFrame`（类型）

```cpp
struct ScriptJitCallFrame final {
```

生成代码与运行时之间的调用帧：槽快照、常量池、退出位置与预算。

#### `ScriptJitCallFrame::Slots`（字段）

```cpp
Float64* Slots = nullptr
```

数值槽快照数组（局部槽在前、全局槽在后）。

#### `ScriptJitCallFrame::Constants`（字段）

```cpp
const Float64* Constants = nullptr
```

常量池（双精度数组；索引 0/1/2 固定为 0.0 / 1.0 / 符号位掩码）。

#### `ScriptJitCallFrame::ExitIp`（字段）

```cpp
Int64 ExitIp
```

输出：退出到的字节码 IP；-1 表示因预算临近而让出。

#### `ScriptJitCallFrame::StepsConsumed`（字段）

```cpp
UInt64 StepsConsumed
```

输出：本次原生执行消耗的字节码指令步数。

#### `ScriptJitCallFrame::StepLimit`（字段）

```cpp
UInt64 StepLimit
```

输入：本次原生执行允许消耗的步数上限（不超过剩余预算）。

#### `ScriptJitCallFrame::FieldValues`（字段）

```cpp
const ScriptValue** FieldValues = nullptr
```

对象字段值地址表（入口守卫解析；每个绑定一格）。

#### `ScriptJitCallFrame::ArrayItems`（字段）

```cpp
const ScriptValue** ArrayItems = nullptr
```

数组元素首地址表（入口守卫解析；每个数组槽一格）。

#### `ScriptJitCallFrame::CaptureCells`（字段）

```cpp
const ScriptValue** CaptureCells = nullptr
```

捕获单元地址表（内联闭包用；每个内联绑定占用连续若干格）。

#### `ScriptJitCallFrame::StringBuffers`（字段）

```cpp
void** StringBuffers = nullptr
```

字符串追加缓冲表（追加循环用；每格一个唯一持有的字符串缓冲）。

#### `ScriptJitCallFrame::StringData`（字段）

```cpp
const char** StringData = nullptr
```

字符串追加字面量的字节首地址表（追加循环用）。

#### `ScriptJitLoopFunction`（别名）

```cpp
using ScriptJitLoopFunction = Int64 (*)(ScriptJitCallFrame*)
```

原生循环函数指针签名（参数为调用帧，返回值为退出 IP，-1 表示因预算临近让出）。

#### `ScriptJitBlock`（类型）

```cpp
struct ScriptJitBlock final {
```

一个已编译循环的描述：原生代码、常量池、槽清单与结构校验信息。

#### `ScriptJitBlock::Code`（字段）

```cpp
JitCode Code
```

W^X 可执行代码对象。

#### `ScriptJitBlock::Function`（字段）

```cpp
ScriptJitLoopFunction Function = nullptr
```

原生函数入口。

#### `ScriptJitBlock::UsesAvx2`（字段）

```cpp
bool UsesAvx2 = false
```

该循环是否使用 AVX2/VEX 指令路径生成（否则为 SSE2 路径）。

#### `ScriptJitBlock::Constants`（字段）

```cpp
std::vector<Float64> Constants
```

常量池（双精度值；用于原生代码的常量装载）。

#### `ScriptJitBlock::LocalSlots`（字段）

```cpp
std::vector<Int32> LocalSlots
```

循环内使用的局部槽下标（升序去重）。

#### `ScriptJitBlock::GlobalSlots`（字段）

```cpp
std::vector<Int32> GlobalSlots
```

循环内使用的全局槽下标（升序去重）。

#### `ScriptJitBlock::LocalSlotBase`（字段）

```cpp
Int32 LocalSlotBase
```

局部槽在数值槽数组中的基数（最大局部槽下标 + 1）。

#### `ScriptJitBlock::GlobalSlotCount`（字段）

```cpp
Int32 GlobalSlotCount
```

全局槽数量（最大全局槽下标 + 1；未使用全局时为 0）。

#### `ScriptJitBlock::IntegerSlots`（字段）

```cpp
std::vector<Int32> IntegerSlots
```

入口必须守卫为「非负整数」的槽（局部槽在前、全局槽用 LocalSlotBase + 下标）。

- 说明：整数取模在原生代码里走 CVTTSD2SI + 无符号 DIV；只有被除数是「非负整数」 时该序列才与脚本的 `%` 语义一致。这些槽在循环内只被保值指令写入 （自增、加整数常量、对整数安全槽取整模），因此入口守卫一次即可。
#### `ScriptJitBlock::FieldBinding`（类型）

```cpp
struct FieldBinding final {
```

原生代码直接读写的对象字段绑定（入口守卫解析出字段值地址）。

#### `ScriptJitBlock::FieldBinding::GlobalSlot`（字段）

```cpp
Int32 GlobalSlot
```

对象所在的全局槽下标。

#### `ScriptJitBlock::FieldBinding::KeyId`（字段）

```cpp
UInt32 KeyId
```

编译期驻留的字段键 id。

#### `ScriptJitBlock::FieldBinding::Constant`（字段）

```cpp
Int32 Constant
```

加数在 JIT 常量池中的下标。

#### `ScriptJitBlock::Fields`（字段）

```cpp
std::vector<FieldBinding> Fields
```

对象字段绑定表；下标与生成代码里的字段槽号一致。

#### `ScriptJitBlock::ResidentFields`（字段）

```cpp
bool ResidentFields = false
```

字段值是否常驻 XMM 寄存器（循环内不读写内存，出口统一写回）。

- 说明：常驻的前提是同一循环内各绑定解析出的字段地址两两不同（运行期在入口守卫里校验）， 且区域内没有调用或其它可能观察该字段的访存，因此可以把「读-加-写」压成一条加法， 只在原生入口装填、在出口（含让出与 deopt 路径）统一写回。
#### `ScriptJitBlock::ArrayBinding`（类型）

```cpp
struct ArrayBinding final {
```

原生代码直接读写的数组绑定（入口守卫解析元素首地址）。

#### `ScriptJitBlock::ArrayBinding::Slot`（字段）

```cpp
Int32 Slot
```

数组所在的槽（局部槽下标，或 LocalSlotBase + 全局槽下标）。

#### `ScriptJitBlock::ArrayBinding::CheckCount`（字段）

```cpp
Int32 CheckCount
```

下标上界（= 取模的除数），同时要求前 CheckCount 个元素都是数值。

#### `ScriptJitBlock::Arrays`（字段）

```cpp
std::vector<ArrayBinding> Arrays
```

数组绑定表；下标与生成代码里的数组槽号一致。

#### `ScriptJitBlock::InlineBinding`（类型）

```cpp
struct InlineBinding final {
```

循环内被内联的零参闭包调用。

#### `ScriptJitBlock::InlineBinding::CalleeGlobal`（字段）

```cpp
Int32 CalleeGlobal
```

被调函数所在的全局槽。

#### `ScriptJitBlock::InlineBinding::DestinationGlobal`（字段）

```cpp
Int32 DestinationGlobal
```

返回值写入的全局槽。

#### `ScriptJitBlock::InlineBinding::CaptureBase`（字段）

```cpp
Int32 CaptureBase
```

捕获单元地址在调用帧里的起始下标。

#### `ScriptJitBlock::InlineBinding::CaptureCount`（字段）

```cpp
Int32 CaptureCount
```

内联函数体的捕获单元数量。

#### `ScriptJitBlock::InlineBinding::BodyLength`（字段）

```cpp
Int32 BodyLength
```

内联函数体的指令条数（原生路径按此记账步数）。

#### `ScriptJitBlock::InlineBinding::Body`（字段）

```cpp
std::vector<Instruction> Body
```

内联函数体的指令副本（缓存命中与入口守卫校验）。

#### `ScriptJitBlock::InlineBinding::ConstantLiterals`（字段）

```cpp
std::vector<std::pair<Int32, UInt64>> ConstantLiterals
```

函数体引用的模块常量（下标与位模式）。

#### `ScriptJitBlock::InlineBinding::Source`（字段）

```cpp
const ScriptChunk* Source = nullptr
```

被内联的函数体指针（只做指针同一性比较，不解引用）。

#### `ScriptJitBlock::Inlines`（字段）

```cpp
std::vector<InlineBinding> Inlines
```

零参闭包内联绑定表。

#### `ScriptJitBlock::CaptureCellCount`（字段）

```cpp
Int32 CaptureCellCount
```

内联体用到的捕获单元总数（调用帧 CaptureCells 长度）。

#### `ScriptJitBlock::StringAppendBinding`（类型）

```cpp
struct StringAppendBinding final {
```

字符串追加循环绑定：循环体是 `s = s + '字面量'` 的计数循环。

- 说明：这是「循环惯用法识别」：把 N 轮逐次追加折叠成**一次**批量填充 （`Reserve` + 整块 memcpy），语义与逐轮拼接完全相同， 但把 O(N) 次追加调用与 N 次循环派发降成一次调用。
#### `ScriptJitBlock::StringAppendBinding::Slot`（字段）

```cpp
Int32 Slot
```

被追加的字符串槽（局部槽下标，或 LocalSlotBase + 全局槽下标）。

#### `ScriptJitBlock::StringAppendBinding::CounterSlot`（字段）

```cpp
Int32 CounterSlot
```

循环计数器槽（局部槽下标，同时占用数值槽数组的这一格）。

#### `ScriptJitBlock::StringAppendBinding::LimitConstant`（字段）

```cpp
Int32 LimitConstant
```

原生常量池里「上限」常量的下标。

#### `ScriptJitBlock::StringAppendBinding::LiteralConstant`（字段）

```cpp
Int32 LiteralConstant
```

字面量所在的模块常量下标（缓存校验用）。

#### `ScriptJitBlock::StringAppendBinding::Literal`（字段）

```cpp
std::string Literal
```

字面量字节（追加内容）。

#### `ScriptJitBlock::StringAppendIdiom`（字段）

```cpp
bool StringAppendIdiom = false
```

是否按「字符串追加循环」编译（true 时其余绑定字段均不适用）。

#### `ScriptJitBlock::StringAppend`（字段）

```cpp
StringAppendBinding StringAppend
```

字符串追加绑定（仅 `StringAppendIdiom` 为 true 时有效）。

#### `ScriptJitBlock::HeaderIp`（字段）

```cpp
SizeType HeaderIp
```

循环头字节码 IP。

#### `ScriptJitBlock::BackEdgeIp`（字段）

```cpp
SizeType BackEdgeIp
```

回边指令字节码 IP（循环区域最后一格）。

#### `ScriptJitBlock::RegionLength`（字段）

```cpp
SizeType RegionLength
```

循环区域长度（回边 - 循环头 + 1）。

#### `ScriptJitBlock::Region`（字段）

```cpp
std::vector<Instruction> Region
```

编译时的指令副本，用于缓存命中时校验字节码结构一致。

#### `ScriptJitBlock::ConstantLiterals`（字段）

```cpp
std::vector<std::pair<Int32, UInt64>> ConstantLiterals
```

引用的模块常量（下标与位模式），用于缓存命中时校验常量未变。

#### `ScriptJitCompiler`（类型）

```cpp
class ScriptJitCompiler final {
```

把受支持的数值循环编译为 x86-64 机器码。

- 说明：无法编译（存在调用、属性访问、字符串、取模、栈深度不一致等）时返回 空指针，不抛异常，也不修改 chunk。编译流程：先做栈深度与类型数据流 分析校验受支持指令，再发射原生代码并封装为 ScriptJitBlock。
#### `ScriptJitCompiler::ScriptJitCompiler`（方法）

```cpp
ScriptJitCompiler()
```

静态工具类，禁止实例化。

#### `ScriptJitCompiler::InlineTarget`（类型）

```cpp
struct InlineTarget final {
```

循环 JIT 可见的内联候选：全局槽 → 函数体。

#### `ScriptJitCompiler::InlineTarget::CalleeGlobal`（字段）

```cpp
Int32 CalleeGlobal
```

被调函数所在的全局槽。

#### `ScriptJitCompiler::InlineTarget::Body`（字段）

```cpp
const ScriptChunk* Body = nullptr
```

函数体（生命周期由调用方保证）。

#### `ScriptJitCompiler::InlineBodySupported`（方法）

```cpp
static bool InlineBodySupported(const ScriptChunk& body) noexcept
```

零参闭包内联体的接受条件：只读写捕获单元的直线数值代码。

- 参数 `body`：被调函数体。
- 返回：可整段内联到循环原生代码时为 true。
#### `ScriptJitCompiler::Avx2Available`（方法）

```cpp
static bool Avx2Available() noexcept
```

当前进程是否检测到 AVX2（决定生成 VEX 还是 SSE2 指令路径）。

- 返回：支持 AVX2 时为 true。
#### `ScriptJitCompiler::CompileStringAppend`（方法）

```cpp
static std::unique_ptr<ScriptJitBlock> CompileStringAppend( const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp)
```

识别并编译「字符串追加循环」：`s = s + '字面量'` 的计数循环。

- 参数 `chunk`：字节码块。
- 参数 `headerIp`：循环头 IP。
- 参数 `backEdgeIp`：回边 IP。
- 返回：编译结果；不符合该形态时返回空指针（调用方继续走通用数值路径）。
- 说明：形态固定为三格区域：`JumpIfLocalCmpFalse`（计数器 < 上限）、 `AddGlobalConst` / `AddLocalConst`（追加字符串字面量）、 `IncLocalJump`（计数器自增并回跳）。这是「循环惯用法识别」： 把 N 轮逐次追加折叠成一次 `Reserve` + 整块拷贝，语义与逐轮拼接完全一致。 原生代码只做三件事：把「剩余轮数」换算成整数、调用批量追加助手、 把计数器推进到上限后回到循环头。条件判定仍由解释器复核， 因此浮点比较的特殊值（NaN / 非整数计数器）与步数预算都不会被绕过。
#### `ScriptJitCompiler::Compile`（方法）

```cpp
static std::unique_ptr<ScriptJitBlock> Compile( const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp, const InlineTarget* inlineTargets = nullptr, SizeType inlineTargetCount = 0)
```

编译一个循环区域。

- 参数 `chunk`：字节码块。
- 参数 `headerIp`：循环头 IP。
- 参数 `backEdgeIp`：回边指令 IP。
- 参数 `inlineTargets`：零参闭包内联候选表（可为 nullptr）。
- 参数 `inlineTargetCount`：内联候选个数。
- 返回：编译成功时返回代码块；不支持或平台不可用时返回空指针。
#### `ScriptJitFunctionFrame`（类型）

```cpp
struct ScriptJitFunctionFrame final {
```

数值函数原生调用帧。

- 说明：字段顺序即机器码里的偏移：Args 0、ArgumentCount 8、Result 16、Steps 24、 StepLimit 32、Depth 40、MaxDepth 48、Self 56、Constants 64。
#### `ScriptJitFunctionFrame::Args`（字段）

```cpp
const Float64* Args = nullptr
```

实参数组（双精度）。

#### `ScriptJitFunctionFrame::ArgumentCount`（字段）

```cpp
UInt32 ArgumentCount
```

实参个数。

#### `ScriptJitFunctionFrame::Result`（字段）

```cpp
Float64 Result = 0.0
```

输出：返回值。

#### `ScriptJitFunctionFrame::Steps`（字段）

```cpp
UInt64* Steps = nullptr
```

共享步数计数器（原生代码按执行的字节码条数累加）。

#### `ScriptJitFunctionFrame::StepLimit`（字段）

```cpp
UInt64 StepLimit
```

累计步数上限（剩余预算）。

#### `ScriptJitFunctionFrame::Depth`（字段）

```cpp
Int64* Depth = nullptr
```

共享递归深度计数器。

#### `ScriptJitFunctionFrame::MaxDepth`（字段）

```cpp
Int64 MaxDepth
```

允许的最大递归深度。

#### `ScriptJitFunctionFrame::Self`（字段）

```cpp
void* Self = nullptr
```

本函数的原生入口（自递归调用用）。

#### `ScriptJitFunctionFrame::Constants`（字段）

```cpp
const Float64* Constants = nullptr
```

常量池首地址。

#### `ScriptJitFunctionPointer`（别名）

```cpp
using ScriptJitFunctionPointer = Int64 (*)(ScriptJitFunctionFrame*)
```

数值函数原生入口签名；返回值 0 = 正常、1 = 步数超限、2 = 递归过深。

#### `ScriptJitFunctionBlock`（类型）

```cpp
struct ScriptJitFunctionBlock final {
```

一个已编译的数值函数。

#### `ScriptJitFunctionBlock::Code`（字段）

```cpp
JitCode Code
```

W^X 可执行代码对象。

#### `ScriptJitFunctionBlock::Function`（字段）

```cpp
ScriptJitFunctionPointer Function = nullptr
```

原生函数入口。

#### `ScriptJitFunctionBlock::UsesAvx2`（字段）

```cpp
bool UsesAvx2 = false
```

是否使用 AVX2/VEX 指令路径（函数 JIT 当前只用 SSE2）。

#### `ScriptJitFunctionBlock::Constants`（字段）

```cpp
std::vector<Float64> Constants
```

常量池（0 = 0.0、1 = 1.0，其后为函数体引用的数值常量）。

#### `ScriptJitFunctionBlock::ParameterCount`（字段）

```cpp
UInt32 ParameterCount
```

形参个数。

#### `ScriptJitFunctionBlock::LocalCount`（字段）

```cpp
UInt32 LocalCount
```

局部槽总数。

#### `ScriptJitFunctionBlock::Source`（字段）

```cpp
const ScriptChunk* Source = nullptr
```

编译来源字节码块（只做指针同一性比较，不解引用）。

#### `ScriptJitFunctionBlock::Body`（字段）

```cpp
std::vector<Instruction> Body
```

编译时的指令副本，用于缓存命中校验。

#### `ScriptJitFunctionBlock::SelfGlobals`（字段）

```cpp
std::vector<Int32> SelfGlobals
```

自递归引用的全局槽（入口守卫要求仍指向本函数体）。

#### `ScriptJitFunctionBlock::ConstantLiterals`（字段）

```cpp
std::vector<std::pair<Int32, UInt64>> ConstantLiterals
```

引用的模块常量（下标与位模式）。

#### `ScriptJitFunctionCompiler`（类型）

```cpp
class ScriptJitFunctionCompiler final {
```

把「纯数值函数」整函数编译为 x86-64 机器码（含自递归原生调用）。

- 说明：支持范围：形参 ≤ 4、无闭包捕获、局部槽都在被读之前写入、指令只涉及数值常量 / 局部槽算术 / 数值比较 / 条件跳转 / `return`，以及 `GetGlobal` + `Call` 形式的本函数自递归。局部槽与操作数栈都落在原生栈帧里，常量池与 步数计数通过调用帧传递；递归深度与步数预算在入口 / 出口检查，超限时按返回码 交回解释器报错，语义与解释执行一致。
#### `ScriptJitFunctionCompiler::ScriptJitFunctionCompiler`（方法）

```cpp
ScriptJitFunctionCompiler()
```

静态工具类，禁止实例化。

#### `ScriptJitFunctionCompiler::Compile`（方法）

```cpp
static std::unique_ptr<ScriptJitFunctionBlock> Compile( const ScriptChunk& chunk)
```

编译一个数值函数体。

- 参数 `chunk`：函数体字节码块。
- 返回：编译成功时返回函数块；不满足纯数值约束时返回空指针。
#### `ScriptJitCache`（类型）

```cpp
class ScriptJitCache final {
```

优化模式的循环代码缓存与统计：按「字节码区域 + 引用常量」校验复用， 不持有模块指针，模块销毁后缓存项仍可安全失效匹配。

#### `ScriptJitCache::ScriptJitCache`（方法）

```cpp
ScriptJitCache()
```

构造空缓存（默认热点阈值 256、最多 4 次 deopt）。

#### `ScriptJitCache::ScriptJitCache`（方法）

```cpp
ScriptJitCache(const ScriptJitCache&)
```

禁止拷贝构造。

#### `ScriptJitCache::operator`（方法）

```cpp
ScriptJitCache& operator=(const ScriptJitCache&)
```

禁止拷贝赋值。

#### `ScriptJitCache::ScriptJitCache`（方法）

```cpp
ScriptJitCache(ScriptJitCache&&) noexcept
```

移动构造。

#### `ScriptJitCache::operator`（方法）

```cpp
ScriptJitCache& operator=(ScriptJitCache&&) noexcept
```

移动赋值。

#### `ScriptJitCache::SetHotThreshold`（方法）

```cpp
void SetHotThreshold(UInt32 threshold) noexcept
```

设置回边命中多少次后触发循环编译。

- 参数 `threshold`：阈值，0 按 1 处理。
#### `ScriptJitCache::HotThreshold`（方法）

```cpp
UInt32 HotThreshold() const noexcept
```

当前热点阈值。

- 返回：阈值。
#### `ScriptJitCache::SetMaxDeopts`（方法）

```cpp
void SetMaxDeopts(UInt32 count) noexcept
```

设置入口类型守卫连续失败多少次后禁用该循环的 JIT。

- 参数 `count`：上限，0 表示首次失败即禁用。
#### `ScriptJitCache::MaxDeopts`（方法）

```cpp
UInt32 MaxDeopts() const noexcept
```

当前 deopt 上限。

- 返回：次数上限。
#### `ScriptJitCache::Clear`（方法）

```cpp
void Clear() noexcept
```

清空缓存代码与统计。

#### `ScriptJitCache::FindOrCompileFunction`（方法）

```cpp
const ScriptJitFunctionBlock* FindOrCompileFunction( const ScriptChunk& chunk)
```

按字节码结构查找或编译一个数值函数（编译结果与失败结果都会记住）。

- 参数 `chunk`：函数体字节码块。
- 返回：可用的函数块；该函数不是纯数值函数时返回 nullptr。
#### `ScriptJitCache::ResetStatistics`（方法）

```cpp
void ResetStatistics() noexcept
```

只清零统计，保留已缓存代码。

#### `ScriptJitCache::Statistics`（方法）

```cpp
const ScriptJitStatistics& Statistics() const noexcept
```

读取统计。

- 返回：统计引用。
#### `ScriptJitCache::Find`（方法）

```cpp
const ScriptJitBlock* Find(const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp) const noexcept
```

按字节码区域查找已编译循环。

- 参数 `chunk`：字节码块。
- 参数 `headerIp`：循环头 IP。
- 参数 `backEdgeIp`：回边 IP。
- 返回：结构一致的已编译代码块；没有则返回 nullptr。
#### `ScriptJitCache::FindOrCompile`（方法）

```cpp
const ScriptJitBlock* FindOrCompile( const ScriptChunk& chunk, SizeType headerIp, SizeType backEdgeIp, const ScriptJitCompiler::InlineTarget* inlineTargets = nullptr, SizeType inlineTargetCount = 0) noexcept
```

查找或编译一个循环区域（编译成功会写入缓存并更新统计）。

- 参数 `chunk`：字节码块。
- 参数 `headerIp`：循环头 IP。
- 参数 `backEdgeIp`：回边 IP。
- 参数 `inlineTargets`：零参闭包内联候选表（可为 nullptr）。
- 参数 `inlineTargetCount`：内联候选个数。
- 返回：编译结果；不支持时返回 nullptr。
## ASL/Scripting/ScriptModuleCache.h

#### `ScriptModuleCache`（类型）

```cpp
class ScriptModuleCache final {
```

脚本模块 LRU 编译缓存。

#### `ScriptModuleCache::Stats`（类型）

```cpp
struct Stats final {
```

缓存统计计数。

#### `ScriptModuleCache::Stats::Hits`（字段）

```cpp
UInt64 Hits
```

命中次数。

#### `ScriptModuleCache::Stats::Misses`（字段）

```cpp
UInt64 Misses
```

未命中次数（含新编译与失败编译）。

#### `ScriptModuleCache::Stats::Evictions`（字段）

```cpp
UInt64 Evictions
```

因容量限制被淘汰的条目数。

#### `ScriptModuleCache::Stats::Compiles`（字段）

```cpp
UInt64 Compiles
```

实际调用编译器的次数。

#### `ScriptModuleCache::ScriptModuleCache`（方法）

```cpp
explicit ScriptModuleCache(SizeType capacity = 32) : capacity_(capacity < 1 ? 1 : capacity)
```

构造缓存。

- 参数 `capacity`：最大条目数；小于 1 时按 1 处理。
#### `ScriptModuleCache::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

取当前容量上限。

- 返回：最大条目数。
#### `ScriptModuleCache::SetCapacity`（方法）

```cpp
void SetCapacity(SizeType capacity)
```

调整容量上限，超出的条目按最近最少使用顺序淘汰。

- 参数 `capacity`：新容量；小于 1 时按 1 处理。
#### `ScriptModuleCache::Size`（方法）

```cpp
SizeType Size() const noexcept
```

取当前缓存条目数。

- 返回：条目数。
#### `ScriptModuleCache::Snapshot`（方法）

```cpp
Stats Snapshot() const noexcept
```

取累计统计快照。

- 返回：统计副本。
#### `ScriptModuleCache::ResetStats`（方法）

```cpp
void ResetStats() noexcept
```

清零统计计数（不影响缓存内容）。

#### `ScriptModuleCache::Clear`（方法）

```cpp
void Clear() noexcept
```

清空全部缓存条目（保留统计与容量）。

#### `ScriptModuleCache::Find`（方法）

```cpp
const ScriptModule* Find(ScriptLanguage language, StringView source) const noexcept
```

查找已缓存模块（不更新 LRU 时间与统计）。

- 参数 `language`：语言前端。
- 参数 `source`：源码文本。
- 返回：命中返回模块指针；否则返回 nullptr。
#### `ScriptModuleCache::GetOrCompile`（方法）

```cpp
const ScriptModule* GetOrCompile(const ScriptEngine& engine, ScriptLanguage language, StringView source, String* error = nullptr)
```

取出或编译模块，命中时刷新 LRU 顺序。

- 参数 `engine`：用于编译的脚本引擎（只调用其 Compile）。
- 参数 `language`：语言前端。
- 参数 `source`：源码文本。
- 参数 `error`：可选输出：编译失败时的首条诊断摘要；成功时清空。
- 返回：模块指针（可能为编译失败模块，Success=false），永不为 null。
#### `ScriptModuleCache::HashSource`（方法）

```cpp
static UInt64 HashSource(StringView source) noexcept
```

源码 FNV-1a 64 位哈希。

- 参数 `source`：源码文本。
- 返回：64 位哈希值。
#### `ScriptModuleCache::MakeKey`（方法）

```cpp
static String MakeKey(ScriptLanguage language, StringView source)
```

生成稳定的缓存键文本（语言 + 长度 + 哈希）。

- 参数 `language`：语言前端。
- 参数 `source`：源码文本。
- 返回：形如 "js:12:0123456789abcdef" 的键。
## ASL/Scripting/ScriptRepl.h

#### `ScriptRepl`（类型）

```cpp
class ScriptRepl final {
```

交互式脚本求值会话。

#### `ScriptRepl::ReplResponse`（类型）

```cpp
struct ReplResponse final {
```

一次输入的处理结果。

#### `ScriptRepl::ReplResponse::Continue`（字段）

```cpp
bool Continue = true
```

会话是否继续（:quit 等命令为 false）。

#### `ScriptRepl::ReplResponse::Success`（字段）

```cpp
bool Success = true
```

本次输入是否成功执行或识别。

#### `ScriptRepl::ReplResponse::IsCommand`（字段）

```cpp
bool IsCommand = false
```

输入是否按内建命令处理。

#### `ScriptRepl::ReplResponse::Output`（字段）

```cpp
String Output
```

脚本 print 产生的输出。

#### `ScriptRepl::ReplResponse::Value`（字段）

```cpp
String Value
```

表达式值 / return 值的文本表示；无值或失败时为空。

#### `ScriptRepl::ReplResponse::Error`（字段）

```cpp
String Error
```

命令反馈或脚本错误消息。

#### `ScriptRepl::ScriptRepl`（方法）

```cpp
explicit ScriptRepl(ScriptLanguage language = ScriptLanguage::JavaScript) : language_(language)
```

构造会话并指定初始语言前端。

- 参数 `language`：初始脚本语言。
#### `ScriptRepl::Engine`（方法）

```cpp
ScriptEngine& Engine() noexcept
```

取底层脚本引擎（可注册宿主函数或预设全局）。

- 返回：脚本引擎引用。
#### `ScriptRepl::Engine`（方法）

```cpp
const ScriptEngine& Engine() const noexcept
```

取底层脚本引擎（只读）。

- 返回：脚本引擎常量引用。
#### `ScriptRepl::Language`（方法）

```cpp
ScriptLanguage Language() const noexcept
```

取当前语言前端。

- 返回：当前语言。
#### `ScriptRepl::SetLanguage`（方法）

```cpp
void SetLanguage(ScriptLanguage language) noexcept
```

切换语言前端（不重置已有全局状态）。

- 参数 `language`：目标语言。
#### `ScriptRepl::History`（方法）

```cpp
const Collections::List<String>& History() const noexcept
```

取历史输入记录。

- 返回：按输入顺序保存的历史行。
#### `ScriptRepl::ClearHistory`（方法）

```cpp
void ClearHistory() noexcept
```

清空历史记录。

#### `ScriptRepl::ResetSession`（方法）

```cpp
void ResetSession()
```

重建空白脚本引擎（清空全局与输出，保留语言与历史）。

#### `ScriptRepl::Feed`（方法）

```cpp
ReplResponse Feed(StringView line)
```

处理一行输入（命令或脚本）。

- 参数 `line`：单行输入文本（可含前后空白）。
- 返回：处理结果。
#### `ScriptRepl::HelpText`（方法）

```cpp
static String HelpText()
```

内建命令帮助文本。

- 返回：多行帮助说明（不含末尾换行）。
#### `ScriptRepl::FormatValue`（方法）

```cpp
String FormatValue(const ScriptValue& value)
```

把脚本值格式化为展示文本。

- 参数 `value`：值。
- 返回：文本表示；Undefined 为 "undefined"。
## ASL/Scripting/ScriptSession.h

#### `ScriptSession`（类型）

```cpp
class ScriptSession final {
```

命名脚本模块会话。

#### `ScriptSession::ScriptSession`（方法）

```cpp
ScriptSession() : engine_(new ScriptEngine())
```

构造会话并创建内部脚本引擎。

#### `ScriptSession::Engine`（方法）

```cpp
ScriptEngine& Engine() noexcept
```

取底层脚本引擎（可注册宿主函数或宿主全局）。

- 返回：脚本引擎引用。
#### `ScriptSession::Engine`（方法）

```cpp
const ScriptEngine& Engine() const noexcept
```

取底层脚本引擎（只读）。

- 返回：脚本引擎常量引用。
#### `ScriptSession::Load`（方法）

```cpp
bool Load(const String& name, StringView source, ScriptLanguage language = ScriptLanguage::JavaScript, String* error = nullptr)
```

装入并编译一个命名脚本；编译失败时不注册。

- 参数 `name`：模块名。
- 参数 `source`：脚本源码。
- 参数 `language`：语言前端。
- 参数 `error`：可选输出：失败原因。
- 返回：编译并注册成功返回 true。
#### `ScriptSession::Execute`（方法）

```cpp
bool Execute(const String& name, ScriptResult& result, String* error = nullptr)
```

执行已注册模块。

- 参数 `name`：模块名。
- 参数 `result`：输出：执行结果。
- 参数 `error`：可选输出：模块不存在时的错误。
- 返回：执行成功返回 true。
#### `ScriptSession::Call`（方法）

```cpp
bool Call(const String& moduleName, StringView functionName, const Collections::List<ScriptValue>& arguments, ScriptResult& result, String* error = nullptr)
```

按模块名与函数名调用脚本函数。

- 参数 `moduleName`：模块名。
- 参数 `functionName`：全局函数名。
- 参数 `arguments`：实参数组。
- 参数 `result`：输出：调用结果。
- 参数 `error`：可选输出：模块不存在时的错误。
- 返回：调用成功返回 true。
#### `ScriptSession::Has`（方法）

```cpp
bool Has(const String& name) const noexcept
```

判断是否存在指定名字的模块。

- 参数 `name`：模块名。
- 返回：存在返回 true。
#### `ScriptSession::Remove`（方法）

```cpp
bool Remove(const String& name)
```

移除指定名字的模块。

- 参数 `name`：模块名。
- 返回：找到并移除返回 true。
#### `ScriptSession::Names`（方法）

```cpp
Collections::List<String> Names() const
```

按注册顺序列出全部模块名。

- 返回：模块名列表。
#### `ScriptSession::Module`（方法）

```cpp
const ScriptModule* Module(const String& name) const noexcept
```

取已注册模块的编译产物。

- 参数 `name`：模块名。
- 返回：模块指针；不存在返回 nullptr。
#### `ScriptSession::ModuleCount`（方法）

```cpp
SizeType ModuleCount() const noexcept
```

取已注册模块数量。

- 返回：模块数。
#### `ScriptSession::Reset`（方法）

```cpp
void Reset()
```

清空全部模块并重建空白引擎。

#### `ScriptSession::Describe`（方法）

```cpp
static String Describe(const ScriptModule& module)
```

生成模块的紧凑规模描述。

- 参数 `module`：编译产物。
- 返回：形如 "chunks=1 instructions=12 constants=3 names=5" 的文本。
## ASL/Scripting/ScriptSourceMap.h

#### `ScriptSourceMap`（类型）

```cpp
class ScriptSourceMap final {
```

脚本源码行列索引：把字节偏移换算为 1 基行列并提供摘录文本。

#### `ScriptSourceMap::Position`（类型）

```cpp
struct Position final {
```

1 基行列坐标。

#### `ScriptSourceMap::Position::Line`（字段）

```cpp
Int32 Line = 1
```

行号（1 基）。

#### `ScriptSourceMap::Position::Column`（字段）

```cpp
Int32 Column = 1
```

列号（1 基，按字节计）。

#### `ScriptSourceMap::Position::operator`（方法）

```cpp
bool operator==(const Position& other) const noexcept
```

比较两个坐标是否相同。

- 参数 `other`：右侧坐标。
- 返回：行列均相等时返回 true。
#### `ScriptSourceMap::Position::operator`（方法）

```cpp
bool operator!=(const Position& other) const noexcept
```

比较两个坐标是否不同。

- 参数 `other`：右侧坐标。
- 返回：任一分量不同时返回 true。
#### `ScriptSourceMap::ScriptSourceMap`（方法）

```cpp
ScriptSourceMap() noexcept
```

构造空索引（仅一个空行）。

#### `ScriptSourceMap::ScriptSourceMap`（方法）

```cpp
explicit ScriptSourceMap(StringView source)
```

按源码构造并建立行起始表。

- 参数 `source`：源码视图；对象只保存视图不复制内容。
#### `ScriptSourceMap::Rebuild`（方法）

```cpp
void Rebuild(StringView source) noexcept
```

重新绑定源码并重建行索引。

- 参数 `source`：新的源码视图。
#### `ScriptSourceMap::Source`（方法）

```cpp
StringView Source() const noexcept
```

取绑定的源码视图。

- 返回：源码视图。
#### `ScriptSourceMap::SourceLength`（方法）

```cpp
SizeType SourceLength() const noexcept
```

取源码字节长度。

- 返回：字节数。
#### `ScriptSourceMap::LineCount`（方法）

```cpp
SizeType LineCount() const noexcept
```

取行数（含末尾换行产生的空行）。

- 返回：行数，至少为 1。
#### `ScriptSourceMap::LineStart`（方法）

```cpp
SizeType LineStart(Int32 line) const noexcept
```

取指定行首的字节偏移。

- 参数 `line`：行号（1 基）；越界时钳制到合法范围。
- 返回：行首偏移。
#### `ScriptSourceMap::Line`（方法）

```cpp
StringView Line(Int32 line) const noexcept
```

取指定行文本（不含行结束符）。

- 参数 `line`：行号（1 基）；越界时钳制到合法范围。
- 返回：指向源码内部的行文本视图。
#### `ScriptSourceMap::LineLength`（方法）

```cpp
SizeType LineLength(Int32 line) const noexcept
```

取指定行的字节长度（不含行结束符）。

- 参数 `line`：行号（1 基）；越界时钳制到合法范围。
- 返回：字节长度。
#### `ScriptSourceMap::PositionAt`（方法）

```cpp
Position PositionAt(SizeType offset) const noexcept
```

把字节偏移换算为行列坐标。

- 参数 `offset`：字节偏移；超出范围时钳制到源码末尾。
- 返回：1 基行列坐标。
#### `ScriptSourceMap::OffsetOf`（方法）

```cpp
SizeType OffsetOf(Int32 line, Int32 column) const noexcept
```

把行列坐标换算为字节偏移。

- 参数 `line`：行号（1 基）；越界返回 InvalidIndex。
- 参数 `column`：列号（1 基）；小于 1 按 1 处理，超过行尾钳制到行尾。
- 返回：字节偏移；行号无效时返回 InvalidIndex。
#### `ScriptSourceMap::Slice`（方法）

```cpp
StringView Slice(SizeType start, SizeType length) const noexcept
```

截取源码区间。

- 参数 `start`：起始偏移；超出末尾时返回空视图。
- 参数 `length`：期望长度；越过末尾自动截短。
- 返回：区间视图。
#### `ScriptSourceMap::Excerpt`（方法）

```cpp
String Excerpt(Int32 line, Int32 column, SizeType context = 40) const
```

取某行围绕指定列的摘录文本，过长时以 "..." 截断。

- 参数 `line`：行号（1 基）；越界时钳制。
- 参数 `column`：列号（1 基）；越界时钳制到行尾。
- 参数 `context`：列两侧保留的最大字符数。
- 返回：摘录文本。
#### `ScriptSourceMap::CaretLine`（方法）

```cpp
String CaretLine(Int32 line, Int32 column, SizeType context = 40) const
```

生成与 `Excerpt` 对齐的脱字符指示行。

- 参数 `line`：行号（1 基）；越界时钳制。
- 参数 `column`：列号（1 基）；越界时钳制到行尾。
- 参数 `context`：列两侧保留的最大字符数，需与摘录调用一致。
- 返回：由空格与 '^' 组成的指示行。
#### `ScriptSourceMap::Format`（方法）

```cpp
String Format(Int32 line, Int32 column, StringView message, SizeType context = 40) const
```

生成完整诊断片段："line L, column C: 消息" + 摘录 + 指示行。

- 参数 `line`：行号（1 基）；越界时钳制。
- 参数 `column`：列号（1 基）；越界时钳制到行尾。
- 参数 `message`：诊断消息。
- 参数 `context`：列两侧保留的最大字符数。
- 返回：多行诊断文本（不含末尾换行）。
## ASL/Scripting/ScriptTemplate.h

#### `ScriptTemplate`（类型）

```cpp
class ScriptTemplate final {
```

脚本模板渲染器。

#### `ScriptTemplate::Options`（类型）

```cpp
struct Options final {
```

模板渲染选项。

#### `ScriptTemplate::Options::String`（方法）

```cpp
String Open = String("${")
```

表达式起始定界符。

#### `ScriptTemplate::Options::String`（方法）

```cpp
String Close = String("}")
```

表达式结束定界符。

#### `ScriptTemplate::Options::EscapeHtml`（字段）

```cpp
bool EscapeHtml = false
```

是否对表达式结果做 HTML 转义。

#### `ScriptTemplate::Options::Strict`（字段）

```cpp
bool Strict = false
```

严格模式：表达式求值为 undefined 时视为错误。

#### `ScriptTemplate::Render`（方法）

```cpp
static bool Render(ScriptEngine& engine, StringView templateText, const Options& options, String& output, String& error)
```

按选项渲染模板。

- 参数 `engine`：用于求值表达式的脚本引擎（通常已预设全局变量）。
- 参数 `templateText`：模板文本。
- 参数 `options`：渲染选项。
- 参数 `output`：输出：成功时写入渲染结果；失败时保持不变。
- 参数 `error`：输出：失败原因；成功时清空。
- 返回：渲染成功返回 true。
#### `ScriptTemplate::Render`（方法）

```cpp
static bool Render(ScriptEngine& engine, StringView templateText, String& output, String& error)
```

以默认选项（`${...}`、不转义、非严格）渲染模板。

- 参数 `engine`：脚本引擎。
- 参数 `templateText`：模板文本。
- 参数 `output`：输出：渲染结果；失败时保持不变。
- 参数 `error`：输出：失败原因。
- 返回：渲染成功返回 true。
#### `ScriptTemplate::EscapeHtml`（方法）

```cpp
static String EscapeHtml(StringView text)
```

HTML 实体转义：& < > &quot; &#39;。

- 参数 `text`：原始文本。
- 返回：转义后文本。
## ASL/Scripting/ScriptValue.h

#### `ScriptType`（类型）

```cpp
enum class ScriptType : UInt8 {
```

脚本值的动态类型标签。

#### `Undefined`（枚举值）

```cpp
Undefined = 0
```

undefined。

#### `Null`（枚举值）

```cpp
Null = 1
```

null。

#### `Boolean`（枚举值）

```cpp
Boolean = 2
```

布尔。

#### `Number`（枚举值）

```cpp
Number = 3
```

双精度数值。

#### `String`（枚举值）

```cpp
String = 4
```

字符串（共享缓冲）。

#### `Array`（枚举值）

```cpp
Array = 5
```

数组（句柄池）。

#### `Object`（枚举值）

```cpp
Object = 6
```

对象（句柄池）。

#### `Function`（枚举值）

```cpp
Function = 7
```

脚本函数（句柄池）。

#### `Native`（枚举值）

```cpp
Native = 8
```

宿主 / 原生函数（句柄池）。

#### `ScriptCapture`（类型）

```cpp
struct ScriptCapture final {
```

闭包捕获描述：函数值创建时从父环境抓取一个单元。

#### `ScriptCapture::NameId`（字段）

```cpp
UInt32 NameId
```

字段 `NameId`：保存所属类型的状态。

#### `ScriptCapture::FromLocalEnvironment`（字段）

```cpp
bool FromLocalEnvironment = false
```

字段 `FromLocalEnvironment`：保存所属类型的状态。

#### `ScriptCapture::ParentSlot`（字段）

```cpp
UInt32 ParentSlot
```

字段 `ParentSlot`：保存所属类型的状态。

#### `ScriptStringBuffer`（类型）

```cpp
class ScriptStringBuffer final {
```

字符串共享缓冲：拷贝 ScriptValue 时 AddRef，析构时 Release。

#### `ScriptStringBuffer::ScriptStringBuffer`（方法）

```cpp
ScriptStringBuffer()
```

构造空缓冲。

#### `ScriptStringBuffer::ScriptStringBuffer`（方法）

```cpp
explicit ScriptStringBuffer(const String& text) : value(text)
```

从文本构造。

- 参数 `text`：文本。
#### `ScriptStringBuffer::Value`（方法）

```cpp
const String& Value() const noexcept
```

文本内容。

- 返回：只读文本。
#### `ScriptStringBuffer::ReferenceCount`（方法）

```cpp
UInt32 ReferenceCount() const noexcept
```

引用计数（VM 热路径判断唯一所有权用）。

- 返回：当前引用数。
#### `ScriptStringBuffer::AppendInPlace`（方法）

```cpp
void AppendInPlace(const String& text)
```

原地追加文本（仅当缓冲唯一持有时由 VM 调用）。

- 参数 `text`：追加内容。
#### `ScriptStringBuffer::AppendRepeated`（方法）

```cpp
void AppendRepeated(const char* data, SizeType length, SizeType repeat)
```

原地重复追加一段字节（JIT 的「追加循环」把 N 轮逐字节追加折叠成一次批量填充）。

- 参数 `data`：被重复的字节串。
- 参数 `length`：单轮追加长度（字节）。
- 参数 `repeat`：重复轮数。
- 说明：先按 `length * repeat` 预留容量，再把字节串铺进 256 字节的中继块重复追加， 因此总工作量是一次扩容加一次线性拷贝，而不是 N 次独立追加。
#### `ScriptStringBuffer::AddRef`（方法）

```cpp
void AddRef() const noexcept
```

增加引用。

#### `ScriptStringBuffer::Release`（方法）

```cpp
void Release() const noexcept
```

减少引用，归零时销毁自身。

#### `ScriptValue`（类型）

```cpp
class ScriptValue final {
```

脚本值：16 字节 tagged union，标量拷贝是位拷贝。

#### `ScriptValue::InvalidHandle`（字段）

```cpp
static constexpr UInt32 InvalidHandle = 0xFFFFFFFFu
```

无效句柄。

#### `ScriptValue::TryAppendInPlace`（方法）

```cpp
bool TryAppendInPlace(const ScriptValue& other)
```

原地追加（VM 热路径）：当自身是字符串且缓冲唯一持有时， 把 other（字符串）直接追加进自己的缓冲，避免 O(n) 拷贝新缓冲。

- 参数 `other`：右操作数（仅支持字符串）。
- 返回：完成原地追加返回 true；否则调用方回退到常规 Add。
#### `ScriptValue::StringBuffer`（方法）

```cpp
ScriptStringBuffer* StringBuffer() const noexcept
```

字符串共享缓冲指针（非字符串返回 nullptr；用于写时复制判定）。

- 返回：缓冲指针。
#### `ScriptValue::ScriptValue`（方法）

```cpp
ScriptValue()
```

构造 undefined。

#### `ScriptValue::ScriptValue`（方法）

```cpp
ScriptValue(const ScriptValue& other) noexcept : type(other.type), payload(other.payload)
```

拷贝构造（字符串共享缓冲）。

- 参数 `other`：源值。
#### `ScriptValue::operator`（方法）

```cpp
ScriptValue& operator=(const ScriptValue& other) noexcept
```

拷贝赋值。

- 参数 `other`：源值。
- 返回：自身。
#### `ScriptValue::ScriptValue`（方法）

```cpp
ScriptValue(ScriptValue&& other) noexcept : type(other.type), payload(other.payload)
```

移动构造（字符串指针直接转移）。

- 参数 `other`：源值。
#### `ScriptValue::operator`（方法）

```cpp
ScriptValue& operator=(ScriptValue&& other) noexcept
```

移动赋值。

- 参数 `other`：源值。
- 返回：自身。
#### `ScriptValue::~ScriptValue`（方法）

```cpp
~ScriptValue()
```

析构（释放字符串缓冲引用）。

#### `ScriptValue::HandleAssign`（方法）

```cpp
void HandleAssign(ScriptType targetType, UInt32 handle) noexcept
```

接管句柄（ScriptRuntime 的池创建路径专用）。

- 参数 `targetType`：目标类型。
- 参数 `handle`：池下标。
#### `ScriptValue::Undefined`（方法）

```cpp
static ScriptValue Undefined() noexcept
```

构造 undefined。

- 返回：undefined 值。
#### `ScriptValue::Null`（方法）

```cpp
static ScriptValue Null() noexcept
```

构造 null。

- 返回：null 值。
#### `ScriptValue::Boolean`（方法）

```cpp
static ScriptValue Boolean(bool flag) noexcept
```

构造布尔。

- 参数 `flag`：真值。
- 返回：布尔值。
#### `ScriptValue::Number`（方法）

```cpp
static ScriptValue Number(Float64 number) noexcept
```

构造数值。

- 参数 `number`：数值。
- 返回：数值。
#### `ScriptValue::Text`（方法）

```cpp
static ScriptValue Text(const String& text)
```

构造字符串（新建共享缓冲）。

- 参数 `text`：文本。
- 返回：字符串值。
#### `ScriptValue::Text`（方法）

```cpp
static ScriptValue Text(const std::string& text)
```

构造字符串（std::string 重载）。

- 参数 `text`：文本。
- 返回：字符串值。
#### `ScriptValue::Type`（方法）

```cpp
ScriptType Type() const noexcept
```

类型标签。

- 返回：类型。
#### `ScriptValue::AsNumber`（方法）

```cpp
Float64 AsNumber() const noexcept
```

数值载荷。

- 返回：数值。
#### `ScriptValue::AsBoolean`（方法）

```cpp
bool AsBoolean() const noexcept
```

布尔载荷。

- 返回：真值。
#### `ScriptValue::HandleValue`（方法）

```cpp
UInt32 HandleValue() const noexcept
```

句柄池下标。

- 返回：句柄。
#### `ScriptValue::AsString`（方法）

```cpp
String AsString() const
```

字符串文本。

- 返回：文本（非字符串类型为空）。
#### `ScriptValue::AsStringView`（方法）

```cpp
std::string_view AsStringView() const
```

字符串视图。

- 返回：std::string_view 视图。
#### `ScriptValue::Length`（方法）

```cpp
SizeType Length() const
```

长度（字符串 = 字符数；其它 = 0）。

- 返回：长度。
#### `ScriptValue::IsUndefined`（方法）

```cpp
bool IsUndefined() const noexcept
```

类型判定。

#### `ScriptValue::IsNull`（方法）

```cpp
bool IsNull() const noexcept
```

函数 `IsNull`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptValue::IsBoolean`（方法）

```cpp
bool IsBoolean() const noexcept
```

函数 `IsBoolean`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptValue::IsNumber`（方法）

```cpp
bool IsNumber() const noexcept
```

函数 `IsNumber`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptValue::IsString`（方法）

```cpp
bool IsString() const noexcept
```

函数 `IsString`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptValue::IsArray`（方法）

```cpp
bool IsArray() const noexcept
```

函数 `IsArray`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptValue::IsObject`（方法）

```cpp
bool IsObject() const noexcept
```

函数 `IsObject`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptValue::IsFunction`（方法）

```cpp
bool IsFunction() const noexcept
```

函数 `IsFunction`：按参数完成对应操作。

- 返回：操作结果。
#### `ScriptValue::IsCallable`（方法）

```cpp
bool IsCallable() const noexcept
```

函数 `IsCallable`：按参数完成对应操作。

- 返回：操作结果。
#### `HostFunction`（别名）

```cpp
using HostFunction = std::function<ScriptValue(ScriptRuntime&, const ScriptValue*, SizeType)>
```

宿主函数类型：入参视图由 VM 的操作数栈直接提供（不复制）。

#### `NativeCallback`（别名）

```cpp
using NativeCallback = ScriptValue (*)(ScriptRuntime&, const ScriptValue* arguments, SizeType count, void* context)
```

零类型擦除的原生函数指针（避免 std::function 间接层）。

#### `ScriptNameTable`（类型）

```cpp
class ScriptNameTable final {
```

编译期名字驻留表：Intern 给出稳定 id，View 反查文本。

#### `ScriptNameTable::Intern`（方法）

```cpp
UInt32 Intern(std::string_view name)
```

驻留一个名字（已存在则返回原 id）。

- 参数 `name`：名字。
- 返回：稳定 id（0 起）。
#### `ScriptNameTable::View`（方法）

```cpp
std::string_view View(UInt32 id) const
```

反查名字文本。

- 参数 `id`：驻留 id。
- 返回：文本视图；越界为空。
#### `ScriptNameTable::Names`（方法）

```cpp
const std::vector<std::string>& Names() const noexcept
```

驻留名字列表（ScriptGlobals::BindNames 绑定用）。

- 返回：名字数组引用。
#### `ScriptNameTable::Count`（方法）

```cpp
SizeType Count() const noexcept
```

已驻留名字数量。

- 返回：数量。
#### `ScriptNameTable::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

是否为空。

- 返回：为空返回 true。
#### `ScriptGlobals`（类型）

```cpp
class ScriptGlobals final {
```

槽式全局表：编译期用名字表把全局变量解析成槽下标（GetGlobalSlot / SetGlobalSlot），运行期宿主用名字读写（GetGlobal / SetGlobal）。

#### `ScriptGlobals::BindNames`（方法）

```cpp
void BindNames(const std::vector<std::string>* table)
```

绑定模块名字表（槽下标与名字表下标一一对应）。 **持有副本**：传入的表通常属于临时的编译产物（ScriptModule）， 存指针会在模块销毁后悬垂。同名槽位继承既有值 —— 跨执行的全局 （前一轮脚本定义的函数 / 变量）必须在新模块下继续可见。

- 参数 `table`：模块的名字表。
#### `ScriptGlobals::Slots`（方法）

```cpp
const std::vector<ScriptValue>& Slots() const noexcept
```

全部槽值（垃圾回收的根遍历用）。

- 返回：槽值数组引用。
#### `ScriptGlobals::DynamicValues`（方法）

```cpp
const std::vector<ScriptValue>& DynamicValues() const noexcept
```

按名字键控的全局值（垃圾回收的根遍历用）。

- 返回：名字键控值数组引用。
#### `ScriptGlobals::GetGlobalSlot`（方法）

```cpp
ASL_FORCEINLINE ScriptValue GetGlobalSlot(UInt32 slot) const
```

读槽（按当前绑定名字表把槽 id 解析成名字，再到名字键控的 全局存储取值 —— 跨模块 / 跨执行的全局以名字为持久键）。

- 参数 `slot`：槽下标（模块本地名字 id）。
- 返回：值；无法解析为 undefined。
#### `ScriptGlobals::SetGlobalSlot`（方法）

```cpp
ASL_FORCEINLINE void SetGlobalSlot(UInt32 slot, const ScriptValue& value)
```

写槽（按名字键控；无名字上下文时退回位置槽）。

- 参数 `slot`：槽下标。
- 参数 `value`：值。
#### `ScriptGlobals::SlotRefRead`（方法）

```cpp
ASL_FORCEINLINE const ScriptValue& SlotRefRead(UInt32 slot) const
```

按槽取得只读引用（VM 热路径）：不创建动态槽，未解析时返回静态 undefined。

- 参数 `slot`：槽下标。
- 返回：值引用。
#### `ScriptGlobals::SlotRef`（方法）

```cpp
ASL_FORCEINLINE ScriptValue& SlotRef(UInt32 slot)
```

按槽取得可写引用（VM 热路径）：缺失时按需创建动态槽。

- 参数 `slot`：槽下标。
- 返回：可写值引用。
#### `ScriptGlobals::GlobalCount`（方法）

```cpp
SizeType GlobalCount() const noexcept
```

全局数量（仅名字键控的动态全局，不含模块局部名）。

- 返回：数量。
#### `ScriptGlobals::GlobalNameAt`（方法）

```cpp
std::string_view GlobalNameAt(SizeType index) const
```

按位置取全局名。

- 参数 `index`：下标。
- 返回：名字视图；越界为空。
#### `ScriptGlobals::HasGlobal`（方法）

```cpp
bool HasGlobal(std::string_view name) const
```

是否存在指定名字的全局。

- 参数 `name`：名字。
- 返回：存在返回 true。
#### `ScriptGlobals::RemoveGlobal`（方法）

```cpp
bool RemoveGlobal(std::string_view name)
```

删除指定名字的全局，并修正绑定槽映射。

- 参数 `name`：名字。
- 返回：删除成功返回 true。
#### `ScriptGlobals::GetGlobal`（方法）

```cpp
ScriptValue GetGlobal(std::string_view name) const
```

按名字读全局（宿主路径）。

- 参数 `name`：名字。
- 返回：值；不存在为 undefined。
#### `ScriptGlobals::SetGlobal`（方法）

```cpp
void SetGlobal(std::string_view name, const ScriptValue& value)
```

按名字写全局（宿主路径；不存在则追加动态槽）。

- 参数 `name`：名字。
- 参数 `value`：值。
#### `ScriptGlobals::NameOf`（方法）

```cpp
std::string_view NameOf(UInt32 id) const
```

反查名字表文本（GetFieldById 的热路径用）。

- 参数 `id`：驻留 id。
- 返回：文本视图；越界为空。
#### `ScriptValueToJson`（方法）

```cpp
inline Serialization::JsonValue ScriptValueToJson( ScriptRuntime& runtime, const ScriptValue& value, UInt32 depth = 0)
```

脚本值 → JSON 文档（JSON.stringify 的转换核心）。

- 参数 `runtime`：运行时（读数组 / 对象池）。
- 参数 `value`：脚本值。
- 参数 `depth`：递归深度（防环）。
- 返回：JSON 文档。
#### `JsonToScriptValue`（方法）

```cpp
inline ScriptValue JsonToScriptValue(ScriptRuntime& runtime, const Serialization::JsonValue& value)
```

JSON 文档 → 脚本值（JSON.parse 的转换核心）。

- 参数 `runtime`：运行时（创建数组 / 对象）。
- 参数 `value`：JSON 值。
- 返回：脚本值。
#### `ScriptRuntime`（类型）

```cpp
class ScriptRuntime final {
```

脚本运行时：句柄池、全局表、宿主函数表与执行预算。

#### `ScriptRuntime::ScriptArray`（类型）

```cpp
struct ScriptArray final {
```

数组池元素。

#### `ScriptRuntime::ScriptArray::Items`（字段）

```cpp
std::vector<ScriptValue> Items
```

元素。

#### `ScriptRuntime::ScriptField`（类型）

```cpp
struct ScriptField final {
```

对象字段。

#### `ScriptRuntime::ScriptField::Key`（字段）

```cpp
std::string Key
```

键（UTF-8）。

#### `ScriptRuntime::ScriptField::Id`（字段）

```cpp
Int32 Id = -1
```

编译期驻留 id（-1 = 无）。

#### `ScriptRuntime::ScriptField::Value`（字段）

```cpp
ScriptValue Value
```

值。

#### `ScriptRuntime::ScriptObject`（类型）

```cpp
struct ScriptObject final {
```

对象池元素。

#### `ScriptRuntime::ScriptObject::Fields`（字段）

```cpp
Collections::List<ScriptField> Fields
```

字段序列（插入序）。

#### `ScriptRuntime::ScriptObject::CachedFieldId`（字段）

```cpp
mutable Int32 CachedFieldId = -1
```

最近一次按驻留 id 命中的字段下标与 id（形状缓存，-1 表示无效）。

- 说明：字段只追加、按 id 查表是脚本对象访问的最热路径；缓存「上一次命中的 (id, 下标)」后，同一形状上的重复访问（`o.x += 1` 之类）由 O(字段数) 降为 O(1)。删除字段会让后续下标位移，因此在删除时置为失效。
#### `ScriptRuntime::ScriptObject::CachedFieldIndex`（字段）

```cpp
mutable UInt32 CachedFieldIndex
```

与 CachedFieldId 对应的字段下标。

#### `ScriptRuntime::ScriptObject::FindById`（方法）

```cpp
const ScriptValue* FindById(Int32 id) const noexcept
```

按驻留 id 取字段值指针（带最近命中缓存）。

- 参数 `id`：驻留键 id。
- 返回：字段值指针；不存在时返回 nullptr。
#### `ScriptRuntime::ScriptObject::FindById`（方法）

```cpp
ScriptValue* FindById(Int32 id) noexcept
```

按驻留 id 取可写字段指针（热路径原地更新用）。

- 参数 `id`：驻留键 id。
- 返回：字段值指针；不存在时返回 nullptr。
#### `ScriptRuntime::ScriptObject::InvalidateFieldCache`（方法）

```cpp
void InvalidateFieldCache() const noexcept
```

让形状缓存失效（字段删除 / 下标位移后调用）。

#### `ScriptRuntime::FunctionInfo`（类型）

```cpp
struct FunctionInfo final {
```

脚本函数池元素。

#### `ScriptRuntime::FunctionInfo::Name`（字段）

```cpp
String Name
```

函数名（调试 / 错误信息）。

#### `ScriptRuntime::FunctionInfo::ChunkIndex`（字段）

```cpp
UInt32 ChunkIndex
```

所属 chunk 下标（跨模块调用时可能无效）。

#### `ScriptRuntime::FunctionInfo::OwnerModule`（字段）

```cpp
const void* OwnerModule = nullptr
```

所属模块（弱引用，仅用于同模块判定）。

#### `ScriptRuntime::FunctionInfo::Body`（字段）

```cpp
Memory::SharedPointer<const struct ScriptChunk> Body
```

函数体（跨模块 / 闭包自带函数体）。

#### `ScriptRuntime::FunctionInfo::ParameterCount`（字段）

```cpp
UInt32 ParameterCount
```

形参数量。

#### `ScriptRuntime::FunctionInfo::Captures`（字段）

```cpp
std::vector<ScriptCapture> Captures
```

捕获描述（与闭包环境单元一一对应）。

#### `ScriptRuntime::FunctionInfo::Environment`（字段）

```cpp
UInt32 Environment = InvalidEnvironment
```

闭包环境句柄（InvalidHandle = 无）。

#### `ScriptRuntime::InvalidEnvironment`（字段）

```cpp
static constexpr UInt32 InvalidEnvironment = 0xFFFFFFFFu
```

无效环境句柄。

#### `ScriptRuntime::ScriptRuntime`（方法）

```cpp
ScriptRuntime()
```

构造（安装标准库）。

#### `ScriptRuntime::ScriptRuntime`（方法）

```cpp
ScriptRuntime(const ScriptRuntime&)
```

函数 `ScriptRuntime`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ScriptRuntime&`。
- 返回：操作结果。
#### `ScriptRuntime::operator`（方法）

```cpp
ScriptRuntime& operator=(const ScriptRuntime&)
```

函数 `operator`：按参数完成对应操作。

- 参数 `arg1`：输入参数 `const ScriptRuntime&`。
- 返回：操作结果。
#### `ScriptRuntime::ResetSteps`（方法）

```cpp
void ResetSteps() noexcept
```

复位步数计数。

#### `ScriptRuntime::Steps`（方法）

```cpp
SizeType Steps() const noexcept
```

读取已消耗的步数（供嵌套 Invoke 保存外层预算）。

- 返回：步数。
#### `ScriptRuntime::RestoreSteps`（方法）

```cpp
void RestoreSteps(SizeType value) noexcept
```

恢复步数计数（嵌套 Invoke 返回后恢复外层预算）。

- 参数 `value`：步数。
#### `ScriptRuntime::Tick`（方法）

```cpp
bool Tick() noexcept
```

步数预算推进。

- 返回：未超预算返回 true。
#### `ScriptRuntime::AdvanceSteps`（方法）

```cpp
bool AdvanceSteps(SizeType count) noexcept
```

批量推进步数预算（JIT 循环退出时按实际执行的字节码指令数记账）。

- 参数 `count`：本次执行的指令条数。
- 返回：累计步数未超上限返回 true。
#### `ScriptRuntime::SetMaxSteps`（方法）

```cpp
void SetMaxSteps(SizeType limit) noexcept
```

设置单次执行的最大指令数。

- 参数 `limit`：上限。
#### `ScriptRuntime::MaxSteps`（方法）

```cpp
SizeType MaxSteps() const noexcept
```

读取步数上限。

- 返回：上限。
#### `ScriptRuntime::BeginExecution`（方法）

```cpp
void BeginExecution() noexcept
```

记录执行基线（进入 Execute / Invoke 时调用）。

#### `ScriptRuntime::EndExecution`（方法）

```cpp
void EndExecution(const ScriptValue* root = nullptr) noexcept
```

结束执行（复位步数；可带结果根值）。

- 参数 `root`：结果根值（保留其字符串缓冲语义）。
#### `ScriptRuntime::Output`（方法）

```cpp
String& Output() noexcept
```

输出缓冲（print / io.write 落点）。

- 返回：文本引用。
#### `ScriptRuntime::Output`（方法）

```cpp
const String& Output() const noexcept
```

输出缓冲（只读）。

- 返回：文本引用。
#### `ScriptRuntime::ClearOutput`（方法）

```cpp
void ClearOutput() noexcept
```

清空输出。

#### `ScriptRuntime::HostError`（方法）

```cpp
const String& HostError() const noexcept
```

宿主错误（Native 回调写入，VM 转成脚本错误）。

- 返回：错误文本。
#### `ScriptRuntime::SetHostError`（方法）

```cpp
void SetHostError(const String& message)
```

写入宿主错误。

- 参数 `message`：错误文本。
#### `ScriptRuntime::SetHostError`（方法）

```cpp
void SetHostError(const std::string& message)
```

写入宿主错误（std::string 重载）。

- 参数 `message`：错误文本。
#### `ScriptRuntime::ClearHostError`（方法）

```cpp
void ClearHostError() noexcept
```

清除宿主错误。

#### `ScriptRuntime::CreateArray`（方法）

```cpp
ScriptValue CreateArray(const ScriptValue* items, SizeType count)
```

创建数组（拷贝入参元素）。

- 参数 `items`：元素指针。
- 参数 `count`：元素数。
- 返回：数组值。
#### `ScriptRuntime::KeysOf`（方法）

```cpp
ScriptValue KeysOf(const ScriptValue& value)
```

枚举一个值的键：对象按字段插入序返回字段名，数组返回下标文本， 其他类型返回空数组（for...in 的取键语义）。

- 参数 `value`：被枚举的值。
- 返回：键名数组。
#### `ScriptRuntime::CreateObject`（方法）

```cpp
ScriptValue CreateObject()
```

创建空对象。

- 返回：对象值。
#### `ScriptRuntime::ScriptGcStatistics`（类型）

```cpp
struct ScriptGcStatistics final {
```

垃圾回收统计。

#### `ScriptRuntime::ScriptGcStatistics::Collections`（字段）

```cpp
UInt64 Collections
```

已完成的回收轮数。

#### `ScriptRuntime::ScriptGcStatistics::ReclaimedArrays`（字段）

```cpp
UInt64 ReclaimedArrays
```

累计回收的数组槽数量。

#### `ScriptRuntime::ScriptGcStatistics::ReclaimedObjects`（字段）

```cpp
UInt64 ReclaimedObjects
```

累计回收的对象槽数量。

#### `ScriptRuntime::ScriptGcStatistics::ReclaimedFunctions`（字段）

```cpp
UInt64 ReclaimedFunctions
```

累计回收的函数槽数量。

#### `ScriptRuntime::ScriptGcStatistics::ReclaimedEnvironments`（字段）

```cpp
UInt64 ReclaimedEnvironments
```

累计回收的闭包环境槽数量。

#### `ScriptRuntime::ScriptGcStatistics::TrimmedSlots`（字段）

```cpp
UInt64 TrimmedSlots
```

压缩时释放的尾部槽数量。

#### `ScriptRuntime::ScriptGcStatistics::LiveArrays`（字段）

```cpp
SizeType LiveArrays
```

当前存活的数组数量。

#### `ScriptRuntime::ScriptGcStatistics::LiveObjects`（字段）

```cpp
SizeType LiveObjects
```

当前存活的对象数量。

#### `ScriptRuntime::ScriptGcStatistics::LiveFunctions`（字段）

```cpp
SizeType LiveFunctions
```

当前存活的函数数量。

#### `ScriptRuntime::ScriptGcStatistics::LiveEnvironments`（字段）

```cpp
SizeType LiveEnvironments
```

当前存活的闭包环境数量。

#### `ScriptRuntime::ScriptGcStatistics::PoolCapacity`（字段）

```cpp
SizeType PoolCapacity
```

四个池的当前容量合计（压缩后应显著下降）。

#### `ScriptRuntime::SetGarbageCollectorEnabled`（方法）

```cpp
void SetGarbageCollectorEnabled(bool enabled) noexcept
```

是否启用垃圾回收（默认关闭；关闭时池只追加、行为与旧版一致）。

- 参数 `enabled`：启用为 true。
#### `ScriptRuntime::GarbageCollectorEnabled`（方法）

```cpp
bool GarbageCollectorEnabled() const noexcept
```

垃圾回收是否启用。

- 返回：启用时返回 true。
#### `ScriptRuntime::SetGcThreshold`（方法）

```cpp
void SetGcThreshold(UInt64 allocations) noexcept
```

设置自动回收阈值（累计分配次数）。

- 参数 `allocations`：阈值；0 表示不自动回收，只能显式调用。
#### `ScriptRuntime::PinValue`（方法）

```cpp
void PinValue(const ScriptValue& value)
```

把一个值固定为 GC 根：宿主持有的句柄（回调、绑定对象等）必须固定， 否则一旦回收，句柄槽会被后续分配复用，宿主侧就会读到不相干的对象。

- 参数 `value`：要固定的值（按句柄与类型匹配）。
#### `ScriptRuntime::UnpinValue`（方法）

```cpp
void UnpinValue(const ScriptValue& value)
```

取消固定（按句柄与类型移除一条记录）。

- 参数 `value`：要取消固定的值。
#### `ScriptRuntime::PinnedRootCount`（方法）

```cpp
SizeType PinnedRootCount() const noexcept
```

已固定的根数量。

- 返回：根数量。
#### `ScriptRuntime::SetGcRootVisitor`（方法）

```cpp
void SetGcRootVisitor(void (*visitor)(void* context, ScriptRuntime& runtime), void* context) noexcept
```

注册额外的根访问器：虚拟机用它把操作数栈、帧局部窗口、栈顶缓存等内部根 交给回收器；访问器内部调用 `MarkValue` 逐个标记。

- 参数 `visitor`：访问器函数指针（可为 nullptr 取消注册）。
- 参数 `context`：传给访问器的上下文（通常是虚拟机实例）。
#### `ScriptRuntime::GcPending`（方法）

```cpp
bool GcPending() const noexcept
```

是否已请求回收（分配超过阈值时置位，由虚拟机在安全点触发）。

- 返回：需要回收时返回 true。
#### `ScriptRuntime::void`（方法）

```cpp
void (*GcRootVisitorFn() const noexcept)(void*, ScriptRuntime&)
```

当前根访问器（嵌套执行时由内层保存、退出时恢复，形成根链）。

- 返回：访问器函数指针；未注册时为 nullptr。
#### `ScriptRuntime::GcRootVisitorContext`（方法）

```cpp
void* GcRootVisitorContext() const noexcept
```

当前根访问器的上下文。

- 返回：上下文指针。
#### `ScriptRuntime::MarkValue`（方法）

```cpp
void MarkValue(const ScriptValue& value)
```

标记一个值可达的全部堆对象（回收器内部与根访问器使用）。

- 参数 `value`：根值。
#### `ScriptRuntime::MarkEnvironment`（方法）

```cpp
void MarkEnvironment(UInt32 environment)
```

标记一个闭包环境为根（虚拟机用它保护调用帧正在使用的环境， 环境句柄并不是 `ScriptValue`，所以不能走 `MarkValue`）。

- 参数 `environment`：环境句柄；无效句柄直接忽略。
#### `ScriptRuntime::GcStatistics`（方法）

```cpp
const ScriptGcStatistics& GcStatistics() const noexcept
```

当前统计快照。

- 返回：统计引用。
#### `ScriptRuntime::CollectGarbage`（方法）

```cpp
bool CollectGarbage()
```

执行一轮标记-清除 + 压缩：标记从根可达的数组 / 对象 / 函数 / 闭包环境， 未标记的槽被清空并进入空闲链复用，尾部空槽被裁掉，存活数组元素缓冲收缩。

- 返回：真正执行了回收返回 true（未启用 GC 时返回 false）。
#### `ScriptRuntime::AddGcRoot`（方法）

```cpp
void AddGcRoot(const ScriptValue& value)
```

追加一个额外的临时根（宿主在一次调用期间临时持有的值）。

- 参数 `value`：值。
#### `ScriptRuntime::ClearGcRoots`（方法）

```cpp
void ClearGcRoots()
```

清空额外根（通常在返回宿主前清除）。

#### `ScriptRuntime::CreateNamedObject`（方法）

```cpp
ScriptValue CreateNamedObject(const UInt32* keyIds, const ScriptValue* values, SizeType pairs)
```

创建带初始字段的对象（对象字面量快路径；键为名字表 id）。

- 参数 `keyIds`：键的名字表 id 数组。
- 参数 `values`：值。
- 参数 `pairs`：键值对数。
- 返回：对象值。
#### `ScriptRuntime::UniqueStringBuffer`（方法）

```cpp
ScriptStringBuffer* UniqueStringBuffer(ScriptValue& value)
```

取「唯一持有」的字符串缓冲（写时复制）：共享时先克隆一份独立文本再返回。

- 参数 `value`：字符串槽值；函数返回后它指向可安全原地追加的缓冲。
- 返回：可原地追加的缓冲；值不是字符串时返回 nullptr。
- 说明：JIT 的「追加循环」（`s = s + '字面量'`）需要把 N 轮追加折叠成一次批量填充， 前提是槽里的缓冲只被这一处引用；共享时克隆一次（O(当前长度)）即可， 之后所有轮次都是原地追加，语义与逐轮拼接完全一致。
#### `ScriptRuntime::CreateEnvironment`（方法）

```cpp
UInt32 CreateEnvironment(const std::vector<ScriptValue>& cells)
```

创建闭包环境（单元槽）。

- 参数 `cells`：初始单元。
- 返回：环境句柄。
#### `ScriptRuntime::CreateEnvironment`（方法）

```cpp
UInt32 CreateEnvironment(SizeType cellCount)
```

创建全 undefined 的闭包环境。

- 参数 `cellCount`：单元数量。
- 返回：环境句柄。
#### `ScriptRuntime::GetCapture`（方法）

```cpp
ScriptValue GetCapture(UInt32 environment, UInt32 slot) const
```

读环境单元。

- 参数 `environment`：环境句柄。
- 参数 `slot`：单元槽。
- 返回：值；无效句柄为 undefined。
#### `ScriptRuntime::EnvironmentSlots`（方法）

```cpp
std::vector<ScriptValue>* EnvironmentSlots(UInt32 environment) noexcept
```

闭包环境的单元数组（JIT 内联闭包体时直接读写数值单元用）。

- 参数 `environment`：环境句柄。
- 返回：单元数组指针；句柄无效时返回 nullptr。
#### `ScriptRuntime::SetCapture`（方法）

```cpp
void SetCapture(UInt32 environment, UInt32 slot, const ScriptValue& value)
```

写环境单元。

- 参数 `environment`：环境句柄。
- 参数 `slot`：单元槽。
- 参数 `value`：值。
#### `ScriptRuntime::CreateFunction`（方法）

```cpp
ScriptValue CreateFunction(const FunctionInfo& info)
```

创建脚本函数值。

- 参数 `info`：函数信息。
- 返回：函数值。
#### `ScriptRuntime::GetFunction`（方法）

```cpp
const FunctionInfo* GetFunction(UInt32 handle) const
```

读脚本函数信息。

- 参数 `handle`：函数句柄。
- 返回：信息指针；越界为 nullptr。
#### `ScriptRuntime::CreateHostFunction`（方法）

```cpp
ScriptValue CreateHostFunction(HostFunction function)
```

创建宿主函数值（std::function 入池）。

- 参数 `function`：宿主函数。
- 返回：Native 值。
#### `ScriptRuntime::RegisterHost`（方法）

```cpp
void RegisterHost(const std::string& name, HostFunction function)
```

注册全局宿主函数（等价 SetGlobal(name, CreateHostFunction)）。

- 参数 `name`：脚本可见的名字。
- 参数 `function`：宿主函数。
#### `ScriptRuntime::RegisterNative`（方法）

```cpp
void RegisterNative(const std::string& name, NativeCallback callback, void* context = nullptr)
```

注册零类型擦除的原生函数（包一层入池）。

- 参数 `name`：脚本可见的名字。
- 参数 `callback`：函数指针。
- 参数 `context`：宿主上下文。
#### `ScriptRuntime::CallHost`（方法）

```cpp
ScriptValue CallHost(UInt32 handle, const ScriptValue* arguments, SizeType argumentCount)
```

调用宿主函数句柄。

- 参数 `handle`：宿主函数句柄。
- 参数 `arguments`：参数视图。
- 参数 `argumentCount`：参数数。
- 返回：返回值；越界句柄为 undefined。
#### `ScriptRuntime::Arrays`（方法）

```cpp
std::vector<ScriptArray>& Arrays() noexcept
```

数组池。

- 返回：池引用。
#### `ScriptRuntime::Arrays`（方法）

```cpp
const std::vector<ScriptArray>& Arrays() const noexcept
```

数组池（只读）。

- 返回：池引用。
#### `ScriptRuntime::Objects`（方法）

```cpp
std::vector<ScriptObject>& Objects() noexcept
```

对象池。

- 返回：池引用。
#### `ScriptRuntime::Objects`（方法）

```cpp
const std::vector<ScriptObject>& Objects() const noexcept
```

对象池（只读）。

- 返回：池引用。
#### `ScriptRuntime::Globals`（方法）

```cpp
ScriptGlobals& Globals() noexcept
```

全局表。

- 返回：全局表引用。
#### `ScriptRuntime::BindNames`（方法）

```cpp
void BindNames(const std::vector<std::string>* names)
```

绑定模块名字表。

- 参数 `names`：模块名字表（名字数组）。
#### `ScriptRuntime::GetGlobal`（方法）

```cpp
ScriptValue GetGlobal(std::string_view name) const
```

读全局。

- 参数 `name`：名字。
- 返回：值。
#### `ScriptRuntime::SetGlobal`（方法）

```cpp
void SetGlobal(std::string_view name, const ScriptValue& value)
```

写全局。

- 参数 `name`：名字。
- 参数 `value`：值。
#### `ScriptRuntime::GlobalNames`（方法）

```cpp
std::vector<String> GlobalNames() const
```

枚举全局名（含内建函数与脚本全局，按创建顺序）。

- 返回：名字列表。
#### `ScriptRuntime::HasGlobal`（方法）

```cpp
bool HasGlobal(std::string_view name) const
```

是否存在指定全局。

- 参数 `name`：名字。
- 返回：存在返回 true。
#### `ScriptRuntime::RemoveGlobal`（方法）

```cpp
bool RemoveGlobal(std::string_view name)
```

删除指定全局。

- 参数 `name`：名字。
- 返回：删除成功返回 true。
#### `ScriptRuntime::GetGlobalSlot`（方法）

```cpp
ScriptValue GetGlobalSlot(UInt32 slot) const
```

读全局槽。

- 参数 `slot`：槽下标。
- 返回：值。
#### `ScriptRuntime::SetGlobalSlot`（方法）

```cpp
void SetGlobalSlot(UInt32 slot, const ScriptValue& value)
```

写全局槽。

- 参数 `slot`：槽下标。
- 参数 `value`：值。
#### `ScriptRuntime::ReadGlobalRef`（方法）

```cpp
ASL_FORCEINLINE const ScriptValue& ReadGlobalRef(UInt32 slot) const
```

读全局槽引用（VM 热路径，不复制、不创建动态槽）。

- 参数 `slot`：槽下标。
- 返回：值引用。
#### `ScriptRuntime::WriteGlobalRef`（方法）

```cpp
ASL_FORCEINLINE ScriptValue& WriteGlobalRef(UInt32 slot)
```

写全局槽引用（VM 热路径，缺失时按需创建）。

- 参数 `slot`：槽下标。
- 返回：可写引用。
#### `ScriptRuntime::GetField`（方法）

```cpp
ScriptValue GetField(const ScriptValue& target, std::string_view name) const
```

读属性（length 特判 + 数组下标名）。

- 参数 `target`：目标值。
- 参数 `name`：属性名。
- 返回：属性值。
#### `ScriptRuntime::HasProperty`（方法）

```cpp
bool HasProperty(const ScriptValue& target, const ScriptValue& key) const
```

属性是否存在（`key in target`）：对象按字段名、数组按下标或 length、字符串按下标或 length；其他类型恒为 false。

- 参数 `target`：目标值。
- 参数 `key`：属性名 / 下标。
- 返回：存在返回 true。
#### `ScriptRuntime::GetFieldById`（方法）

```cpp
ScriptValue GetFieldById(const ScriptValue& target, UInt32 id) const
```

按驻留 id 读属性（VM 热路径）。

- 参数 `target`：目标值。
- 参数 `id`：名字 id。
- 返回：属性值。
#### `ScriptRuntime::SetField`（方法）

```cpp
void SetField(const ScriptValue& target, std::string_view name, const ScriptValue& value)
```

写属性。

- 参数 `target`：目标值。
- 参数 `name`：属性名。
- 参数 `value`：值。
#### `ScriptRuntime::SetFieldById`（方法）

```cpp
void SetFieldById(const ScriptValue& target, UInt32 id, const ScriptValue& value)
```

按驻留 id 写属性（VM 热路径）。

- 参数 `target`：目标值。
- 参数 `id`：名字 id。
- 参数 `value`：值。
#### `ScriptRuntime::FindFieldById`（方法）

```cpp
ScriptValue* FindFieldById(const ScriptValue& target, UInt32 id)
```

按驻留 id 查找对象字段的可写指针（热路径原地更新用）。

- 参数 `target`：目标值。
- 参数 `id`：名字 id。
- 返回：字段值指针；目标非对象或字段不存在时返回 nullptr。
#### `ScriptRuntime::DeleteField`（方法）

```cpp
bool DeleteField(const ScriptValue& target, std::string_view name)
```

删除对象字段（对应 JS 的 delete 运算符）。

- 参数 `target`：目标值。
- 参数 `name`：字段名。
- 返回：目标是对象返回 true（字段不存在也算删除成功）。
#### `ScriptRuntime::DeleteFieldById`（方法）

```cpp
bool DeleteFieldById(const ScriptValue& target, UInt32 id)
```

按驻留 id 删除对象字段（VM 热路径）。

- 参数 `target`：目标值。
- 参数 `id`：名字 id。
- 返回：目标是对象返回 true。
#### `ScriptRuntime::DeleteIndex`（方法）

```cpp
bool DeleteIndex(const ScriptValue& target, const ScriptValue& indexValue)
```

删除下标元素：数组置为 undefined，对象按字符串键删字段。

- 参数 `target`：目标值。
- 参数 `indexValue`：下标值。
- 返回：删除成功返回 true。
#### `ScriptRuntime::GetIndex`（方法）

```cpp
ScriptValue GetIndex(const ScriptValue& target, const ScriptValue& indexValue) const
```

按下标读（数组 / 对象字符串键 / 字符串字符）。

- 参数 `target`：目标值。
- 参数 `indexValue`：下标值。
- 返回：元素值。
#### `ScriptRuntime::SetIndex`（方法）

```cpp
void SetIndex(const ScriptValue& target, const ScriptValue& indexValue, const ScriptValue& value)
```

按下标写（数组自动扩容；对象字符串键）。

- 参数 `target`：目标值。
- 参数 `indexValue`：下标值。
- 参数 `value`：值。
#### `ScriptRuntime::Length`（方法）

```cpp
ScriptValue Length(const ScriptValue& target) const
```

length 语义（字符串 / 数组 / Lua 表 = 从 1 起连续整数键数）。

- 参数 `target`：目标值。
- 返回：长度值。
#### `ScriptRuntime::Equals`（方法）

```cpp
bool Equals(const ScriptValue& left, const ScriptValue& right, bool deep) const
```

相等判定（=== / == 共用；deep = 递归比较数组 / 对象）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 参数 `deep`：数组 / 对象逐元素比较。
- 返回：是否相等。
#### `ScriptRuntime::Add`（方法）

```cpp
ScriptValue Add(const ScriptValue& left, const ScriptValue& right) const
```

加法（数值加 / 字符串拼接；其余按数值）。

- 参数 `left`：左值。
- 参数 `right`：右值。
- 返回：结果。
#### `ScriptRuntime::ToStringValue`（方法）

```cpp
String ToStringValue(const ScriptValue& value) const
```

文本化（print / 拼接 / JSON 键）。

- 参数 `value`：值。
- 返回：文本。
#### `ScriptRuntime::ToNumber`（方法）

```cpp
static Float64 ToNumber(const ScriptValue& value) noexcept
```

数值化（静态）。

- 参数 `value`：值。
- 返回：数值。
#### `ScriptRuntime::JavaScriptTruthy`（方法）

```cpp
static bool JavaScriptTruthy(const ScriptValue& value) noexcept
```

JavaScript 真值语义（静态）。

- 参数 `value`：值。
- 返回：真值。
#### `ScriptRuntime::LuaTruthy`（方法）

```cpp
static bool LuaTruthy(const ScriptValue& value) noexcept
```

Lua 真值语义（只有 nil / false 为假；0 为真）。

- 参数 `value`：值。
- 返回：真值。
#### `ScriptRuntime::FormatNumber`（方法）

```cpp
static String FormatNumber(Float64 number)
```

数值 → 文本（最短往返表示；整数不带小数点）。

- 参数 `number`：数值。
- 返回：文本。
#### `ScriptRuntime::InstallStandardLibrary`（方法）

```cpp
void InstallStandardLibrary()
```

安装标准库（构造时调用一次）。

#### `ScriptRuntime::AllocateArraySlot`（方法）

```cpp
UInt32 AllocateArraySlot()
```

分配一个数组槽（优先复用空闲槽，并按阈值请求回收）。

- 返回：槽下标。
#### `ScriptRuntime::AllocateObjectSlot`（方法）

```cpp
UInt32 AllocateObjectSlot()
```

分配一个对象槽（优先复用空闲槽）。

- 返回：槽下标。
#### `ScriptRuntime::AllocateFunctionSlot`（方法）

```cpp
UInt32 AllocateFunctionSlot()
```

分配一个函数槽（优先复用空闲槽）。

- 返回：槽下标。
#### `ScriptRuntime::AllocateEnvironmentSlot`（方法）

```cpp
UInt32 AllocateEnvironmentSlot()
```

分配一个闭包环境槽（优先复用空闲槽）。

- 返回：槽下标。
#### `ArrayItems`（方法）

```cpp
inline const std::vector<ScriptValue>* ArrayItems( const ScriptRuntime& runtime, const ScriptValue& value)
```

取数组池元素（类型不符返回 nullptr）。

- 参数 `runtime`：运行时。
- 参数 `value`：值。
- 返回：元素指针；失败为 nullptr。
#### `MutableArrayItems`（方法）

```cpp
inline std::vector<ScriptValue>* MutableArrayItems( ScriptRuntime& runtime, const ScriptValue& value)
```

取数组池元素（可写）。

#### `MissingArgument`（方法）

```cpp
inline ScriptValue MissingArgument(ScriptRuntime& runtime, const char* name)
```

参数不足时报错并返回 undefined。

#### `NativeSplit`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeSplit(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

split(s, sep)：空分隔符按字符切。

#### `NativeJoin`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeJoin(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

join(a, sep)。

#### `NativeTrim`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeTrim(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

trim(s)。

#### `NativeUpper`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeUpper(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

upper(s)。

#### `NativeLower`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeLower(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

lower(s)。

#### `NativeSubstr`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeSubstr(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

substr(s, start[, len])：len 缺省到结尾；负 start 按零处理。

#### `NativeIndexOf`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeIndexOf(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

indexOf(容器, 值)：字符串首现位置 / 数组元素下标；无则 -1。

#### `NativeReplace`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeReplace(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

replace(s, from, to)：替换第一处。

#### `NativeRepeat`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeRepeat(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

repeat(s, n)。

#### `NativeIncludes`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeIncludes(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

includes(s, needle)：字符串包含或数组按严格相等查找。

#### `NativeStartsWith`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeStartsWith(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

startsWith(s, prefix)：字符串前缀判定（非字符串为 false）。

#### `NativeEndsWith`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeEndsWith(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

endsWith(s, suffix)：字符串后缀判定（非字符串为 false）。

#### `NativeLastIndexOf`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeLastIndexOf(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

lastIndexOf(s, needle)：字符串或数组的最后一个匹配下标。

#### `PadText`（方法）

```cpp
static inline String PadText(const String& text, const String& pad, SizeType target, bool atStart)
```

把文本用 pad 重复填充到目标长度（padStart 用）。

#### `NativePadStart`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativePadStart(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

padStart(s, length[, pad])：左侧填充到目标长度。

#### `NativePadEnd`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativePadEnd(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

padEnd(s, length[, pad])：右侧填充到目标长度。

#### `NativeTrimStart`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeTrimStart(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

trimStart(s)：去掉前导空白。

#### `NativeTrimEnd`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeTrimEnd(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

trimEnd(s)：去掉尾部空白。

#### `NativeSubstring`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeSubstring(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

substring(s, start[, end])：两端钳制，start 大于 end 时交换。

#### `NativeCharAt`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeCharAt(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

charAt(s, index)：按字节返回单个字符；越界返回空串。

#### `NativeCharCodeAt`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeCharCodeAt(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

charCodeAt(s, index)：返回字节值；越界返回 NaN。

#### `NativeFromCharCode`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeFromCharCode(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

fromCharCode(...)：按 UTF-16 码元构造字符串（代理项各自编码）。

#### `NativeCodePointAt`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeCodePointAt(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

codePointAt(s, index)：按 UTF-8 解码一个码点；越界返回 undefined。

#### `NativeFromCodePoint`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeFromCodePoint(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

fromCodePoint(...)：按码点构造 UTF-8 文本；非法码点忽略。

#### `NativeReplaceAll`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeReplaceAll(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

replaceAll(s, from, to)：替换全部非重叠出现。

#### `AppendUtf8CodePoint`（方法）

```cpp
inline void ScriptRuntime::AppendUtf8CodePoint(String& text, UInt32 code)
```

按 UTF-8 写入一个码点（非法码点按 U+FFFD 处理）。

#### `DecodeUtf8CodePoint`（方法）

```cpp
inline bool ScriptRuntime::DecodeUtf8CodePoint(const String& text, SizeType index, UInt32& code)
```

从字节下标解码一个 UTF-8 码点（非法序列按单字节处理）。

#### `NativeConcat`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeConcat(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

concat(...)：数组参数展开、标量直接追加，返回新数组。

#### `NativeFill`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeFill(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

fill(a, value[, start[, end]])：原地填充并返回数组本身。

#### `FlattenInto`（方法）

```cpp
static inline void FlattenInto(ScriptRuntime& runtime, const ScriptValue& value, Int64 remaining, std::vector<ScriptValue>& items)
```

把值按剩余深度追加到展平结果。

#### `NativeFlat`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeFlat(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

flat(a[, depth])：按深度展平嵌套数组。

#### `NativePush`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativePush(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

push(a, ...)：追加并返回新长度。

#### `NativePop`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativePop(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

pop(a)：弹出尾部元素。

#### `NativeShift`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeShift(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

shift(a)：弹出头部元素。

#### `NativeSlice`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeSlice(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

slice(a, start[, end])：负下标从尾部计；end 缺省到结尾（不含）。

#### `NativeReverse`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeReverse(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

reverse(a)：原地反转并返回数组。

#### `NativeSort`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeSort(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

sort(a)：按数值升序（非数值按文本）原地排序并返回数组。

#### `NativeStr`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeStr(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

str(v)：文本化。

#### `NativeTonumber`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeTonumber(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

tonumber(v)：数值化（NaN 表示不可转换）。

#### `NativeBool`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeBool(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

bool(v)：按真值表转成布尔。

#### `NativeSum`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeSum(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

sum(a)：数组元素数值求和。

#### `NativeMin`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMin(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

min(a) / min(x, y)：数组最小元素或两值取小。

#### `NativeMax`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMax(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

max(a) / max(x, y)：数组最大元素或两值取大。

#### `NativeAbs`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeAbs(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

abs(x)。

#### `NativeFirst`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeFirst(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

first(a)：数组首元素（空数组为 undefined）。

#### `NativeLast`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeLast(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

last(a)：数组尾元素（空数组为 undefined）。

#### `NativeRange`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeRange(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

range(n) / range(start, end[, step])：等差整数数组。

#### `NativeLen`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeLen(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

len(v)：字符串 / 数组长度。

#### `NativePrint`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativePrint(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

print(...)：文本化各参数（空格分隔）+ 换行，写入 Output。

#### `NativeParseInt`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeParseInt(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

parseInt(s[, radix])：前缀解析；radix 支持 2..36。

#### `NativeParseFloat`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeParseFloat(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

parseFloat(s)：前缀解析浮点。

#### `NativeIsNaN`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeIsNaN(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

isNaN(x)。

#### `NativeIsFinite`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeIsFinite(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

isFinite(x)。

#### `NativeKeys`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeKeys(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

keys(obj) / Object.keys(obj)：插入序键数组。

#### `NativeValues`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeValues(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

Object.values(obj)：插入序值数组。

#### `NativeEntries`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeEntries(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

Object.entries(obj)：插入序 [key, value] 数组。

#### `NativeAssign`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeAssign(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

Object.assign(target, ...sources)：浅拷贝字段并返回目标。

#### `NativeObjectFromEntries`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeObjectFromEntries( ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

Object.fromEntries(pairs)：键值对数组 → 对象。

#### `NativeObjectHasOwn`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeObjectHasOwn( ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

Object.hasOwn(target, key)：自身属性存在判定。

#### `NativeArrayOf`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeArrayOf(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

Array.of(...)：按实参构造数组。

#### `NativeArrayFrom`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeArrayFrom(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

Array.from(value)：复制数组或按字节拆字符串；其他类型返回空数组。

#### `NativeNumberIsInteger`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeNumberIsInteger( ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Number.isInteger(value)：仅 Number 类型且为有限整数。

#### `NativeNumberIsSafeInteger`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeNumberIsSafeInteger( ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Number.isSafeInteger(value)：整数且 |v| ≤ 2^53-1。

#### `NativeIsArray`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeIsArray(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Array.isArray(value)。

#### `NativeNumberIsFinite`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeNumberIsFinite( ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Number.isFinite(value)：只接受 Number 类型。

#### `NativeNumberIsNaN`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeNumberIsNaN( ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Number.isNaN(value)：只接受 Number 类型。

#### `NumberArgument`（方法）

```cpp
inline Float64 NumberArgument(const ScriptValue* arguments, SizeType count, SizeType index)
```

读一个数值参数（缺省 NaN）。

#### `NativeMathAbs`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathAbs(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.abs：返回第一个参数的双精度绝对值。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：数值结果。
#### `NativeMathFloor`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathFloor(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.floor：向下取整。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：取整后的数值。
#### `NativeMathCeil`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathCeil(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.ceil：向上取整。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：取整后的数值。
#### `NativeMathRound`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathRound(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.round：按 JS 语义向 +∞ 取半（round(1.5)=2，round(-1.5)=-1）。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：舍入后的数值。
#### `NativeMathTrunc`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathTrunc(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.trunc：截断小数部分。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：截断后的数值。
#### `NativeMathSign`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathSign(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.sign：返回 -1、0 或 1。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：符号值；NaN 输入返回 0。
#### `NativeMathPow`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathPow(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.pow：计算第一个参数的第二个参数次幂。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：幂运算结果。
#### `NativeMathLog`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathLog(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.log：自然对数。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：对数值。
#### `NativeMathExp`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathExp(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.exp：自然指数。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：指数值。
#### `NativeMathSin`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathSin(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.sin：正弦（弧度）。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：正弦值。
#### `NativeMathCos`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathCos(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.cos：余弦（弧度）。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：余弦值。
#### `NativeMathTan`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathTan(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.tan：正切（弧度）。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：正切值。
#### `NativeMathAtan2`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathAtan2(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.atan2：按 y/x 返回反正切（弧度）。

- 参数 `arguments`：调用实参数组（y、x）。
- 参数 `count`：实参个数。
- 返回：反正切值。
#### `NativeMathHypot`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathHypot(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.hypot：返回两数平方和的平方根。

- 参数 `arguments`：调用实参数组（x、y）。
- 参数 `count`：实参个数。
- 返回：欧几里得范数。
#### `NativeMathSqrt`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathSqrt(ScriptRuntime&, const ScriptValue* arguments, SizeType count)
```

Math.sqrt：平方根。

- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：平方根；负数返回 NaN。
#### `NativeMathRandom`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeMathRandom(ScriptRuntime& runtime, const ScriptValue*, SizeType)
```

Math.random：返回 [0,1) 之间的均匀随机数。

- 参数 `runtime`：运行时，提供随机数引擎。
- 参数 `arg2`：未使用。
- 参数 `arg3`：未使用。
- 返回：随机数。
#### `NativeJsonStringify`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeJsonStringify(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

JSON.stringify：把第一个参数序列化为 JSON 文本；无参数返回 "null"。

- 参数 `runtime`：运行时。
- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：JSON 文本。
#### `NativeJsonParse`（方法）

```cpp
inline ScriptValue ScriptRuntime::NativeJsonParse(ScriptRuntime& runtime, const ScriptValue* arguments, SizeType count)
```

JSON.parse：解析 JSON 文本；缺参或解析失败时设置宿主错误并返回 undefined。

- 参数 `runtime`：运行时，用于写回错误。
- 参数 `arguments`：调用实参数组。
- 参数 `count`：实参个数。
- 返回：解析得到的脚本值。
#### `ScriptValueToJson`（方法）

```cpp
inline Serialization::JsonValue ScriptValueToJson( ScriptRuntime& runtime, const ScriptValue& value, UInt32 depth)
```

脚本值 → JSON 文档。

#### `JsonToScriptValue`（方法）

```cpp
inline ScriptValue JsonToScriptValue(ScriptRuntime& runtime, const Serialization::JsonValue& value)
```

JSON 文档 → 脚本值。

#### `ViewOf`（方法）

```cpp
inline std::string_view ViewOf(const String& text) noexcept
```

String → std::string_view（行内使用，不复制）。

- 参数 `text`：文本。
- 返回：视图。
#### `FormatNumberValue`（方法）

```cpp
inline String FormatNumberValue(Float64 number)
```

数值 → 文本（FormatNumber 的自由函数别名）。

- 参数 `number`：数值。
- 返回：文本。
#### `MakeScriptString`（方法）

```cpp
inline String MakeScriptString(const std::string& text)
```

std::string → ASL::String（诊断 / 错误信息桥接）。

- 参数 `text`：文本。
- 返回：文本。
## ASL/Scripting/ScriptValueFormatter.h

#### `ScriptValueFormatter`（类型）

```cpp
class ScriptValueFormatter final {
```

脚本值结构化文本格式化器。

#### `ScriptValueFormatter::Options`（类型）

```cpp
struct Options final {
```

格式化选项。

#### `ScriptValueFormatter::Options::IndentWidth`（字段）

```cpp
SizeType IndentWidth = 2
```

每级缩进空格数（仅 Pretty 为 true 时生效）。

#### `ScriptValueFormatter::Options::Pretty`（字段）

```cpp
bool Pretty = true
```

是否多行缩进输出。

#### `ScriptValueFormatter::Options::SortKeys`（字段）

```cpp
bool SortKeys = false
```

是否按字典序排序对象键。

#### `ScriptValueFormatter::Options::MaxDepth`（字段）

```cpp
SizeType MaxDepth = 32
```

容器最大展开深度；达到上限的非空容器输出 "..."。

#### `ScriptValueFormatter::Format`（方法）

```cpp
static String Format(ScriptRuntime& runtime, const ScriptValue& value, const Options& options)
```

按选项格式化脚本值。

- 参数 `runtime`：脚本运行时（读取数组/对象池）。
- 参数 `value`：待格式化的脚本值。
- 参数 `options`：格式化选项。
- 返回：文本结果。
#### `ScriptValueFormatter::Format`（方法）

```cpp
static String Format(ScriptRuntime& runtime, const ScriptValue& value)
```

以默认选项（两级缩进、多行、不排序）格式化脚本值。

- 参数 `runtime`：脚本运行时。
- 参数 `value`：待格式化的脚本值。
- 返回：多行文本。
#### `ScriptValueFormatter::Compact`（方法）

```cpp
static String Compact(ScriptRuntime& runtime, const ScriptValue& value)
```

紧凑单行格式化（无空格缩进）。

- 参数 `runtime`：脚本运行时。
- 参数 `value`：待格式化的脚本值。
- 返回：单行文本。
## ASL/Scripting/Scripting.h

#### `BytecodeVerify`（类型）

```cpp
class BytecodeVerify final {
```

字节码栈深度静态校验工具。

#### `BytecodeVerify::BytecodeVerify`（方法）

```cpp
BytecodeVerify()
```

静态类，禁止实例化。

#### `BytecodeVerify::IsValidEffectTable`（方法）

```cpp
static bool IsValidEffectTable(const Int8* effects, SizeType count) noexcept
```

检查栈实效表中每项是否处于 -8..8。

- 参数 `effects`：栈实效数组。
- 参数 `count`：表长度。
- 返回：全部合法返回 true。
#### `BytecodeVerify::Compute`（方法）

```cpp
static bool Compute(const UInt8* code, SizeType length, const UInt8* widths, SizeType widthCount, const Int8* effects, SizeType effectCount, SizeType initialDepth, SizeType& maxDepth, SizeType& finalDepth) noexcept
```

计算字节码执行后的峰值与末尾栈深。

- 参数 `code`：字节码缓冲。
- 参数 `length`：字节数。
- 参数 `widths`：宽度表。
- 参数 `widthCount`：宽度表长度。
- 参数 `effects`：栈实效表。
- 参数 `effectCount`：栈实效表长度。
- 参数 `initialDepth`：初始栈深。
- 参数 `maxDepth`：成功时写入执行期间峰值栈深。
- 参数 `finalDepth`：成功时写入末尾栈深。
- 返回：无下溢、截断与非法操作码返回 true；失败不改输出。
#### `BytecodeVerify::Verify`（方法）

```cpp
static bool Verify(const UInt8* code, SizeType length, const UInt8* widths, SizeType widthCount, const Int8* effects, SizeType effectCount, SizeType initialDepth, SizeType allowedMaxDepth, SizeType& finalDepth) noexcept
```

校验字节码栈深不越过指定上限。

- 参数 `code`：字节码缓冲。
- 参数 `length`：字节数。
- 参数 `widths`：宽度表。
- 参数 `widthCount`：宽度表长度。
- 参数 `effects`：栈实效表。
- 参数 `effectCount`：栈实效表长度。
- 参数 `initialDepth`：初始栈深。
- 参数 `allowedMaxDepth`：允许的最大栈深。
- 参数 `finalDepth`：成功时写入末尾栈深。
- 返回：合法且峰值不超过 allowedMaxDepth 返回 true。
#### `BytecodeWalk`（类型）

```cpp
class BytecodeWalk final {
```

按外部宽度表遍历字节码的工具。

#### `BytecodeWalk::BytecodeWalk`（方法）

```cpp
BytecodeWalk()
```

静态类，禁止实例化。

#### `BytecodeWalk::IsValidWidthTable`（方法）

```cpp
static bool IsValidWidthTable(const UInt8* widths, SizeType count) noexcept
```

检查宽度表中每项是否在 1..8 字节范围内。

- 参数 `widths`：宽度表。
- 参数 `count`：表长度。
- 返回：全部有效返回 true；空指针或零长度返回 false。
#### `BytecodeWalk::Next`（方法）

```cpp
static bool Next(const UInt8* code, SizeType length, const UInt8* widths, SizeType widthCount, SizeType& pc, SizeType& start, UInt8& opcode) noexcept
```

从字节码缓冲读取下一条指令。

- 参数 `code`：字节码缓冲。
- 参数 `length`：字节码长度。
- 参数 `widths`：宽度表。
- 参数 `widthCount`：宽度表长度。
- 参数 `pc`：读写程序计数器，成功时推进到下一条。
- 参数 `start`：成功时写入本条指令起始偏移。
- 参数 `opcode`：成功时写入操作码。
- 返回：指令完整且操作码有效返回 true；越界返回 false。
#### `BytecodeWalk::Count`（方法）

```cpp
static SizeType Count(const UInt8* code, SizeType length, const UInt8* widths, SizeType widthCount) noexcept
```

统计字节码中完整指令的条数。

- 参数 `code`：字节码缓冲。
- 参数 `length`：字节数。
- 参数 `widths`：宽度表。
- 参数 `widthCount`：宽度表长度。
- 返回：指令条数；尾部截断或非法操作码时返回已解析条数。
#### `BytecodeWalk::IsAligned`（方法）

```cpp
static bool IsAligned(const UInt8* code, SizeType length, const UInt8* widths, SizeType widthCount) noexcept
```

判断字节码能否被宽度表正好完整覆盖。

- 参数 `code`：字节码缓冲。
- 参数 `length`：字节数。
- 参数 `widths`：宽度表。
- 参数 `widthCount`：宽度表长度。
- 返回：无截断且无非法操作码返回 true；空字节码返回 true。
#### `BytecodeWalk::CountOpcode`（方法）

```cpp
static SizeType CountOpcode(const UInt8* code, SizeType length, const UInt8* widths, SizeType widthCount, UInt8 target) noexcept
```

统计指定操作码出现次数。

- 参数 `code`：字节码缓冲。
- 参数 `length`：字节数。
- 参数 `widths`：宽度表。
- 参数 `widthCount`：宽度表长度。
- 参数 `target`：目标操作码。
- 返回：完整指令中目标操作码出现次数。
#### `DebugLineEntry`（类型）

```cpp
struct DebugLineEntry {
```

一条 PC 到源码位置的映射记录。

#### `DebugLineEntry::Pc`（字段）

```cpp
UInt32 Pc
```

字节码程序计数器。

#### `DebugLineEntry::Line`（字段）

```cpp
UInt32 Line
```

1 基源码行号。

#### `DebugLineEntry::Column`（字段）

```cpp
UInt16 Column
```

0 基列号。

#### `DebugLineMap`（类型）

```cpp
class DebugLineMap final {
```

PC/源码行映射表的二分查询工具。

#### `DebugLineMap::DebugLineMap`（方法）

```cpp
DebugLineMap()
```

静态类，禁止实例化。

#### `DebugLineMap::IsSorted`（方法）

```cpp
static bool IsSorted(const DebugLineEntry* entries, SizeType count) noexcept
```

判断行映射表是否按 PC 升序。

- 参数 `entries`：映射数组。
- 参数 `count`：条目数。
- 返回：升序或空表返回 true。
#### `DebugLineMap::Lookup`（方法）

```cpp
static bool Lookup(const DebugLineEntry* entries, SizeType count, UInt32 pc, DebugLineEntry& entry) noexcept
```

查找不超过 pc 的最后一条映射记录。

- 参数 `entries`：升序映射数组。
- 参数 `count`：条目数。
- 参数 `pc`：字节码程序计数器。
- 参数 `entry`：成功时写入匹配记录。
- 返回：存在前驱记录返回 true；空表或 pc 小于首条返回 false。
#### `DebugLineMap::LineForPc`（方法）

```cpp
static bool LineForPc(const DebugLineEntry* entries, SizeType count, UInt32 pc, UInt32& line, UInt16& column) noexcept
```

查询 pc 对应的源码行列。

- 参数 `entries`：升序映射数组。
- 参数 `count`：条目数。
- 参数 `pc`：字节码程序计数器。
- 参数 `line`：成功时写入 1 基行号。
- 参数 `column`：成功时写入 0 基列号。
- 返回：存在前驱记录返回 true。
#### `DebugLineMap::SpanForLine`（方法）

```cpp
static bool SpanForLine(const DebugLineEntry* entries, SizeType count, UInt32 line, UInt32& beginPc, UInt32& endPc) noexcept
```

计算指定源码行在映射表中覆盖的 PC 区间。

- 参数 `entries`：升序映射数组。
- 参数 `count`：条目数。
- 参数 `line`：目标 1 基行号。
- 参数 `beginPc`：成功时写入最小 PC。
- 参数 `endPc`：成功时写入下一条映射 PC 或最后一条 PC+1。
- 返回：该行存在映射记录返回 true。
#### `InstructionOffset`（类型）

```cpp
class InstructionOffset final {
```

字节码指令起点偏移表构建与查询工具。

#### `InstructionOffset::InstructionOffset`（方法）

```cpp
InstructionOffset()
```

静态类，禁止实例化。

#### `InstructionOffset::Build`（方法）

```cpp
static SizeType Build(const UInt8* code, SizeType length, const UInt8* widths, SizeType widthCount, UInt32* offsets, SizeType capacity) noexcept
```

按宽度表构建每条指令的起始偏移。

- 参数 `code`：字节码缓冲。
- 参数 `length`：字节数。
- 参数 `widths`：宽度表。
- 参数 `widthCount`：宽度表长度。
- 参数 `offsets`：输出起点数组，最多写 capacity 项。
- 参数 `capacity`：输出数组容量。
- 返回：总指令数；字节码非法或截断返回 0。
#### `InstructionOffset::IndexOfPc`（方法）

```cpp
static SizeType IndexOfPc(const UInt32* offsets, SizeType count, UInt32 pc) noexcept
```

查找指令起点正好等于 pc 的指令下标。

- 参数 `offsets`：升序起点数组。
- 参数 `count`：指令条数。
- 参数 `pc`：目标字节偏移。
- 返回：找到返回下标；未找到返回 count。
#### `InstructionOffset::PcAt`（方法）

```cpp
static bool PcAt(const UInt32* offsets, SizeType count, SizeType index, UInt32& pc) noexcept
```

按下标读取指令起始偏移。

- 参数 `offsets`：起点数组。
- 参数 `count`：指令条数。
- 参数 `index`：指令下标。
- 参数 `pc`：成功时写入起始偏移。
- 返回：下标合法返回 true。
#### `InstructionOffset::NearestBefore`（方法）

```cpp
static bool NearestBefore(const UInt32* offsets, SizeType count, UInt32 pc, UInt32& pcOut, SizeType& index) noexcept
```

查找起点不超过 pc 的最后一条指令。

- 参数 `offsets`：升序起点数组。
- 参数 `count`：指令条数。
- 参数 `pc`：目标字节偏移。
- 参数 `pcOut`：成功时写入该指令起点。
- 参数 `index`：成功时写入该指令下标。
- 返回：存在前驱指令返回 true。
#### `JumpPatch`（类型）

```cpp
struct JumpPatch {
```

单个跳转回填点：指令操作数起始偏移与目标偏移。

#### `JumpPatch::Site`（字段）

```cpp
SizeType Site
```

待写入目标的字节起始偏移。

#### `JumpPatch::Target`（字段）

```cpp
SizeType Target
```

目标字节码偏移。

#### `JumpPatchOps`（类型）

```cpp
class JumpPatchOps final {
```

跳转回填记录与写入工具。

#### `JumpPatchOps::JumpPatchOps`（方法）

```cpp
JumpPatchOps()
```

静态类，禁止实例化。

#### `JumpPatchOps::Record`（方法）

```cpp
static bool Record(JumpPatch* patches, SizeType& count, SizeType capacity, SizeType site, SizeType target) noexcept
```

记录一个跳转补丁点（同 Site 重复时忽略）。

- 参数 `patches`：补丁数组。
- 参数 `count`：当前补丁数量，成功时加 1。
- 参数 `capacity`：补丁数组容量。
- 参数 `site`：操作数字节偏移。
- 参数 `target`：目标字节码偏移。
- 返回：成功记录返回 true；满、空指针或重复站点返回 false。
#### `JumpPatchOps::Resolve`（方法）

```cpp
static bool Resolve(const JumpPatch* patches, SizeType count, SizeType site, SizeType& target) noexcept
```

按站点查找目标偏移。

- 参数 `patches`：补丁数组。
- 参数 `count`：补丁数量。
- 参数 `site`：操作数字节偏移。
- 参数 `target`：成功时写入目标偏移。
- 返回：找到返回 true。
#### `JumpPatchOps::CountTargeting`（方法）

```cpp
static SizeType CountTargeting(const JumpPatch* patches, SizeType count, SizeType target) noexcept
```

统计指向同一目标的补丁数。

- 参数 `patches`：补丁数组。
- 参数 `count`：补丁数量。
- 参数 `target`：目标字节码偏移。
- 返回：匹配数量；空指针返回 0。
#### `JumpPatchOps::Validate`（方法）

```cpp
static bool Validate(SizeType codeLength, const JumpPatch* patches, SizeType count) noexcept
```

校验所有补丁的 4 字节写区与目标都在字节码范围内。

- 参数 `codeLength`：字节码总长度。
- 参数 `patches`：补丁数组。
- 参数 `count`：补丁数量。
- 返回：全部合法返回 true；越界或空指针返回 false。
#### `JumpPatchOps::Apply`（方法）

```cpp
static bool Apply(UInt8* code, SizeType codeLength, const JumpPatch* patches, SizeType count) noexcept
```

把全部补丁的小端 32 位绝对目标写入字节码。

- 参数 `code`：可写字节码缓冲。
- 参数 `codeLength`：字节码总长度。
- 参数 `patches`：补丁数组。
- 参数 `count`：补丁数量。
- 返回：全部合法并写入返回 true；失败时不修改字节码。
#### `ReadyQueue`（类型）

```cpp
class ReadyQueue final {
```

绑定外部数组的定长 FIFO 就绪 ID 队列。

#### `ReadyQueue::ReadyQueue`（方法）

```cpp
ReadyQueue() noexcept
```

构造未绑定的空队列。

#### `ReadyQueue::Bind`（方法）

```cpp
bool Bind(UInt32* storage, SizeType capacity) noexcept
```

绑定外部缓冲并重置队列。

- 参数 `storage`：UInt32 数组。
- 参数 `capacity`：容量，必须大于 0。
- 返回：参数合法返回 true。
#### `ReadyQueue::Clear`（方法）

```cpp
void Clear() noexcept
```

清空队列（不改动底层数组）。

#### `ReadyQueue::Count`（方法）

```cpp
SizeType Count() const noexcept
```

当前元素数。

- 返回：队列长度。
#### `ReadyQueue::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

队列容量。

- 返回：绑定容量；未绑定为 0。
#### `ReadyQueue::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

队列是否为空。

- 返回：长度为 0 返回 true。
#### `ReadyQueue::IsFull`（方法）

```cpp
bool IsFull() const noexcept
```

队列是否已满。

- 返回：长度等于容量返回 true。
#### `ReadyQueue::Push`（方法）

```cpp
bool Push(UInt32 id) noexcept
```

入队一个任务 ID。

- 参数 `id`：任务 ID。
- 返回：未满返回 true；未绑定或已满返回 false。
#### `ReadyQueue::Pop`（方法）

```cpp
bool Pop(UInt32& id) noexcept
```

出队最早入队的任务 ID。

- 参数 `id`：成功时写入任务 ID。
- 返回：非空返回 true；空队列返回 false 且不改输出。
#### `ReadyQueue::Peek`（方法）

```cpp
bool Peek(UInt32& id) const noexcept
```

读取队首元素而不出队。

- 参数 `id`：成功时写入任务 ID。
- 返回：非空返回 true。
#### `ReadyQueue::Contains`（方法）

```cpp
bool Contains(UInt32 id) const noexcept
```

判断队列是否包含指定 ID。

- 参数 `id`：目标 ID。
- 返回：存在返回 true。
#### `ReadyQueue::Remove`（方法）

```cpp
bool Remove(UInt32 id) noexcept
```

移除队列中第一个匹配的 ID 并前移后续元素。

- 参数 `id`：目标 ID。
- 返回：找到并移除返回 true；未找到返回 false。
#### `RegisterSlot`（类型）

```cpp
class RegisterSlot final {
```

绑定外部寄存器数组与脏位图的寄存器文件。

#### `RegisterSlot::RegisterSlot`（方法）

```cpp
RegisterSlot() noexcept
```

构造未绑定的寄存器文件。

#### `RegisterSlot::Bind`（方法）

```cpp
bool Bind(UInt64* values, UInt32* dirtyWords, SizeType slotCount) noexcept
```

绑定寄存器值数组与脏位图并清零脏位。

- 参数 `values`：UInt64 寄存器数组。
- 参数 `dirtyWords`：脏位图数组，长度至少为 (slotCount+31)/32。
- 参数 `slotCount`：寄存器个数。
- 返回：参数合法返回 true。
#### `RegisterSlot::Set`（方法）

```cpp
bool Set(SizeType slot, UInt64 value) noexcept
```

写入寄存器并置脏位。

- 参数 `slot`：寄存器下标。
- 参数 `value`：写入值。
- 返回：下标合法返回 true。
#### `RegisterSlot::Get`（方法）

```cpp
bool Get(SizeType slot, UInt64& value) const noexcept
```

读取寄存器值。

- 参数 `slot`：寄存器下标。
- 参数 `value`：成功时写入寄存器值。
- 返回：下标合法返回 true。
#### `RegisterSlot::IsDirty`（方法）

```cpp
bool IsDirty(SizeType slot) const noexcept
```

判断寄存器是否脏。

- 参数 `slot`：寄存器下标。
- 返回：脏返回 true；越界返回 false。
#### `RegisterSlot::ClearDirty`（方法）

```cpp
bool ClearDirty(SizeType slot) noexcept
```

清除单个寄存器的脏位。

- 参数 `slot`：寄存器下标。
- 返回：下标合法返回 true。
#### `RegisterSlot::FirstDirty`（方法）

```cpp
bool FirstDirty(SizeType from, SizeType& slot) const noexcept
```

查找从 from 起第一个脏寄存器。

- 参数 `from`：起始下标，超过寄存器个数时按末尾处理。
- 参数 `slot`：成功时写入脏寄存器下标。
- 返回：找到返回 true；无脏寄存器返回 false。
#### `RegisterSlot::CountDirty`（方法）

```cpp
SizeType CountDirty() const noexcept
```

统计脏寄存器个数。

- 返回：脏位为 1 的寄存器数量。
#### `RegisterSlot::CommitAll`（方法）

```cpp
void CommitAll() noexcept
```

清空所有脏位（模拟写回完成）。

#### `RegisterSlot::Reset`（方法）

```cpp
void Reset() noexcept
```

清零寄存器值与脏位。

#### `ScriptOperand`（类型）

```cpp
class ScriptOperand final {
```

带类型标签的紧凑操作数打包与流读写工具。

#### `ScriptOperand::ScriptOperand`（方法）

```cpp
ScriptOperand()
```

静态类，禁止实例化。

#### `ScriptOperand::Pack`（方法）

```cpp
static UInt64 Pack(UInt8 tag, UInt64 payload) noexcept
```

把 8 位标签与低 56 位负载打包为 UInt64。

- 参数 `tag`：操作类型标签。
- 参数 `payload`：负载，仅低 56 位有效。
- 返回：打包结果。
#### `ScriptOperand::Tag`（方法）

```cpp
static UInt8 Tag(UInt64 operand) noexcept
```

提取打包操作数的标签。

- 参数 `operand`：打包值。
- 返回：高 8 位标签。
#### `ScriptOperand::Payload`（方法）

```cpp
static UInt64 Payload(UInt64 operand) noexcept
```

提取打包操作数的 56 位负载。

- 参数 `operand`：打包值。
- 返回：低 56 位负载。
#### `ScriptOperand::PackRegisters`（方法）

```cpp
static UInt64 PackRegisters(UInt16 first, UInt16 second, UInt16 third) noexcept
```

把三个 16 位寄存器号打包到一个 UInt64。

- 参数 `first`：第一操作数寄存器。
- 参数 `second`：第二操作数寄存器。
- 参数 `third`：目标寄存器。
- 返回：每 16 位一槽的打包值。
#### `ScriptOperand::RegisterAt`（方法）

```cpp
static UInt16 RegisterAt(UInt64 packed, SizeType index) noexcept
```

读取三寄存器打包值中的指定槽。

- 参数 `packed`：打包值。
- 参数 `index`：槽序号 0..2。
- 返回：对应 16 位寄存器号；越界返回 0。
#### `ScriptOperand::Write`（方法）

```cpp
static SizeType Write(UInt8* buffer, SizeType capacity, UInt8 tag, UInt64 payload) noexcept
```

把标签与负载以最短小端形式写入字节流。

- 参数 `buffer`：输出缓冲。
- 参数 `capacity`：输出缓冲容量。
- 参数 `tag`：标签字节。
- 参数 `payload`：负载值。
- 返回：写入字节数（2..9）；空指针或容量不足返回 0 且不写缓冲。
#### `ScriptOperand::Read`（方法）

```cpp
static bool Read(const UInt8* buffer, SizeType length, SizeType& offset, UInt8& tag, UInt64& payload) noexcept
```

从字节流读取一个紧凑操作数。

- 参数 `buffer`：字节流。
- 参数 `length`：可用字节数。
- 参数 `offset`：读写偏移，成功时推进。
- 参数 `tag`：成功时写入标签。
- 参数 `payload`：成功时写入负载。
- 返回：读取成功返回 true；宽度非法或截断返回 false 且偏移不变。
#### `StackFrameOps`（类型）

```cpp
class StackFrameOps final {
```

绑定外部数组的定长调用栈帧集合。

#### `StackFrameOps::StackFrameOps`（方法）

```cpp
StackFrameOps() noexcept
```

构造未绑定的空栈。

#### `StackFrameOps::Bind`（方法）

```cpp
bool Bind(UInt32* returnPcs, UInt32* baseSlots, SizeType capacity) noexcept
```

绑定调用方提供的返回地址与基址数组。

- 参数 `returnPcs`：返回程序计数器数组。
- 参数 `baseSlots`：局部变量基址数组。
- 参数 `capacity`：帧容量，两个数组均须至少容纳该长度。
- 返回：参数合法并清空栈返回 true。
#### `StackFrameOps::Clear`（方法）

```cpp
void Clear() noexcept
```

清空栈帧计数（不改动数组内容）。

#### `StackFrameOps::Depth`（方法）

```cpp
SizeType Depth() const noexcept
```

当前栈深。

- 返回：活动帧数。
#### `StackFrameOps::Capacity`（方法）

```cpp
SizeType Capacity() const noexcept
```

栈容量。

- 返回：绑定容量；未绑定为 0。
#### `StackFrameOps::IsEmpty`（方法）

```cpp
bool IsEmpty() const noexcept
```

栈是否为空。

- 返回：深度为 0 返回 true。
#### `StackFrameOps::Push`（方法）

```cpp
bool Push(UInt32 returnPc, UInt32 baseSlot) noexcept
```

压入一帧。

- 参数 `returnPc`：返回程序计数器。
- 参数 `baseSlot`：局部变量基址。
- 返回：未绑定或已满返回 false；成功返回 true。
#### `StackFrameOps::Pop`（方法）

```cpp
bool Pop(UInt32& returnPc, UInt32& baseSlot) noexcept
```

弹出栈顶帧。

- 参数 `returnPc`：成功时写入返回程序计数器。
- 参数 `baseSlot`：成功时写入局部变量基址。
- 返回：栈非空返回 true；空栈返回 false 且输出不变。
#### `StackFrameOps::Peek`（方法）

```cpp
bool Peek(UInt32& returnPc, UInt32& baseSlot) const noexcept
```

读取栈顶帧而不弹出。

- 参数 `returnPc`：成功时写入返回程序计数器。
- 参数 `baseSlot`：成功时写入局部变量基址。
- 返回：栈非空返回 true。
#### `StackFrameOps::UnwindTo`（方法）

```cpp
bool UnwindTo(SizeType targetDepth) noexcept
```

将栈回退到指定深度。

- 参数 `targetDepth`：目标深度，大于当前深度时不改动。
- 返回：目标深度不超过当前深度返回 true。
#### `StringIntern`（类型）

```cpp
class StringIntern final {
```

基于外部数组的字符串驻留工具。

#### `StringIntern::StringIntern`（方法）

```cpp
StringIntern()
```

静态类，禁止实例化。

#### `StringIntern::Hash`（方法）

```cpp
static UInt32 Hash(StringView text) noexcept
```

计算字符串视图的 32 位 FNV-1a 哈希。

- 参数 `text`：输入文本。
- 返回：哈希值；空视图返回偏移基数。
#### `StringIntern::Find`（方法）

```cpp
static SizeType Find(const StringView* entries, const UInt32* hashes, SizeType count, StringView key, UInt32 hash) noexcept
```

在驻留表中查找文本。

- 参数 `entries`：已驻留字符串视图数组。
- 参数 `hashes`：对应的哈希数组。
- 参数 `count`：已驻留项数。
- 参数 `key`：查找文本。
- 参数 `hash`：预先计算的 key 哈希（可用 Hash 获得）。
- 返回：找到返回下标；未找到返回 count。
#### `StringIntern::Intern`（方法）

```cpp
static SizeType Intern(StringView* entries, UInt32* hashes, SizeType& count, SizeType capacity, StringView key)
```

查找或追加字符串，返回稳定驻留下标。

- 参数 `entries`：字符串视图数组。
- 参数 `hashes`：哈希数组。
- 参数 `count`：当前项数，追加成功时加 1。
- 参数 `capacity`：数组容量。
- 参数 `key`：待驻留文本。
- 返回：驻留下标；表满或参数非法时返回当前 count 且不修改。
#### `StringIntern::RemoveAt`（方法）

```cpp
static bool RemoveAt(StringView* entries, UInt32* hashes, SizeType& count, SizeType index) noexcept
```

按下标删除驻留项并前移后续元素。

- 参数 `entries`：字符串视图数组。
- 参数 `hashes`：哈希数组。
- 参数 `count`：当前项数，成功时减 1。
- 参数 `index`：待删除下标。
- 返回：下标合法返回 true。
## ASL/Scripting/StackDelta.h

#### `StackDelta`（类型）

```cpp
class StackDelta final {
```

栈深度变化估算。

#### `StackDelta::StackDelta`（方法）

```cpp
StackDelta()
```

静态类，禁止实例化。

#### `StackDelta::Width`（方法）

```cpp
static SizeType Width(UInt8 opcode) noexcept
```

返回指定操作码的指令字节宽度（本主题基准宽度为 3）。

- 参数 `opcode`：操作码。
- 返回：指令宽度（字节）。
#### `StackDelta::Count`（方法）

```cpp
static SizeType Count(const UInt8* code, SizeType length) noexcept
```

按宽度顺序遍历统计完整指令数。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 返回：完整指令数。
#### `StackDelta::Immediate`（方法）

```cpp
static UInt32 Immediate(const UInt8* code, SizeType length, SizeType pos) noexcept
```

读取指令后面的小端立即数（最多 3 字节）。

- 参数 `code`：字节码数组。
- 参数 `length`：字节数。
- 参数 `pos`：指令起始位置。
- 返回：立即数值；越界返回 0。
#### `StackDelta::IsValidWidth`（方法）

```cpp
static bool IsValidWidth(UInt8 opcode, SizeType available) noexcept
```

判定剩余字节是否足够容纳该指令。

- 参数 `opcode`：操作码。
- 参数 `available`：剩余字节数。
- 返回：足够返回 true。
## ASL/Scripting/StackFrameLite.h

#### `StackFrameLite`（类型）

```cpp
class StackFrameLite final {
```

脚本调用栈帧轻量工具内核。

#### `StackFrameLite::StackFrameLite`（方法）

```cpp
StackFrameLite()
```

静态类，禁止实例化。

#### `StackFrameLite::Push`（方法）

```cpp
static bool Push(StringView* frames, SizeType& depth, SizeType capacity, StringView name)
```

压入调用帧名称。

- 参数 `frames`：栈帧数组。
- 参数 `depth`：当前深度。
- 参数 `capacity`：容量。
- 参数 `name`：帧名称。
- 返回：未溢出返回 true。
#### `StackFrameLite::Pop`（方法）

```cpp
static bool Pop(StringView* frames, SizeType& depth, StringView& name)
```

弹出栈顶帧。

- 参数 `frames`：栈帧数组。
- 参数 `depth`：当前深度。
- 参数 `name`：输出帧名。
- 返回：栈非空返回 true。
#### `StackFrameLite::FindDepth`（方法）

```cpp
static SizeType FindDepth(const StringView* frames, SizeType depth, StringView name) noexcept
```

从栈顶向下查找同名帧的深度偏移。

- 参数 `frames`：栈帧数组。
- 参数 `depth`：当前深度。
- 参数 `name`：目标名称。
- 返回：距栈顶的帧数，未找到返回 depth。
## ASL/Scripting/TypedScript.h

#### `TsType`（类型）

```cpp
enum class TsType : UInt8 {
```

类型语言的值类型。

#### `Void`（枚举值）

```cpp
Void = 0
```

无返回值。

#### `Int`（枚举值）

```cpp
Int = 1
```

64 位有符号整数。

#### `Float`（枚举值）

```cpp
Float = 2
```

64 位浮点。

#### `Bool`（枚举值）

```cpp
Bool = 3
```

布尔。

#### `TsDiagnostic`（类型）

```cpp
struct TsDiagnostic final {
```

编译 / 运行诊断。

#### `TsDiagnostic::Message`（字段）

```cpp
String Message
```

错误消息。

#### `TsDiagnostic::Line`（字段）

```cpp
Int64 Line = 1
```

源码行（1 起）。

#### `TsDiagnostic::Column`（字段）

```cpp
Int64 Column = 1
```

源码列（1 起）。

#### `TsValue`（类型）

```cpp
struct TsValue final {
```

运行时值。

#### `TsValue::Type`（字段）

```cpp
TsType Type = TsType::Void
```

类型。

#### `TsValue::Int`（字段）

```cpp
Int64 Int
```

整数值。

#### `TsValue::Float`（字段）

```cpp
Float64 Float = 0.0
```

浮点值。

#### `TsValue::Bool`（字段）

```cpp
bool Bool = false
```

布尔值。

#### `TsValue::FromInt`（方法）

```cpp
static TsValue FromInt(Int64 value) noexcept
```

构造 int 值。

#### `TsValue::FromFloat`（方法）

```cpp
static TsValue FromFloat(Float64 value) noexcept
```

构造 float 值。

#### `TsValue::FromBool`（方法）

```cpp
static TsValue FromBool(bool value) noexcept
```

构造 bool 值。

#### `TsValue::AsNumber`（方法）

```cpp
Float64 AsNumber() const noexcept
```

取数值（int 或 float）。

#### `TypedScriptProgram`（类型）

```cpp
class TypedScriptProgram final {
```

已编译的静态类型程序。

#### `TypedScriptProgram::Compile`（方法）

```cpp
static bool Compile(StringView source, TypedScriptProgram& program, TsDiagnostic& diagnostic)
```

编译源码。

- 返回：成功返回 true；失败时 program 被清空。
#### `TypedScriptProgram::Run`（方法）

```cpp
bool Run(TsDiagnostic& diagnostic, SizeType stepLimit = 1000000)
```

执行顶层语句。

- 参数 `diagnostic`：输出诊断。
- 参数 `stepLimit`：最大执行步数。
- 返回：成功返回 true。
#### `TypedScriptProgram::GetGlobal`（方法）

```cpp
bool GetGlobal(StringView name, TsValue& value) const
```

读取执行后的全局变量。

## ASL/Scripting/VirtualMachine.h

#### `VirtualMachine`（类型）

```cpp
class VirtualMachine final {
```

栈式字节码虚拟机（对外只有静态 Execute，内部状态为实例私有）。

#### `VirtualMachine::Execute`（方法）

```cpp
static bool Execute(ScriptRuntime& runtime, const ScriptModule& module, ScriptValue& result, std::string& error, bool luaMode = false, const ScriptHotPathOptions* hotPath = nullptr, ScriptHotPathReport* hotPathReport = nullptr, ScriptJitCache* jitCache = nullptr)
```

执行编译产物。

- 参数 `runtime`：运行时状态。
- 参数 `module`：编译产物。
- 参数 `result`：脚本最后一个表达式的值。
- 参数 `error`：失败原因。
- 参数 `jitCache`：优化模式的循环 JIT 缓存；nullptr 表示一般脚本模式。
- 返回：是否执行成功。
#### `VirtualMachine::Invoke`（方法）

```cpp
static bool Invoke(ScriptRuntime& runtime, const ScriptModule& module, const ScriptValue& function, const ScriptValue* arguments, SizeType argumentCount, ScriptValue& result, std::string& error, bool luaMode = false, ScriptJitCache* jitCache = nullptr)
```

调用一个脚本函数（宿主 → 脚本）。可用于把 GUI 事件、定时器回调、 宿主异步结果送回脚本。

- 参数 `runtime`：运行时状态。
- 参数 `module`：该函数所属的编译产物（闭包自带函数体时可为空模块）。
- 参数 `function`：函数值（Function 或 Native）。
- 参数 `arguments`：实参数组，可为 nullptr。
- 参数 `argumentCount`：实参个数。
- 参数 `result`：返回值输出。
- 参数 `error`：失败原因。
- 参数 `luaMode`：是否按 Lua 语义执行（1 基索引等）。
- 参数 `jitCache`：优化模式的循环 JIT 缓存；nullptr 表示一般脚本模式。
- 返回：是否成功。
## ASL/Scripting/X64Assembler.h

#### `X64Register`（类型）

```cpp
enum class X64Register : UInt8 {
```

x86-64 通用寄存器（编号与硬件一致，0..15）。

#### `Rax`（枚举值）

```cpp
Rax = 0
```

RAX，累加器 / 返回值，易失。

#### `Rcx`（枚举值）

```cpp
Rcx = 1
```

RCX，Windows 第一个参数，易失。

#### `Rdx`（枚举值）

```cpp
Rdx = 2
```

RDX，第二/第三个参数，易失。

#### `Rbx`（枚举值）

```cpp
Rbx = 3
```

RBX，被调用者保存。

#### `Rsp`（枚举值）

```cpp
Rsp = 4
```

RSP，栈指针。

#### `Rbp`（枚举值）

```cpp
Rbp = 5
```

RBP，帧指针（被调用者保存）。

#### `Rsi`（枚举值）

```cpp
Rsi = 6
```

RSI，源变址（被调用者保存，System V 第二参数）。

#### `Rdi`（枚举值）

```cpp
Rdi = 7
```

RDI，目的变址（被调用者保存，System V 第一参数）。

#### `R8`（枚举值）

```cpp
R8 = 8
```

R8，参数 / 通用寄存器，易失。

#### `R9`（枚举值）

```cpp
R9 = 9
```

R9，参数 / 通用寄存器，易失。

#### `R10`（枚举值）

```cpp
R10 = 10
```

R10，通用暂存，易失。

#### `R11`（枚举值）

```cpp
R11 = 11
```

R11，JIT 绝对调用暂存，易失。

#### `R12`（枚举值）

```cpp
R12 = 12
```

R12，被调用者保存。

#### `R13`（枚举值）

```cpp
R13 = 13
```

R13，被调用者保存。

#### `R14`（枚举值）

```cpp
R14 = 14
```

R14，被调用者保存。

#### `R15`（枚举值）

```cpp
R15 = 15
```

R15，被调用者保存。

#### `X64XmmRegister`（类型）

```cpp
enum class X64XmmRegister : UInt8 {
```

x86-64 SSE 寄存器（XMM0..XMM15，编号与硬件一致）。

#### `Xmm0`（枚举值）

```cpp
Xmm0 = 0
```

XMM0，浮点参数 / 返回与暂存。

#### `Xmm1`（枚举值）

```cpp
Xmm1 = 1
```

XMM1，浮点参数 / 暂存。

#### `Xmm2`（枚举值）

```cpp
Xmm2 = 2
```

XMM2，暂存。

#### `Xmm3`（枚举值）

```cpp
Xmm3 = 3
```

XMM3，暂存 / 浮点参数。

#### `Xmm4`（枚举值）

```cpp
Xmm4 = 4
```

XMM4，暂存 / 浮点参数。

#### `Xmm5`（枚举值）

```cpp
Xmm5 = 5
```

XMM5，暂存 / 浮点参数。

#### `Xmm6`（枚举值）

```cpp
Xmm6 = 6
```

XMM6，Windows x64 下为非易失寄存器。

#### `Xmm7`（枚举值）

```cpp
Xmm7 = 7
```

XMM7，Windows x64 下为非易失寄存器。

#### `Xmm8`（枚举值）

```cpp
Xmm8 = 8
```

XMM8，Windows x64 下为非易失寄存器。

#### `Xmm9`（枚举值）

```cpp
Xmm9 = 9
```

XMM9，Windows x64 下为非易失寄存器。

#### `Xmm10`（枚举值）

```cpp
Xmm10 = 10
```

XMM10，Windows x64 下为非易失寄存器。

#### `Xmm11`（枚举值）

```cpp
Xmm11 = 11
```

XMM11，Windows x64 下为非易失寄存器。

#### `Xmm12`（枚举值）

```cpp
Xmm12 = 12
```

XMM12，Windows x64 下为非易失寄存器。

#### `Xmm13`（枚举值）

```cpp
Xmm13 = 13
```

XMM13，Windows x64 下为非易失寄存器。

#### `Xmm14`（枚举值）

```cpp
Xmm14 = 14
```

XMM14，Windows x64 下为非易失寄存器。

#### `Xmm15`（枚举值）

```cpp
Xmm15 = 15
```

XMM15，Windows x64 下为非易失寄存器。

#### `X64Width`（类型）

```cpp
enum class X64Width : UInt8 {
```

操作数宽度（决定前缀、REX.W 与立即数宽度）。

#### `Byte`（枚举值）

```cpp
Byte = 8
```

8 位。

#### `Word`（枚举值）

```cpp
Word = 16
```

16 位。

#### `Dword`（枚举值）

```cpp
Dword = 32
```

32 位。

#### `Qword`（枚举值）

```cpp
Qword = 64
```

64 位。

#### `X64Condition`（类型）

```cpp
enum class X64Condition : UInt8 {
```

条件跳转条件码（低 4 位与 x86 编码一致）。

#### `Overflow`（枚举值）

```cpp
Overflow = 0x0
```

溢出（OF=1）。

#### `NoOverflow`（枚举值）

```cpp
NoOverflow = 0x1
```

未溢出（OF=0）。

#### `Below`（枚举值）

```cpp
Below = 0x2
```

无符号小于（CF=1）。

#### `AboveOrEqual`（枚举值）

```cpp
AboveOrEqual = 0x3
```

无符号大于等于（CF=0）。

#### `Equal`（枚举值）

```cpp
Equal = 0x4
```

相等（ZF=1）。

#### `NotEqual`（枚举值）

```cpp
NotEqual = 0x5
```

不相等（ZF=0）。

#### `BelowOrEqual`（枚举值）

```cpp
BelowOrEqual = 0x6
```

无符号小于等于（CF=1 或 ZF=1）。

#### `Above`（枚举值）

```cpp
Above = 0x7
```

无符号大于（CF=0 且 ZF=0）。

#### `Sign`（枚举值）

```cpp
Sign = 0x8
```

符号位为 1（SF=1）。

#### `NotSign`（枚举值）

```cpp
NotSign = 0x9
```

符号位为 0（SF=0）。

#### `Parity`（枚举值）

```cpp
Parity = 0xA
```

奇偶为偶（PF=1）。

#### `NotParity`（枚举值）

```cpp
NotParity = 0xB
```

奇偶为奇（PF=0）。

#### `Less`（枚举值）

```cpp
Less = 0xC
```

有符号小于（SF != OF）。

#### `GreaterOrEqual`（枚举值）

```cpp
GreaterOrEqual = 0xD
```

有符号大于等于（SF == OF）。

#### `LessOrEqual`（枚举值）

```cpp
LessOrEqual = 0xE
```

有符号小于等于（ZF=1 或 SF != OF）。

#### `Greater`（枚举值）

```cpp
Greater = 0xF
```

有符号大于（ZF=0 且 SF == OF）。

#### `X64Shift`（类型）

```cpp
enum class X64Shift : UInt8 {
```

移位 / 循环移位操作（对应 ModRM 的 /digit 字段）。

#### `RotateLeft`（枚举值）

```cpp
RotateLeft = 0
```

循环左移（ROL）。

#### `RotateRight`（枚举值）

```cpp
RotateRight = 1
```

循环右移（ROR）。

#### `ShiftLeft`（枚举值）

```cpp
ShiftLeft = 4
```

逻辑左移（SHL）。

#### `ShiftRight`（枚举值）

```cpp
ShiftRight = 5
```

逻辑右移（SHR）。

#### `ArithmeticShiftRight`（枚举值）

```cpp
ArithmeticShiftRight = 7
```

算术右移（SAR）。

#### `X64Memory`（类型）

```cpp
struct X64Memory final {
```

内存操作数：[Base + Index * Scale + Displacement]。

#### `X64Memory::Base`（字段）

```cpp
X64Register Base = X64Register::Rax
```

基址寄存器。

#### `X64Memory::Index`（字段）

```cpp
X64Register Index = X64Register::Rax
```

变址寄存器（仅 HasIndex 为 true 时使用）。

#### `X64Memory::HasIndex`（字段）

```cpp
bool HasIndex = false
```

是否启用变址寄存器。

#### `X64Memory::Scale`（字段）

```cpp
UInt8 Scale = 1
```

变址比例，只接受 1 / 2 / 4 / 8。

#### `X64Memory::Displacement`（字段）

```cpp
Int32 Displacement
```

有符号 32 位位移。

#### `X64Memory::At`（方法）

```cpp
static X64Memory At(X64Register base, Int32 displacement = 0) noexcept
```

构造 [base + displacement]。

- 参数 `base`：基址寄存器。
- 参数 `displacement`：位移。
- 返回：内存操作数。
#### `X64Memory::Indexed`（方法）

```cpp
static X64Memory Indexed(X64Register base, X64Register index, UInt8 scale = 1, Int32 displacement = 0) noexcept
```

构造 [base + index * scale + displacement]。

- 参数 `base`：基址寄存器。
- 参数 `index`：变址寄存器（不能是 Rsp）。
- 参数 `scale`：比例（1 / 2 / 4 / 8）。
- 参数 `displacement`：位移。
- 返回：内存操作数。
#### `X64Assembler`（类型）

```cpp
class X64Assembler final {
```

x86-64 机器码发射器：直接向内部字节缓冲写入指令，支持标签与重定位。

- 说明：使用流程：CreateLabel 建立目标标签，按需发射指令，BindLabel 绑定当前 偏移并回填所有已发射跳转；最终检查 Failed() 与 HasUnboundLabels()， 再交给 JitCode::FromAssembler 复制到可执行内存。
#### `X64Assembler::X64Assembler`（方法）

```cpp
X64Assembler()
```

构造空的发射器。

#### `X64Assembler::Code`（方法）

```cpp
const std::vector<UInt8>& Code() const noexcept
```

已生成的机器码字节序列。

- 返回：字节向量引用。
#### `X64Assembler::Data`（方法）

```cpp
const UInt8* Data() const noexcept
```

机器码起始地址。

- 返回：字节指针；空时指向内部空缓冲。
#### `X64Assembler::Size`（方法）

```cpp
SizeType Size() const noexcept
```

已生成的字节数。

- 返回：字节数。
#### `X64Assembler::Failed`（方法）

```cpp
bool Failed() const noexcept
```

是否发生过编码错误（非法寄存器、溢出、非法操作数等）。

- 返回：出错时为 true。
#### `X64Assembler::HasUnboundLabels`（方法）

```cpp
bool HasUnboundLabels() const noexcept
```

是否仍有未绑定或已失效的标签引用。

- 返回：存在未解析标签时为 true。
#### `X64Assembler::Reserve`（方法）

```cpp
void Reserve(SizeType bytes)
```

预留字节容量。

- 参数 `bytes`：期望容量。
#### `X64Assembler::Clear`（方法）

```cpp
void Clear() noexcept
```

清空代码、标签与错误状态。

#### `X64Assembler::CreateLabel`（方法）

```cpp
SizeType CreateLabel()
```

创建一个新标签（初始未绑定）。

- 返回：标签编号。
#### `X64Assembler::BindLabel`（方法）

```cpp
bool BindLabel(SizeType label)
```

把标签绑定到当前代码偏移，并回填此前发出的跳转。

- 参数 `label`：CreateLabel 返回的编号。
- 返回：成功时为 true；重复绑定、越界或位移溢出返回 false。
#### `X64Assembler::IsLabelBound`（方法）

```cpp
bool IsLabelBound(SizeType label) const noexcept
```

判断标签是否已绑定。

- 参数 `label`：标签编号。
- 返回：已绑定时为 true。
#### `X64Assembler::Mov`（方法）

```cpp
void Mov(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

寄存器到寄存器传送（MOV）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Mov`（方法）

```cpp
void Mov(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

从内存装载到寄存器（MOV r, r/m）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：内存操作数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Mov`（方法）

```cpp
void Mov(const X64Memory& destination, X64Register source, X64Width width = X64Width::Qword)
```

把寄存器写入内存（MOV r/m, r）。

- 参数 `destination`：内存操作数。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::MovImm`（方法）

```cpp
void MovImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

把有符号立即数装入寄存器（MOV r, imm）。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：立即数。
- 参数 `width`：操作宽度，默认 64 位。
- 说明：64 位宽度优先使用符号扩展的 imm32（7 字节），超出范围改用 imm64。
#### `X64Assembler::MovImm64`（方法）

```cpp
void MovImm64(X64Register destination, UInt64 immediate)
```

把完整的 64 位立即数装入寄存器（REX.W + B8+rd + imm64）。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：64 位无符号立即数。
#### `X64Assembler::MovImm`（方法）

```cpp
void MovImm(const X64Memory& destination, Int64 immediate, X64Width width = X64Width::Qword)
```

把立即数写入内存（MOV r/m, imm）。

- 参数 `destination`：内存操作数。
- 参数 `immediate`：立即数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Add`（方法）

```cpp
void Add(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

加法：dest += src。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Sub`（方法）

```cpp
void Sub(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

减法：dest -= src。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::And`（方法）

```cpp
void And(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

按位与：dest &= src。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Or`（方法）

```cpp
void Or(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

按位或：dest |= src。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Xor`（方法）

```cpp
void Xor(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

按位异或：dest ^= src。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Cmp`（方法）

```cpp
void Cmp(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

比较：按 dest - src 设置标志位。

- 参数 `destination`：被比较寄存器。
- 参数 `source`：比较基准寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Add`（方法）

```cpp
void Add(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

从内存取操作数做加法：dest += source。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Sub`（方法）

```cpp
void Sub(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

从内存取操作数做减法：dest -= source。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::And`（方法）

```cpp
void And(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

从内存取操作数做按位与：dest &= source。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Or`（方法）

```cpp
void Or(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

从内存取操作数做按位或：dest |= source。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Xor`（方法）

```cpp
void Xor(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

从内存取操作数做按位异或：dest ^= source。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Cmp`（方法）

```cpp
void Cmp(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

把内存操作数与寄存器比较：按 dest - source 设置标志位。

- 参数 `destination`：被比较寄存器。
- 参数 `source`：比较基准内存操作数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::AddImm`（方法）

```cpp
void AddImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

加立即数：dest += immediate。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：立即数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::SubImm`（方法）

```cpp
void SubImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

减立即数：dest -= immediate。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：立即数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::AndImm`（方法）

```cpp
void AndImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

按位与立即数：dest &= immediate。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：立即数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::OrImm`（方法）

```cpp
void OrImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

按位或立即数：dest |= immediate。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：立即数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::XorImm`（方法）

```cpp
void XorImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

按位异或立即数：dest ^= immediate。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：立即数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::CmpImm`（方法）

```cpp
void CmpImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

比较立即数：按 dest - immediate 设置标志位。

- 参数 `destination`：被比较寄存器。
- 参数 `immediate`：比较基准立即数。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Test`（方法）

```cpp
void Test(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

位测试：按 dest & src 设置标志位。

- 参数 `destination`：目标寄存器。
- 参数 `source`：测试掩码寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::TestImm`（方法）

```cpp
void TestImm(X64Register destination, Int64 immediate, X64Width width = X64Width::Qword)
```

位测试立即数：按 dest & immediate 设置标志位。

- 参数 `destination`：目标寄存器。
- 参数 `immediate`：测试掩码。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Imul`（方法）

```cpp
void Imul(X64Register destination, X64Register source, X64Width width = X64Width::Qword)
```

有符号乘法：dest *= src（低半部分）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `width`：操作宽度（16/32/64），默认 64 位。
#### `X64Assembler::ImulImm`（方法）

```cpp
void ImulImm(X64Register destination, X64Register source, Int64 immediate, X64Width width = X64Width::Qword)
```

乘立即数：dest = src * immediate。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
- 参数 `immediate`：乘数。
- 参数 `width`：操作宽度（16/32/64），默认 64 位。
#### `X64Assembler::Neg`（方法）

```cpp
void Neg(X64Register destination, X64Width width = X64Width::Qword)
```

取负：dest = -dest。

- 参数 `destination`：目标寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Not`（方法）

```cpp
void Not(X64Register destination, X64Width width = X64Width::Qword)
```

按位取反：dest = ~dest。

- 参数 `destination`：目标寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Inc`（方法）

```cpp
void Inc(X64Register destination, X64Width width = X64Width::Qword)
```

自增：dest += 1。

- 参数 `destination`：目标寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Dec`（方法）

```cpp
void Dec(X64Register destination, X64Width width = X64Width::Qword)
```

自减：dest -= 1。

- 参数 `destination`：目标寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Div`（方法）

```cpp
void Div(X64Register source, X64Width width = X64Width::Qword)
```

无符号除法（DIV r/m8|16|32|64）：RDX:RAX 除以 source，商在 RAX、余数在 RDX。

- 参数 `source`：除数寄存器。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Shift`（方法）

```cpp
void Shift(X64Shift shift, X64Register destination, UInt8 count, X64Width width = X64Width::Qword)
```

移位 / 循环移位（立即数计数）。

- 参数 `shift`：移位种类。
- 参数 `destination`：目标寄存器。
- 参数 `count`：移位位数（0 不发射任何字节，超过 63 取低 6 位语义由硬件决定）。
- 参数 `width`：操作宽度，默认 64 位。
#### `X64Assembler::Lea`（方法）

```cpp
void Lea(X64Register destination, const X64Memory& source, X64Width width = X64Width::Qword)
```

取有效地址：dest = source 的地址（LEA）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：内存操作数。
- 参数 `width`：地址宽度（32 或 64），默认 64 位。
#### `X64Assembler::Push`（方法）

```cpp
void Push(X64Register reg)
```

压栈（64 位）。

- 参数 `reg`：寄存器。
#### `X64Assembler::Pop`（方法）

```cpp
void Pop(X64Register reg)
```

出栈（64 位）。

- 参数 `reg`：寄存器。
#### `X64Assembler::Call`（方法）

```cpp
void Call(X64Register target)
```

间接调用寄存器指向的地址（CALL r64）。

- 参数 `target`：目标寄存器。
#### `X64Assembler::Jmp`（方法）

```cpp
void Jmp(X64Register target)
```

间接跳转寄存器指向的地址（JMP r64）。

- 参数 `target`：目标寄存器。
#### `X64Assembler::CallAbsolute`（方法）

```cpp
void CallAbsolute(const void* target)
```

调用任意绝对地址：MOV R11, target; CALL R11。

- 参数 `target`：目标函数地址。
- 说明：R11 被用作暂存，调用方不应让 R11 承载跨调用的活跃值。
#### `X64Assembler::JumpAbsolute`（方法）

```cpp
void JumpAbsolute(const void* target)
```

跳转到任意绝对地址：MOV R11, target; JMP R11。

- 参数 `target`：目标地址。
- 说明：R11 被用作暂存。
#### `X64Assembler::Movsd`（方法）

```cpp
void Movsd(X64XmmRegister destination, X64XmmRegister source)
```

标量双精度传送：XMM 到 XMM（MOVSD）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
#### `X64Assembler::Movsd`（方法）

```cpp
void Movsd(X64XmmRegister destination, const X64Memory& source)
```

从内存装载标量双精度到 XMM（MOVSD xmm, m64）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：内存操作数（8 字节双精度）。
#### `X64Assembler::Movsd`（方法）

```cpp
void Movsd(const X64Memory& destination, X64XmmRegister source)
```

把 XMM 中的标量双精度写入内存（MOVSD m64, xmm）。

- 参数 `destination`：内存操作数（8 字节双精度）。
- 参数 `source`：源寄存器。
#### `X64Assembler::Addsd`（方法）

```cpp
void Addsd(X64XmmRegister destination, X64XmmRegister source)
```

标量双精度加法：dest += source（ADDSD）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
#### `X64Assembler::Subsd`（方法）

```cpp
void Subsd(X64XmmRegister destination, X64XmmRegister source)
```

标量双精度减法：dest -= source（SUBSD）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
#### `X64Assembler::Mulsd`（方法）

```cpp
void Mulsd(X64XmmRegister destination, X64XmmRegister source)
```

标量双精度乘法：dest *= source（MULSD）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
#### `X64Assembler::Divsd`（方法）

```cpp
void Divsd(X64XmmRegister destination, X64XmmRegister source)
```

标量双精度除法：dest /= source（DIVSD）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
#### `X64Assembler::Ucomisd`（方法）

```cpp
void Ucomisd(X64XmmRegister left, X64XmmRegister right)
```

标量双精度无序比较并设置标志位（UCOMISD left, right）。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
- 说明：结果按 left - right 设置 ZF/PF/CF：小于时 CF=1，相等时 ZF=1， 任一操作数为 NaN 时 ZF=PF=CF=1（unordered）。条件跳转请结合 Parity 判断 NaN，或使用 JIT 比较辅助逻辑。
#### `X64Assembler::Xorpd`（方法）

```cpp
void Xorpd(X64XmmRegister destination, X64XmmRegister source)
```

标量双精度按位异或（XORPD）：常用于取反符号位或清零。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
#### `X64Assembler::Cvttsd2si`（方法）

```cpp
void Cvttsd2si(X64Register destination, X64XmmRegister source)
```

标量双精度按向零取整截断为 64 位整数（CVTTSD2SI r64, xmm）。

- 参数 `destination`：目标通用寄存器。
- 参数 `source`：源 XMM 寄存器。
#### `X64Assembler::Cvtsi2sd`（方法）

```cpp
void Cvtsi2sd(X64XmmRegister destination, X64Register source)
```

64 位整数转换为标量双精度（CVTSI2SD xmm, r64）。

- 参数 `destination`：目标 XMM 寄存器。
- 参数 `source`：源通用寄存器。
#### `X64Assembler::Addsd`（方法）

```cpp
void Addsd(X64XmmRegister destination, const X64Memory& source)
```

标量双精度加法（SSE2 内存源）：dest += m64。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
#### `X64Assembler::Subsd`（方法）

```cpp
void Subsd(X64XmmRegister destination, const X64Memory& source)
```

标量双精度减法（SSE2 内存源）：dest -= m64。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
#### `X64Assembler::Mulsd`（方法）

```cpp
void Mulsd(X64XmmRegister destination, const X64Memory& source)
```

标量双精度乘法（SSE2 内存源）：dest *= m64。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
#### `X64Assembler::Divsd`（方法）

```cpp
void Divsd(X64XmmRegister destination, const X64Memory& source)
```

标量双精度除法（SSE2 内存源）：dest /= m64。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
#### `X64Assembler::Ucomisd`（方法）

```cpp
void Ucomisd(X64XmmRegister left, const X64Memory& right)
```

标量双精度比较（SSE2 内存源）：UCOMISD left, m64。

- 参数 `left`：左操作数寄存器。
- 参数 `right`：右操作数内存。
#### `X64Assembler::Xorpd`（方法）

```cpp
void Xorpd(X64XmmRegister destination, const X64Memory& source)
```

按位异或（SSE2 m128 源）：用于符号位翻转（低 64 位有效）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数（16 字节可读）。
#### `X64Assembler::Vmovsd`（方法）

```cpp
void Vmovsd(X64XmmRegister destination, const X64Memory& source)
```

AVX 标量双精度装载：VEX.LIG.F2.0F 10 /r（vmovsd xmm, m64）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源内存操作数。
#### `X64Assembler::Vmovsd`（方法）

```cpp
void Vmovsd(const X64Memory& destination, X64XmmRegister source)
```

AVX 标量双精度写回：VEX.LIG.F2.0F 11 /r（vmovsd m64, xmm）。

- 参数 `destination`：目标内存操作数。
- 参数 `source`：源寄存器。
#### `X64Assembler::Vmovapd`（方法）

```cpp
void Vmovapd(X64XmmRegister destination, X64XmmRegister source)
```

AVX 寄存器复制：VEX.128.66.0F 28 /r（vmovapd xmm, xmm）。

- 参数 `destination`：目标寄存器。
- 参数 `source`：源寄存器。
#### `X64Assembler::Vaddsd`（方法）

```cpp
void Vaddsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
```

AVX 标量双精度加法：dest = src1 + src2（vaddsd）。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源寄存器。
#### `X64Assembler::Vaddsd`（方法）

```cpp
void Vaddsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
```

AVX 标量双精度加法（内存源）：dest = src1 + m64。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源内存操作数。
#### `X64Assembler::Vsubsd`（方法）

```cpp
void Vsubsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
```

AVX 标量双精度减法：dest = src1 - src2（vsubsd）。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源寄存器。
#### `X64Assembler::Vsubsd`（方法）

```cpp
void Vsubsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
```

AVX 标量双精度减法（内存源）：dest = src1 - m64。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源内存操作数。
#### `X64Assembler::Vmulsd`（方法）

```cpp
void Vmulsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
```

AVX 标量双精度乘法：dest = src1 * src2（vmulsd）。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源寄存器。
#### `X64Assembler::Vmulsd`（方法）

```cpp
void Vmulsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
```

AVX 标量双精度乘法（内存源）：dest = src1 * m64。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源内存操作数。
#### `X64Assembler::Vdivsd`（方法）

```cpp
void Vdivsd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
```

AVX 标量双精度除法：dest = src1 / src2（vdivsd）。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源寄存器。
#### `X64Assembler::Vdivsd`（方法）

```cpp
void Vdivsd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
```

AVX 标量双精度除法（内存源）：dest = src1 / m64。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源内存操作数。
#### `X64Assembler::Vucomisd`（方法）

```cpp
void Vucomisd(X64XmmRegister left, X64XmmRegister right)
```

AVX 标量双精度无序比较：VUCOMISD left, right。

- 参数 `left`：左操作数。
- 参数 `right`：右操作数。
#### `X64Assembler::Vucomisd`（方法）

```cpp
void Vucomisd(X64XmmRegister left, const X64Memory& right)
```

AVX 标量双精度无序比较（内存源）：VUCOMISD left, m64。

- 参数 `left`：左操作数寄存器。
- 参数 `right`：右操作数内存。
#### `X64Assembler::Vxorpd`（方法）

```cpp
void Vxorpd(X64XmmRegister destination, X64XmmRegister source1, X64XmmRegister source2)
```

AVX 128 位按位异或：dest = src1 ^ src2（vxorpd）。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源寄存器。
#### `X64Assembler::Vxorpd`（方法）

```cpp
void Vxorpd(X64XmmRegister destination, X64XmmRegister source1, const X64Memory& source2)
```

AVX 128 位按位异或（内存源）：dest = src1 ^ m128（符号位翻转）。

- 参数 `destination`：目标寄存器。
- 参数 `source1`：第一源寄存器。
- 参数 `source2`：第二源内存操作数（16 字节可读）。
#### `X64Assembler::Ret`（方法）

```cpp
void Ret()
```

返回（RET）。

#### `X64Assembler::Nop`（方法）

```cpp
void Nop()
```

单字节空操作（NOP）。

#### `X64Assembler::Trap`（方法）

```cpp
void Trap()
```

调试断点（INT3）。

#### `X64Assembler::Jump`（方法）

```cpp
void Jump(SizeType label)
```

无条件跳转到标签（rel32）。

- 参数 `label`：目标标签。
#### `X64Assembler::JumpIf`（方法）

```cpp
void JumpIf(X64Condition condition, SizeType label)
```

条件跳转到标签（rel32）。

- 参数 `condition`：条件码。
- 参数 `label`：目标标签。
#### `X64Abi`（类型）

```cpp
class X64Abi final {
```

x86-64 调用约定的平台常量与参数寄存器映射。

- 说明：Windows x64：前 4 个整数参数在 RCX / RDX / R8 / R9，调用前需预留 32 字节影子空间，调用点 RSP 必须 16 字节对齐。 System V AMD64：前 6 个整数参数在 RDI / RSI / RDX / RCX / R8 / R9， 无影子空间，调用点 RSP 同样必须 16 字节对齐。
#### `X64Abi::X64Abi`（方法）

```cpp
X64Abi()
```

静态门面，禁止实例化。

#### `X64Abi::ArgumentRegisterCount`（字段）

```cpp
static constexpr Int32 ArgumentRegisterCount = 4
```

通过寄存器传递的整数参数个数（Windows x64 为 4）。

#### `X64Abi::ShadowSpaceBytes`（字段）

```cpp
static constexpr Int32 ShadowSpaceBytes = 32
```

调用前必须预留的影子空间字节数（Windows x64 为 32）。

#### `X64Abi::ArgumentRegisterCount`（字段）

```cpp
static constexpr Int32 ArgumentRegisterCount = 6
```

通过寄存器传递的整数参数个数（System V 为 6）。

#### `X64Abi::ShadowSpaceBytes`（字段）

```cpp
static constexpr Int32 ShadowSpaceBytes
```

调用前必须预留的影子空间字节数（System V 为 0）。

#### `X64Abi::StackAlignment`（字段）

```cpp
static constexpr Int32 StackAlignment = 16
```

调用点要求的栈对齐字节数。

#### `X64Abi::ArgumentRegister`（方法）

```cpp
static X64Register ArgumentRegister(Int32 index) noexcept
```

查询第 n 个整数参数寄存器。

- 参数 `index`：参数下标（从 0 开始）。
- 返回：参数寄存器；越界时返回 Rax（调用方不应依赖越界结果）。