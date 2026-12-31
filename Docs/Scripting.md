# 脚本子系统

`ASL/Scripting` 提供：多种语言前端 → 字节码 → 虚拟机执行，以及宿主互操作与 WASM 支持。
设计目标是**可嵌入、可缓存、零外部依赖**。

## 1. 支持的语言

| `ScriptLanguage` | 说明 |
|---|---|
| `JavaScript` | ES5 子集：函数、闭包、对象/数组、原型链、异常、`for-in`、位运算 |
| `TypeScript` | 类型注解擦除 + 可选静态类型检查 |
| `Lua` | 子集：表、元表、闭包、可变参数、位运算与幂运算 |
| `Python` | Python 3 子集：缩进块、`def`、闭包、列表/字典、f 字符串、`//` 与 `**` |
| `Brainfuck` | 直接解释执行，`Run` 输出文本；`Compile` 会显式拒绝 |

## 2. 最小示例

```cpp
#include "ASL/Scripting/ScriptEngine.h"

using namespace ASL;
using namespace ASL::Scripting;

ScriptEngine engine;
engine.SetGlobal(StringView("limit"), ScriptValue::Number(3));

ScriptResult result;
if (!engine.Run(ScriptLanguage::JavaScript, StringView(
        "var sum = 0;"
        "for (var i = 1; i <= limit; i++) { sum += i; }"
        "sum;"), result))
{
    // result.Error 为诊断文本
}
const Float64 sum = result.Value.AsNumber();   // 6
```

- `Compile` → `ScriptModule`：移植后可在不同全局变量下重复 `Execute`。
- `Run` = `Compile` + `Execute`。
- `InvokeByName(module, "main", result)`：调用脚本函数。
- `RunBrainfuck(program, input, result)`：带输入执行 BF，`result.Output` 为输出。

### Python 3 子集示例

```cpp
ScriptEngine engine;
ScriptResult result;
engine.Run(ScriptLanguage::Python, StringView(
    "def fib(n):\n"
    "    if n < 2:\n"
    "        return n\n"
    "    return fib(n - 1) + fib(n - 2)\n"
    "x = fib(10)\n"), result);
```

`PythonCompiler` 采用缩进敏感词法（Indent / Dedent）、单遍递归下降直接发射与
JavaScript / Lua 共用的字节码；支持 `def` 与词法闭包、`if/elif/else`、`while`、
`for ... in ...`、`break/continue/return/pass`、赋值与增强赋值、列表/字典字面量、
f 字符串（`f"sum={2 + 3}"`）、`True/False/None` 与 `//`、`**`、位运算、短路
`and/or`。运行时启用 Python 真值表与向下取整取模，并复用标准库
（`print/len/range/str/sum/min/max/abs/int/float/bool/sorted/list/dict/round/pow`）。
`ScriptRepl` 的 `:language py` 与 `ScriptModuleCache` 的 `py:` 缓存键前缀同步支持。

## 3. 宿主函数与互操作

```cpp
// 类型安全绑定：自动做参数个数检查与标量/容器转换
auto add = HostBindings::BindFunction(+[](double a, double b) { return a + b; });
engine.RegisterFunction(StringView("hostAdd"), add);

// 容器参数/返回：std::vector<double>、std::vector<String>
auto total = HostBindings::BindFunction(&SumNumbers);
engine.RegisterFunction(StringView("sum"), total);
```

`Interop` 提供双向转换：

| 方向 | API |
|---|---|
| 脚本数组 → `std::vector<Float64>` | `Interop::ToNumbers` |
| `std::vector<Float64>` → 脚本数组 | `Interop::FromNumbers` |
| 脚本数组 → `std::vector<String>` | `Interop::ToTexts` |
| 脚本对象 → 键值对列表 | `Interop::ToFields` |
| 字段列表 → 脚本对象 | `Interop::FromFields` / `FromNumberFields` |

注意：`BindFunction` 的形参若写 `const std::vector<T>&`，内部按 `decay_t` 判断与返回，
否则 `is_same` 分支不会命中且会返回悬挂引用——这条已在实现里处理。

## 4. 字节码与虚拟机

- `Bytecode.h`：指令集、模块、常量池。
- `BytecodeVerifier`：加载前校验栈深度/跳转目标。
- `Optimizer` + `RegisterAllocator`：常量折叠、寄存器分配。
- `VirtualMachine`：解释执行，支持热路径统计（`HotPath`）。
- `BytecodeMetrics` / `Disassembler`：模块级度量与反汇编。
- `ChunkCompactor`：常量与指令压缩。

## 5. 事件循环、Promise 与定时

- `EventLoop`：微任务/宏任务队列。
- `Promise`：then/catch 链。
- `CronBridge`：把 `Time` 的 Cron 表达式暴露给脚本。

## 6. WASM

`ASL/Scripting` 同时提供 WebAssembly 解释器（模块解析、验证、执行、内存/全局、
`call_indirect`、饱和截断、批量内存、`start` 与导出调用）。
它与 JS/Lua 字节码 VM 是两条独立路径，互不共享指令集。

## 7. 互操作的安全边界

- 脚本只能看到显式注册的宿主函数与全局变量。
- 每个宿主函数自行决定参数校验；`BindFunction` 会检查参数个数。
- 脚本数组/对象是运行时池中的句柄，宿主取用应通过 `Interop`，不要长期持有裸指针。
- 绑定到 GUI 的脚本回调必须考虑控件生命周期：`XamlBinding` 已接入 `Destroying`。

## 8. 内省与调试

- `ScriptEngine::Functions()` / `Globals()`（按版本命名）用于列出可调用项。
- `Disassembler::Dump(module)` 输出可读指令。
- `ScriptResult::Diagnostics` 保留编译期行列号与消息。

## 9. 工具链与代码生成（2026-12-19）

本轮集中扩充既有模块（Round 769–798），新增头文件均保持 header-only 与失败不改输出：

- **Scripting 工具链**：`ScriptSourceMap`（行列索引与摘录）、`ScriptDiagnosticFormatter`（三行/紧凑诊断）、`ScriptRepl`（冒号命令与语言切换）、`ScriptModuleCache`（LRU 编译缓存）、`ScriptTemplate`（模板表达式）、`ScriptAssert`（断言运行器）、`ScriptBenchmark`（迭代计时）、`ScriptBatchRunner`（批处理）、`BytecodeDiff`（模块差异）、`ScriptValueFormatter`（缩进/排序/循环检测）、`RegisterOptimizer`（可达性分析与窥孔优化）、`ScriptSession`（命名模块会话）。
- **Dynamic 工具箱**：`DynamicQuery`（过滤/投影/排序/分组）、`DynamicDiff`（结构差异与补丁）、`DynamicTemplate`（上下文模板）、`VariantJson`、`VariantFormat`、`DynamicCoercion`。
- **CodeDom 生成器**：`GoEmitter`、`RustEmitter`、`PythonEmitter`、`JavaEmitter`、`CHeaderEmitter`、`JsonSchemaEmitter`、`GraphQlEmitter`、`OpenApiEmitter`、`MermaidEmitter`、`MarkdownDocEmitter`。
- **Emulation 辅助**：`Chip8Disassembler`（35 条标准指令）、`WasmSectionParser`（段目录与长度校验）。

## 10. 原生代码生成与执行基础（2026-12-30）

为后续 Scripting 热点局部 JIT 准备的完整基础设施：`X64Assembler` 生成 x86-64 机器码，
`JitCode` 把它放进可执行内存并转成函数指针；操作系统相关的可执行页申请、W^X 保护切换与
指令缓存刷新统一收在 `ASL/OSLibrary/ExecutableMemory.h`。

- **`OSLibrary::ExecutableMemory` / `ExecutableBuffer`**：分配初始可读写、不可执行的页；
  `MakeExecutable()` 切到可执行只读并刷新指令缓存，`MakeWritable()` 切回可写；
  `Write()` 做边界检查并拒绝在可执行状态下写入。Windows 走
  `VirtualAlloc`/`VirtualProtect`/`FlushInstructionCache`，POSIX 走 `mmap`/`mprotect` 与编译器栅栏；
  关闭平台绑定时退化为安全空实现（`ASL_EXECUTABLE_MEMORY_AVAILABLE == 0`）。
- **`Scripting::X64Assembler`**：整数搬运/算术/位运算/比较、内存寻址（基址 + 变址 × 1/2/4/8 + 位移）、
  标签与前向/后向 rel32 跳转、16 种条件码、`LEA`、`PUSH/POP`、寄存器/绝对地址 `CALL/JMP`、`RET`；
  所有编码错误都会置 `Failed()` 且不写出非法字节，未绑定标签由 `HasUnboundLabels()` 报告。
- **`Scripting::X64Abi`**：参数寄存器与调用约定常量（Windows x64：4 个参数寄存器 + 32 字节影子空间；
  System V AMD64：6 个参数寄存器）。
- **`Scripting::JitCode`**：`FromAssembler` / `FromBytes` 将代码复制进 W^X 页、切可执行并刷新缓存；
  `Entry<Fn>()` 转函数指针，`Contains` / `Size` / `Code` / `EntryPoint` 用于查询；不可拷贝、可移动。

```cpp
X64Assembler assembler;
const auto arg0 = X64Abi::ArgumentRegister(0);
const auto arg1 = X64Abi::ArgumentRegister(1);
assembler.Mov(X64Register::Rax, arg0);
assembler.Add(X64Register::Rax, arg1);
assembler.Ret();

const JitCode code = JitCode::FromAssembler(assembler);
if (code.IsValid())
{
    auto add = code.Entry<Int64 (*)(Int64, Int64)>();
    // add(3, 4) == 7
}
```

约定与边界：生成代码遵循本机 x64 ABI（Windows x64 / System V）；调用 C++ 辅助函数前由调用方
保证 RSP 16 字节对齐并预留影子空间；64 位算术立即数仅支持符号扩展 imm32，超出请用 `MovImm64`
或先装入寄存器；8 位寄存器指 al..r15b（不支持 ah/ch/dh/bh）；W^X 切换要求同一缓冲在切换期间
没有其他线程执行其中代码；宿主若启用 CFG/ACG 需自行注册代码目标。`TestJitExecution` 覆盖
298 项断言（分配/W^X/改写、编码错误、各宽度算术、内存寻址、16 种条件码、栈帧与跨 JIT 调用）。

## 11. 一般脚本与优化模式（插装 + 机器码 JIT + AVX2，2026-12-30）

`ScriptEngine` 提供两种执行模式，二者对受支持脚本产生完全相同的结果，可按需切换：

| 模式 | 行为 |
|---|---|
| `ScriptExecutionMode::General`（默认） | 一般脚本：解释执行 + 编译期静态优化（`Optimizer`），不做运行期插装、不申请可执行页、不缓存 JIT 代码 |
| `ScriptExecutionMode::Optimized` | 优化脚本：回边插装（热点计数与步数记账）、数值类型特化；热点循环编译为 x86-64 机器码（`X64Assembler` + `JitCode`）并缓存；入口守卫失败自动回退解释器并累计 deopt，超过上限禁用该循环 JIT |

```cpp
ScriptEngine engine;
engine.SetExecutionMode(ScriptExecutionMode::Optimized);
engine.SetJitHotThreshold(64);   // 回边命中多少次后尝试编译，默认 256
engine.SetJitMaxDeopts(4);       // 入口守卫失败上限，默认 4
// ... Execute / Invoke ...
const ScriptJitStatistics& stats = engine.JitStatistics();
// stats.CompiledLoops / Avx2CompiledLoops / NativeInvocations / NativeExits /
//       NativeYields / NativeDeopts / InstrumentedBackEdges / UnsupportedLoops /
//       CompiledBytes
engine.ResetJitCache();
```

实现要点：

- **插装**：解释器在循环回边累计热点命中（`InstrumentedBackEdges`），达到阈值后调用
  `ScriptJitCompiler::Compile`。原生代码为每条字节码指令累加一步计数，在回边处检查
  剩余步数预算；临近 `SetMaxSteps` 上限时返回让出状态，由解释器精确记账继续执行，
  因此死循环仍会被预算终止，且一般/优化模式的步数边界一致。
- **AVX2 / SSE2 双路径**：`ScriptJitCompiler::Avx2Available()`（`Detail::RuntimeHasAvx2()`）
  检测到 AVX2 时生成 VEX 3 操作数标量双精度指令（`vmovsd` / `vmovapd` / `vaddsd` /
  `vsubsd` / `vmulsd` / `vdivsd` / `vucomisd` / `vxorpd`），源操作数可与非破坏性目标不同，
  省去寄存器复制并减少代码字节；不支持 AVX2 时自动退回 SSE2 编码，语义完全一致。
- **寄存器虚拟栈**：最热的 3 个局部/全局槽固定到 XMM3..XMM5，其余槽以 `[R10+off]`
  内存操作数直接参与运算（`GetLocal`/`GetGlobal` 不再发射加载指令，常量作为
  `[R11+off]` 操作数按需读取）；操作数栈在寄存器池中按临时值管理（XMM0..XMM2 等），
  槽被覆盖前会把仍在栈上的旧值引用物化到临时寄存器，保证 `i++` / 复合赋值等取值旧值语义。
  比较与随后的 `JumpIfFalse` 融合为直接条件分支（不物化布尔值），NaN 的六种比较/不等
  语义逐条按 `UCOMISD` 标志位处理。
- **支持与回退**：支持 `Constant`、`True`/`False`、`GetLocal`/`SetLocal`/`SetLocalDiscard`、
  `GetGlobal`/`SetGlobal`/`SetGlobalDiscard`、`IncLocal`、`AddLocalLocal`/
  `SubLocalLocal`/`MulLocalLocal`、`CompareLocalConst`、`Add`/`Sub`/`Mul`/`Div`、`Neg`、
  比较类指令、`Dup`/`Pop`、`Jump`/`JumpIfFalse`（跳转边界栈深度必须为空；`break`/`continue`/
  `if` 等结构满足）。含函数调用、属性/下标访问、字符串常量、取模（`%`）、异常、
  `JumpIfFalseKeep`/`JumpIfTrueKeep` 短路形式或临时寄存器不足的循环不编译（计入
  `UnsupportedLoops`），照常解释执行；入口守卫发现槽不是 Number 时回退解释器并累计
  `NativeDeopts`。优化器融合得到的 `AddLocalConst`、`AddGlobalLocal`/`AddGlobalGlobal`/
  `AddGlobalConst`、`JumpIfLocalCompareFalse`/`JumpIfGlobalCompareFalse`/`JumpIfCompareFalse`、
  `IncLocalJump`、`CalcLocalConst`/`CalcLocalLocal`、`LocalBinaryStore`/`GlobalBinaryStore`、
  `Dup2`、`AddLocalConstJump`/`AddGlobalConstJump` 等新指令同样有对应的原生生成路径。`JitCode` 使用 W^X 代码页，原生函数只使用易失寄存器，遵循
  Windows x64 / System V AMD64 ABI。
- **缓存**：`ScriptJitCache` 按「循环区域字节码 + 引用常量位模式」校验复用编译结果，不持有模块指针；
  `ResetJitCache()` 清空代码与统计。同时开启 `SetHotPathProfiling(true)` 时，为保持逐指令采样报告完整，
  VM 自动不执行 JIT（JIT 统计为 0）。
- **实测（Windows x64，release，同源脚本；AVX2 路径 / 括号内为 SSE2 路径）**：
  `for` 10 万循环 4.44 → 0.19 ms（0.20 ms，约 23x）、
  `while` 10 万 8.49 → 0.32 ms（0.43 ms，约 26x）、
  嵌套 300×300 4.61 → 0.21 ms（0.21 ms，约 22x）、
  Lua `for` 3.59 → 0.16 ms（0.21 ms，约 22x）、
  Python `while` 8.66 → 0.33 ms（0.48 ms，约 26x）。
  相比上一轮 SSE2+内存栈实现，寄存器虚拟栈与分支融合使优化路径再快约 1.9–4.4 倍；
  字符串拼接、数组下标等回退路径结果与一般模式一致。
- **验证**：`TestX64SseInstructions`（含 AVX VEX 执行段）与 `TestScriptJitExecutionModes`
  覆盖 SSE2/AVX2 指令执行、双模式结果对照、缓存复用/重置、函数内循环、NaN 比较、
  `i++`/复合赋值/多槽别名、deopt 回退、预算让出与热点采样并存；扩展差分与预算探针在
  AVX2 路径与 `-DASL_DISABLE_AVX2`（SSE2 路径）下均通过。

## 12. Scripting 深度优化与跨语言同写法基准（2026-12-31）

本轮在不改变脚本语义的前提下，对**一般模式的解释器**与**优化模式的 JIT**同时做了大幅优化，
并新增与其他语言同写法的基准套件（`bench/lang/script/`、`./build.sh scriptlangbench`）。

### 12.1 编译期融合（`Optimizer` / `Bytecode.h`）

- 指令结构增加第三操作数 `C`（`Instruction` 16 字节），新增 22 条融合指令：
  - **算术/写回**：`AddLocalConst`、`AddGlobalLocal`、`AddGlobalGlobal`、`AddGlobalConst`、
    `CalcLocalConst`、`CalcLocalLocal`、`LocalBinaryStore`、`GlobalBinaryStore`、
    `ModLocalToLocal`、`GetIndexLocalToGlobal`、`AddFieldGlobalConst`、`AddIndexConst`、
    `IndexUpdateAdd`；
  - **比较/控制流**：`JumpIfLocalCompareFalse`、`JumpIfGlobalCompareFalse`、
    `JumpIfCompareFalse`、`IncLocalJump`、`AddLocalConstJump`、`AddGlobalConstJump`、
    优化器将 `for...of` / Python `range` 边界五连融合为 `JumpIfIndexBeyondLength`；
  - **栈与调用**：`Dup2`（相邻两对相同纯压栈指令复用）、`CallGlobalZero`、`CallLocalZero`
    （零参调用并把返回值直接写入全局/局部槽，配合调用帧的 `ReturnKind`/`ReturnSlot` 定向交付）。
- 每个融合 pass 后立即压缩并重映射所有跳转目标（新跳转指令统一把目标放在 `A`），
  `JumpLandings` 保护跳转落点不被误融合；`BytecodeVerifier`、`ChunkCompactor`、
  `BytecodeMetrics`、`HotPathPlanner`、`Disassembler` 与 JIT 均同步识别新指令。
- 典型数值循环从 9~15 条字节码压缩到 3~5 条，例如：

```text
; 优化前（9 条）                           ; 优化后（3 条）
0004 CompareLocalConst 0                   0004 JumpIfLocalCmpFalse 7
0005 JumpIfFalse 12                        0005 AddGlobalLocal 0
0006 GetGlobal 0  ; s                      0006 IncLocalJump 4
0007 GetLocal 0   ; i
0008 Add
0009 SetGlobalDiscard 0
0010 IncLocal 0
0011 Jump 4
```

### 12.2 解释器热路径（`VirtualMachine`）

- **步数预算批量化**：`DispatchLoop` 用寄存器变量逐条累计，仅在进入 JIT、调用宿主或交给冷路径
  `Step` 时写回 `ScriptRuntime`，预算判定与逐条 `Tick` 完全等价（预算边界对照 0 差异）。
- **帧与栈**：`frames.reserve(128)` 避免递归扩容；`PushFrame` 原地构造帧并缓存字节码首地址/
  长度与常量池首地址/长度（`Frame::Code/CodeSize/Constants/ConstantCount`）；冷路径 `Step`
  改为 `ASL_NOINLINE` 缩小热循环代码体积。
- **全局槽与字符串**：`ScriptRuntime::ReadGlobalRef/WriteGlobalRef` 直接返回槽引用，避免每次
  读写复制 `ScriptValue`；局部/全局/对象字段的 `s = s + x` 在字符串缓冲唯一持有时**原地追加**
  （`TryAppendInPlace`），字符串拼接从 O(n²) 降为 O(n) 摊还。
- **热直通路径扩展**：数值比较、`Div`/`Neg`、`ModLocalConst`、`ModLocalToLocal`、
  `SwitchJump`（数值键二分/线性）、`GetField`/`SetField`、`GetIndex`/`SetIndex`（数组+数值下标
  直接内联读写）、`GetIndexLocalLocal`、捕获读写、`Call`/`Return` 以及全部新融合指令。
- **对象字段原地更新**：`ScriptRuntime::FindFieldById` 返回字段值指针，
  `AddFieldGlobalConst` 数值路径直接原地加并写回，省去一次查找与复制。

### 12.3 优化模式与 JIT（`ScriptJit`）

- JIT 校验与代码生成支持全部新增的数值循环融合指令（`AddLocalConst`、`AddGlobalLocal`/
  `AddGlobalGlobal`/`AddGlobalConst`、`JumpIfLocalCompareFalse`/`JumpIfGlobalCompareFalse`/
  `JumpIfCompareFalse`、`IncLocalJump`、`CalcLocalConst`/`CalcLocalLocal`、
  `LocalBinaryStore`/`GlobalBinaryStore`、`Dup2`、`AddLocalConstJump`/`AddGlobalConstJump`），
  并修复临时寄存器释放顺序、缓存匹配补充比较 `Instruction::C`。
- **循环提示表**：每个字节码块生成紧凑 `Hints` 数组（正值为循环头、负值为回边、0 为无），
  帧内缓存提示表指针；编译失败或 deopt 禁用的循环会清除提示，整个块无活跃循环时关闭该帧
  JIT 检查，使优化模式在不可 JIT 的脚本上回到与一般模式基本同速。
- **零参调用直通**：`CallGlobalZero`/`CallLocalZero` 不经过操作数栈，直接建立帧并在
  `Return`/自然结束时把返回值写入目标槽；`ResolveJitChunk` 增加最近块缓存，消除每次函数调用
  的循环解析开销。
- **增量收益**：在 AVX2/VEX 路径基础上，融合后的 3 指令循环（`for`、`while`、Lua `for`、
  Python `while`、嵌套循环）优化模式约 0.14~0.27 ms/10 万次，相比上一轮 JIT 再快约 1.3~2 倍；
  `ScriptJitCompiler` 仍对动态语义（调用、字段/下标、字符串、取模）安全回退解释器。

### 12.4 跨语言同写法基准（`bench/lang/script/`）

脚本用例与 JavaScript（Node.js）、Python、Lua、C# 使用相同写法和迭代次数；`run_all.sh` 依次
运行 `./build.sh scriptlangbench`、各语言 runner 与 `summarize.py`，结果见
`Docs/Benchmarks/SCRIPT_LANGUAGES.md`。本机（Windows x64）实测摘要（单次执行毫秒，取 7 轮最小值）：

<!-- SCRIPT_LANG_BENCH_BEGIN -->
| 用例 | ASL 一般 | ASL 优化 | JavaScript | Python | Lua | C# |
|---|---:|---:|---:|---:|---:|---:|
| `for_sum` | 3.260 ms | 0.186 ms | 0.108 ms | 5.313 ms | 0.800 ms | 0.133 ms |
| `while_sum` | 4.116 ms | 0.249 ms | 0.109 ms | 7.126 ms | 1.767 ms | 0.121 ms |
| `fib_rec` | 1.707 ms | 1.686 ms | 0.131 ms | 1.534 ms | 0.800 ms | 0.059 ms |
| `nested_loop` | 4.604 ms | 0.163 ms | 0.089 ms | 5.226 ms | 1.067 ms | 0.152 ms |
| `closure_counter` | 8.761 ms | 9.105 ms | 0.283 ms | 8.793 ms | 4.333 ms | 0.144 ms |
| `switch_dispatch` | 5.996 ms | 6.063 ms | 0.239 ms | 12.828 ms | 2.700 ms | 0.252 ms |
| `array_update` | 7.010 ms | 7.290 ms | 0.228 ms | 11.375 ms | 3.133 ms | 0.172 ms |
| `object_update` | 3.317 ms | 3.218 ms | 0.182 ms | 11.715 ms | 2.200 ms | 0.075 ms |
| `string_concat` | 0.263 ms | 0.263 ms | 0.085 ms | 1.801 ms | 5.450 ms | 17.149 ms |

以 ASL 优化模式为基准（1.00x），其余列为相对耗时（大于 1 表示更慢）：

| 用例 | ASL 一般 / 优化 | JavaScript / 优化 | Python / 优化 | Lua / 优化 | C# / 优化 |
|---|---:|---:|---:|---:|---:|
| `for_sum` | 17.50x | 0.58x | 28.52x | 4.29x | 0.71x |
| `while_sum` | 16.50x | 0.44x | 28.57x | 7.08x | 0.49x |
| `fib_rec` | 1.01x | 0.08x | 0.91x | 0.47x | 0.03x |
| `nested_loop` | 28.30x | 0.55x | 32.12x | 6.56x | 0.94x |
| `closure_counter` | 0.96x | 0.03x | 0.97x | 0.48x | 0.02x |
| `switch_dispatch` | 0.99x | 0.04x | 2.12x | 0.45x | 0.04x |
| `array_update` | 0.96x | 0.03x | 1.56x | 0.43x | 0.02x |
| `object_update` | 1.03x | 0.06x | 3.64x | 0.68x | 0.02x |
| `string_concat` | 1.00x | 0.32x | 6.85x | 20.73x | 65.23x |
<!-- SCRIPT_LANG_BENCH_END -->

### 12.5 验证

- 新增 `TestScriptFusionOptimizations`：双模式结果对照（`for`/`while`/嵌套/switch/步进 2 循环/
  Lua/Python/后缀自增/数组/对象/字符串别名/字段字符串/零参脚本与宿主调用/预算边界 1..60），
  覆盖所有融合指令与回退路径；扩展差分与预算探针在 AVX2 与 SSE2 路径 0 差异。
- 全量 `debug` / `release`：114,656（release）/ 114,658（debug）项检查，仅保留 7 项既有环境失败
  （1 注册表 + 6 临时目录 IO），新增轮次零失败。

## 14. JIT 第六批：循环惯用法识别（2027-01-01）

### 14.1 字符串追加循环

`let s = ''; for (let i = 0; i < N; i++) { s = s + '字面量'; }` 编译后是三格区域
（`JumpIfLocalCompareFalse` / `AddGlobalConst` / `IncLocalJump`）。字面量是字符串常量，
通用数值循环编译器会直接放弃，因此这一族以前全程解释执行。现在由
`ScriptJitCompiler::CompileStringAppend` 单独识别并编译：

- **入口守卫（虚拟机侧）**：累加槽必须是字符串，且用 `ScriptRuntime::UniqueStringBuffer` 取
  「唯一持有」的缓冲（被别名共享时先克隆，写时复制）；计数器必须是非负整数，
  否则照常 deopt 回解释器。
- **原生代码**：`CVTTSD2SI` 把 `上限 - 计数器` 换算成整数轮数 `k`，按 `StepLimit / 4` 保守截断
  （每轮 3 条指令，4 > 3 必然不超预算），然后 `call AslScriptJitAppendRepeat`——
  该助手用 `Reserve(length * k)` + 256 字节中继块一次铺满，把 N 次追加折叠成一次线性拷贝。
- **收尾**：计数器推进 `k`，步数记 `3k`；`k` 等于剩余轮数就直接落到循环出口，
  被预算截断则回循环头继续（有进展，不会空转）。
- **语义**：浮点比较的 NaN / 非整数、`<=`、别名共享、以及「每轮追加内容不同」的形态
  （例如 `s = s + (cond ? 'a' : 'bb')`）都不会被这个惯用法接受，全部回退解释器，结果不变。

### 14.2 switch 整数比较链

整数安全槽上的 `SwitchJump` 从「每个 case 一条 `ucomisd` + 两条条件跳转」改成
「一次 `CVTTSD2SI` + 每个 case 一条 `cmp` + 一条 `je`」。被比较值已被入口守卫限定为
非负整数，`-0.0` 与 NaN 的语义也与脚本 `switch` 的严格相等一致（NaN 落到 default）。

### 14.3 与其它语言的同写法对照（`bench/lang/script/run_all.sh`）

同机同轮、7 轮取最小值，ASL 优化模式 vs Node 22（倍率 = ASL / JavaScript，小于 1 表示 ASL 更快）：

| 用例 | ASL 优化 | JavaScript | 相对 V8 |
|---|---:|---:|---:|
| `for_sum` | 0.051 ms | 0.047 ms | 0.91x |
| `while_sum` | 0.054 ms | 0.048 ms | 0.89x |
| `array_update` | 0.082 ms | 0.078 ms | 0.96x |
| `object_update` | 0.058 ms | 0.033 ms | 0.57x |
| `nested_loop` | 0.054 ms | 0.037 ms | 0.68x |
| `closure_counter` | 0.210 ms | 0.163 ms | 0.77x |
| `switch_dispatch` | 0.150 ms | 0.063 ms | 0.42x |
| `fib_rec` | 0.109 ms | 0.053 ms | 0.49x |
| `string_concat` | 0.002 ms | 0.025 ms | **16.3x（ASL 更快）** |

剩下的差距集中在 V8 的 **int32 投机**：`fib_rec` / `nested_loop` / `object_update` 这类
纯整数运算在 V8 里走 1 周期整数加法，而我们按脚本语义走双精度（`addsd` 4 周期延迟）。
要抹平这部分需要在 JIT 里做整数化推测（溢出即 deopt），属于后续批次。

### 14.4 验证

`Batch_ScriptJit` 新增「JIT 字符串追加循环」小节：单字节/多字节字面量、局部累加器、
写时复制别名（`t = s` 后 `t` 保持旧内容）、每轮内容变化的回退用例；
`ASL_TEST_ONLY=Script` 1,430 checks 全过。

## 13. 脚本堆的垃圾回收（2027-01-01）

脚本侧的堆对象（数组、对象、函数、闭包环境）都驻留在 `ScriptRuntime` 的句柄池里，
此前只追加不回收；长时间运行的脚本内存随分配次数单调增长。本节说明现在提供的
**可开关标记-清除 + 压缩**，以及它为什么是非移动的。

### 13.1 开关与用法

```cpp
ASL::Scripting::ScriptEngine engine;
engine.SetGarbageCollectorEnabled(true, 65536);   // 默认关闭；第二个参数是分配阈值
// ... 执行脚本 ...
engine.CollectGarbage();                          // 也可以显式触发一轮
const auto& stats = engine.GcStatistics();        // Collections / LiveArrays / Reclaimed* / PoolCapacity
```

- **默认关闭**：关闭时四个池只追加，行为与旧版完全一致（VM 主循环只多一次布尔判断）。
- **阈值自适应**：一轮回收后阈值取 `live * 2 + 1024`（下限 4096），避免在存活量边界上抖动；
  `threshold = 0` 表示只允许显式回收。
- **宿主持有句柄时必须固定**：`engine.PinValue(value)` / `UnpinValue(value)`。固定根放在
  `pinnedRoots` 里，回收时与全局表一起被标记。

### 13.2 安全点与根集合

- **安全点**：`VirtualMachine::DispatchLoop` 每条指令边界检查 `runtime.GcPending()`。此处操作数
  栈就是全部活跃根，不会在 `DUP2` 与写回之间回收半成品；JIT 原生循环内部没有安全点，
  因此原生代码执行期间不会触发回收，寄存器里的对象地址始终有效。
- **根**：固定根、全局槽（`ScriptGlobals::Slots`）与名字键控全局值（`DynamicValues`）、额外根
  （`AddGcRoot`），以及虚拟机注册的根访问器——操作数栈、栈顶缓存 `lastPopped`、
  **各调用帧的 `Environment` 与 `LocalEnvironment`**。最后一项不能省：闭包把局部变量提升到
  环境后，帧里的 `LocalEnvironment` 句柄往往是该环境唯一的直接引用，漏标就会被回收复用。
- **嵌套执行的根链**：脚本 → 宿主回调 → 脚本（`ScriptEngine::Invoke`）时会新建一个虚拟机实例，
  新实例的根访问器把上一个实例的访问器串成链（`BeginGcRoots`/`EndGcRoots`），因此内层回收
  仍然会标记外层暂停中的操作数栈与帧环境。
- 标记阶段用显式工作栈（对象栈 + 环境栈）而不是递归，深链与自引用环都不会爆栈。

### 13.3 压缩为什么是非移动的

JIT 编译产物缓存了 `ScriptJitCallFrame::ArrayItems` / `FieldValues` / `CaptureCells`
这类**宿主容器内部指针**，宿主持有的 `ScriptValue` 也依赖句柄稳定（重新编号会让两者全部失效），
所以回收器**不搬动对象、不重编号句柄**。压缩体现在四处：

1. 空闲槽进入空闲链复用（分配优先取链头），回收后的一轮里池不再增长；
2. **尾部空槽裁剪**（`TrimPoolTail`）：只裁池尾连续的空闲槽，四个池共享一轮的裁剪预算；
3. 池缓冲与存活数组元素缓冲的 `shrink_to_fit`，且只在「容量 > 2 × 长度 + 8」时才收缩，
   避免每轮对全部存活对象做一次重分配；
4. 每个池配一张与池平行的**空闲位图**：清扫只回收「未标记且未释放」的槽（否则同一空槽会被
   反复入链，形成重复下标），分配时校验空闲链下标（越界 / 已复用即跳过），裁剪因此不必线性
   搜索空闲链。

### 13.4 实测

同机同轮、中位数、阈值 4096，脚本里每轮迭代都丢弃一个堆对象：

| 用例（20 万次分配） | GC 关闭 | GC 开启 | 比值 |
|---|---:|---:|---:|
| 数组 churn | 52.8 ms / 池 200,005 槽 | 49.1 ms / 池 4,103 槽 | 0.93x |
| 对象 churn | 84.1 ms / 池 200,005 槽 | 62.3 ms / 池 4,103 槽 | 0.74x |
| 闭包 churn | 38.2 ms | 28.2 ms | 0.74x |

即「回收开销」被「工作集不膨胀」的缓存收益抵掉，对象与闭包的 churn 反而更快；
数组 churn 在批间有 ±10% 抖动，稳定在 0.93~1.0x。

**关闭时的开销**：GC 关闭时分配路径只多一次 `gcEnabled` 判断（空闲链、空闲位图都不维护），
`scriptbench` 的解释器基准与上一版逐项交替对照在 ±5% 内（`object field` 5.8~6.1 vs 5.4~6.0 ms、
`array index` 12.2~12.5 vs 12.3~12.6 ms、`closure counter` 12.6~13.5 vs 14.7~15.1 ms、
`for-of` 7.6~7.8 vs 7.4~7.9 ms）。

### 13.5 验证

新增 7 组回归（`Batch_ScriptJit` 的「垃圾回收」小节）：开关与显式回收、churn 存活量有界、
自引用环回收、闭包捕获的数组存活、帧提升环境的闭包存活、固定根存活、嵌套执行（脚本 → 宿主
回调 → 脚本）时外层帧局部数组存活、以及 GC 开启后循环 JIT 结果不变。
`ASL_TEST_ONLY=Script` 1,409 checks 全过；全量 114,955 checks，仅 8 项既有环境差异。
