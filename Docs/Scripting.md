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
